#include "Flags/Expression.hpp"
#include "Flags/Internal.hpp"

ScriptOriginPtr& loadingOrigin()
{
    thread_local ScriptOriginPtr origin;
    return origin;
}

void VulpineScript::invalidateFlagReferences()
{
    flagGeneration.fetch_add(1, std::memory_order_acq_rel);
    Flags::reattachHooks();
}

FlagDataPtr VulpineScript::evaluate(std::string_view expression)
{
    OperationNodePtr root = compileTree(expression);
    if (!root)
        return FlagData::MakeFlag("");

    EvaluationScope scope;
    return root->evaluate().toFlag();
}

std::shared_ptr<const VulpineScript::Expression> VulpineScript::Expression::compile(std::string source, std::string* fileName)
{
    std::shared_ptr<Expression> expression(new Expression());
    expression->source = std::move(source);
    expression->origin = loadingOrigin();
    runInContext(expression->source.c_str(), fileName, [&] {
        OperationNodePtr root = compileTree(expression->source);
        if (!root) {
            if (vError.success)
                reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, 1, 1, "empty expression");
            return;
        }
        expression->valid = true;
        if (!expression->bytecode.build(root))
            expression->root = root;
    }, expression->origin.get());
    return expression;
}

VulpineScript::Value VulpineScript::Expression::evaluateValue(bool* success, std::string* fileName) const
{
    EvaluationScope scope;
    Value result;
    bool ok = false;
    if (valid)
        ok = runInLazyContext(source.c_str(), fileName, origin.get(), [&] { result = root ? root->evaluate() : bytecode.evaluate(); });
    else {
        vError.success = false;
        result = Value(std::string());
    }
    if (success)
        *success = ok;
    if (FlagData::isArenaType(result.type) && evalDepth == 1) [[unlikely]]
        result = escapeResult(result);
    return result;
}

OwnedValue VulpineScript::Expression::evaluateOwned(bool* success, std::string* fileName) const
{
    EvaluationScope scope;
    return OwnedValue(evaluateValue(success, fileName));
}

FlagDataPtr VulpineScript::Expression::evaluate(bool* success, std::string* fileName) const
{
    EvaluationScope scope;
    return evaluateValue(success, fileName).toFlag();
}

std::string ScriptFlag::getSource() const
{
    std::lock_guard<std::mutex> lock(compileMutex);
    return source;
}

void ScriptFlag::setSource(const std::string& logic)
{
    FlagData::invalidateHookCache();
    std::lock_guard<std::mutex> lock(compileMutex);
    source = logic;
    expression.store(nullptr, std::memory_order_release);
}

const VulpineScript::Expression* ScriptFlag::getExpression()
{
    const VulpineScript::Expression* e = expression.load(std::memory_order_acquire);
    if (e)
        return e;

    std::lock_guard<std::mutex> lock(compileMutex);
    e = expression.load(std::memory_order_acquire);
    if (!e) {
        ScriptOriginScope scope(origin);
        compiled.push_back(VulpineScript::Expression::compile(source));
        e = compiled.back().get();
        expression.store(e, std::memory_order_release);
    }
    return e;
}

VulpineScript::Value ScriptFlag::evaluateValue()
{
    if (!FlagData::isArenaType(type)) [[likely]]
        return evaluateChecked();
    EvaluationScope scope;
    return leaveScope(evaluateChecked());
}

VulpineScript::Value ScriptFlag::evaluateChecked()
{
    const VulpineScript::Expression* e = getExpression();
    if (!e->isValid()) {
        vError.success = false;
        return VulpineScript::Value::defaultFor(type);
    }

    if (depth >= VulpineScript::MAX_SCRIPT_FLAG_DEPTH) {
        runInContext(e->getSource().c_str(), nullptr, [&] {
            reportError(ErrorInfos::ErrorType::RECURSION_LIMIT, 0, 0,
                "script flags nested more than " + std::to_string(VulpineScript::MAX_SCRIPT_FLAG_DEPTH) +
                " levels deep, check for script flags that reference each other");
        }, origin.get());
        return VulpineScript::Value::defaultFor(type);
    }

    struct DepthGuard {
        DepthGuard() { depth++; }
        ~DepthGuard() { depth--; }
    } guard;
    HookFrameMask mask;

    return e->evaluateValue().convertTo(type);
}

FlagDataPtr VulpineScript::evaluateIsolated(const std::string& expression, bool* success, std::string* fileName)
{
    FlagDataPtr result;
    bool ok;
    {
        ErrorContextScope scope(expression.c_str(), fileName);
        result = evaluate(expression);
        ok = vError.success;
    }
    if (!ok)
        vError.success = false;
    if (success)
        *success = ok;
    return result;
}

std::optional<VulpineScript::Assignment> VulpineScript::Assignment::parse(std::string_view text, std::string* fileName)
{
    std::string src(trimView(text));
    ErrorContextScope scope(src.c_str(), fileName);
    const size_t n = src.size();

    auto fail = [&](size_t start, size_t end, std::string message) -> std::optional<Assignment> {
        reportError(ErrorInfos::ErrorType::INVALID_ASSIGNMENT, start + 1, end + 1, std::move(message));
        return std::nullopt;
    };

    std::string name;
    size_t i = 0;
    if (src.compare(0, 2, "${") == 0) {
        size_t close = src.find('}');
        if (close == std::string::npos)
            return fail(0, n, "missing '}' for '${'");
        name = src.substr(2, close - 2);
        i = close + 1;
    } else {
        while (i < n && !std::isspace((unsigned char)src[i])) {
            if (src.compare(i, 2, "--") == 0 && i > 0 && i + 2 < n && isIdentifierChar(src[i + 2]))
                i += 2;
            else if (std::strchr("+-*/=", src[i]))
                break;
            i++;
        }
        name = src.substr(0, i);
    }
    if (std::string_view(trimView(name)).empty())
        return fail(0, 0, "missing flag name");

    while (i < n && std::isspace((unsigned char)src[i]))
        i++;

    std::string op;
    if (src.compare(i, 2, "++") == 0 || src.compare(i, 2, "--") == 0) {
        op = src.substr(i, 2);
        i += 2;
    } else if (i + 1 < n && std::strchr("+-*/", src[i]) && src[i + 1] == '=') {
        op = src.substr(i, 2);
        i += 2;
    } else if (i < n && src[i] == '=' && (i + 1 >= n || src[i + 1] != '=')) {
        op = "=";
        i += 1;
    } else {
        return fail(i, i, "expected an assignment operator");
    }

    std::string_view rest = std::string_view(src).substr(i);
    size_t whenPos = findTopLevelKeyword(rest, "when");
    std::string value(trimView(rest.substr(0, whenPos)));
    std::string condition;
    if (whenPos != npos) {
        condition = std::string(trimView(rest.substr(whenPos + 4)));
        if (condition.empty())
            return fail(i + whenPos, i + whenPos + 3, "'when' without a condition");
    }

    std::string reference = "${" + name + "}";
    std::string expression;
    if (op == "++" || op == "--") {
        if (!value.empty())
            return fail(i, n, "'" + op + "' takes no value");
        expression = reference + (op == "++" ? " + 1" : " - 1");
    } else {
        if (value.empty())
            return fail(i, i, "missing value after '" + op + "'");
        if (op == "=")
            expression = value;
        else
            expression = reference + " " + op[0] + " (" + value + ")";
    }

    Assignment result;
    result.flagName = name;
    result.expression = expression;
    result.condition = condition;
    result.source = src;

    result.compiledExpression = Expression::compile(expression, fileName);
    if (!result.compiledExpression->isValid())
        return std::nullopt;
    if (!condition.empty()) {
        result.compiledCondition = Expression::compile(condition, fileName);
        if (!result.compiledCondition->isValid())
            return std::nullopt;
    }
    return result;
}

bool VulpineScript::Assignment::execute(std::string* fileName) const
{
    EvaluationScope scope;
    if (!condition.empty()) {
        std::shared_ptr<const Expression> conditionExpression = compiledCondition ? compiledCondition : Expression::compile(condition, fileName);
        bool ok = true;
        Value conditionValue = conditionExpression->evaluateValue(&ok, fileName);
        if (!ok || !truth(conditionValue))
            return false;
    }

    std::shared_ptr<const Expression> valueExpression = compiledExpression ? compiledExpression : Expression::compile(expression, fileName);
    bool ok = true;
    Value value = valueExpression->evaluateValue(&ok, fileName);
    if (!ok)
        return false;

    Flag& target = Flags::getFlag(flagName);
    if (target.flag && target.flag->isComputed()) {
        ErrorContextScope scope(source.c_str(), fileName);
        reportError(ErrorInfos::ErrorType::INVALID_ASSIGNMENT, 1, source.size(),
            "can't assign to '" + flagName + "': its value is computed (Lua, script or template flag)");
        return false;
    }

    FlagData::Type type = target.flag ? target.flag->type : value.type;
    switch (type) {
        case FlagData::INT:
            target = value.asInt();
            break;
        case FlagData::FLOAT:
            target = value.asFloat();
            break;
        case FlagData::BOOL:
            target = value.asBool();
            break;
        case FlagData::VEC2:
            target = value.asVec2();
            break;
        case FlagData::VEC3:
            target = value.asVec3();
            break;
        case FlagData::VEC4:
            target = value.asVec4();
            break;
        case FlagData::QUAT:
            target = value.asQuat();
            break;
        case FlagData::ENTITY:
            target = value.asEntity();
            break;
        case FlagData::STRING:
        default:
            target = value.asString();
            break;
    }
    return true;
}

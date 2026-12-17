#include "Flags/TreeEval.hpp"
#include "Flags/Internal.hpp"

VulpineScript::Value VulpineScript::AnchorNode::evaluate() const
{
    return evaluateAnchor(column);
}

VulpineScript::Value VulpineScript::FunctionNode::evaluate() const
{
    uint32_t generation = functionGeneration.load(std::memory_order_acquire);
    const Function* func = cachedFunction.load(std::memory_order_acquire);
    if (!func || cachedGeneration.load(std::memory_order_acquire) != generation) {
        func = findFunction(functionName, children.size());
        if (func) {
            cachedFunction.store(func, std::memory_order_release);
            cachedGeneration.store(generation, std::memory_order_release);
        }
    }

    if (!func) {
        auto it = functions.find(functionName);
        if (it == functions.end()) {
            reportError(ErrorInfos::ErrorType::UNKNOWN_FUNCTION, errorColumn, errorColumn + functionName.size(), functionName);
        } else {
            std::vector<size_t> sizes;
            for (const Function& f : it->second)
                if (std::find(sizes.begin(), sizes.end(), f.getArgCount()) == sizes.end())
                    sizes.push_back(f.getArgCount());
            std::string counts;
            for (size_t i = 0; i < sizes.size(); i++) {
                if (i > 0)
                    counts += (i + 1 == sizes.size()) ? " or " : ", ";
                counts += std::to_string(sizes[i]);
            }
            reportError(ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT, errorColumn, errorColumn + functionName.size(),
                functionName + " expects " + counts + ", got " +
                std::to_string(children.size()));
        }
        return Value(0);
    }

    Value inlineArguments[INLINE_ARGUMENTS];
    std::vector<Value> heapArguments;
    Value* arguments = inlineArguments;
    if (children.size() > INLINE_ARGUMENTS) {
        heapArguments.resize(children.size());
        arguments = heapArguments.data();
    }

    for (size_t i = 0; i < children.size(); i++) {
        bool ok = runTrackingErrors([&] { arguments[i] = children[i]->evaluate(); });
        if (!ok)
            return Value::defaultFor(func->getReturnType());
    }

    std::optional<Value> result;
    bool ok = runTrackingErrors([&] {
        vError.column_start = errorColumn;
        vError.column_end = errorColumn + functionName.size();
        Arguments args(arguments, children.size());
        const Function* chosen = func->isOverloaded() ? resolveOverload(*func, args) : func;
        if (chosen)
            result = chosen->call(args, argumentStringOffsets);
    });

    if (!ok)
        return Value::defaultFor(func->getReturnType());

    if (!result.has_value() || result->type == FlagData::NONE) {
        reportError(ErrorInfos::ErrorType::FUNCTION_CALL_FAILED, errorColumn, errorColumn + functionName.size(), functionName);
        return Value::defaultFor(func->getReturnType());
    }

    return std::move(*result);
}

VulpineScript::Value VulpineScript::NotOperatorNode::evaluate() const
{
    return Value(!truth(children[0]->evaluate()));
}

VulpineScript::Value VulpineScript::AdditionOperatorNode::evaluate() const
{
    Value a = children[0]->evaluate();
    Value b = children[1]->evaluate();
    return additionType == ADD ? arithmetic<'+'>(a, b) : arithmetic<'-'>(a, b);
}

VulpineScript::Value VulpineScript::MultiplicationOperatorNode::evaluate() const
{
    Value a = children[0]->evaluate();
    Value b = children[1]->evaluate();
    return multiplicationType == MULTIPLY ? arithmetic<'*'>(a, b) : arithmetic<'/'>(a, b);
}

VulpineScript::Value VulpineScript::ComparisonOperatorNode::evaluate() const
{
    Value a = children[0]->evaluate();
    Value b = children[1]->evaluate();
    switch (comparisonType) {
        case LESS_THAN: return Value(valueLess(a, b));
        case GREATER_THAN: return Value(valueGreater(a, b));
        case LESS_THAN_OR_EQUAL: return Value(!valueGreater(a, b));
        default: return Value(!valueLess(a, b));
    }
}

VulpineScript::Value VulpineScript::EqualityOperatorNode::evaluate() const
{
    bool equal = valueEquals(children[0]->evaluate(), children[1]->evaluate());
    return Value(equalityType == EQUALS ? equal : !equal);
}

VulpineScript::Value VulpineScript::LogicalAndOperatorNode::evaluate() const
{
    if (!truth(children[0]->evaluate()))
        return Value(false);
    return Value(truth(children[1]->evaluate()));
}

VulpineScript::Value VulpineScript::LogicalOrOperatorNode::evaluate() const
{
    if (truth(children[0]->evaluate()))
        return Value(true);
    return Value(truth(children[1]->evaluate()));
}

VulpineScript::Value VulpineScript::FallbackNode::evaluate() const
{
    Value result;
    if (runSilently([&] { result = children[0]->evaluate(); }))
        return result;
    return children[1]->evaluate();
}

VulpineScript::Value VulpineScript::ConditionalNode::evaluate() const
{
    if (truth(children[0]->evaluate()))
        return children[1]->evaluate();
    if (children.size() > 2)
        return children[2]->evaluate();
    return Value(std::string());
}

static std::string nodeTypeName(const VulpineBind<FlagOperator>::Node *node)
{
    return node->unaryType < FlagData::NONE ? typeName(node->unaryType) : std::string(node->name);
}

namespace flags_internal {

[[gnu::cold, gnu::noinline]] void missingContext(const std::string* key, size_t start, size_t end)
{
    reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, start, end,
        key == VulpineScript::ectxKey().name ? std::string("'~' outside a context") : "'~" + *key + "' outside a context");
}

}

VulpineScript::Value VulpineScript::ContextRefNode::evaluate() const
{
    if (const ContextEntry* entry = findContext(key))
        return Value::borrow(entry->entity);
    if (!silent)
        missingContext(key, column, columnEnd);
    return Value::nullEntity();
}

VulpineScript::Value VulpineScript::ContextNode::evaluate() const
{
    size_t n = keys.size();
    Value inlineValues[4];
    std::unique_ptr<Value[]> heapValues;
    Value* values = inlineValues;
    if (n > 4) {
        heapValues = std::make_unique<Value[]>(n);
        values = heapValues.get();
    }
    for (size_t i = 0; i < n; i++)
        values[i] = children[i]->evaluate();
    pushContextValues(keys.data(), columns.data(), values, n);
    struct Pop {
        size_t n;
        ~Pop() { contextCount -= n; }
    } pop { n };
    return children[n]->evaluate();
}

VulpineScript::AccessNode::AccessNode(const std::string & value, size_t column) : column(column)
{
    bool guarded = false;
    for(size_t k = 0; k < value.size(); k++)
    {
        char c = value[k];
        if(c == '?')
        {
            guarded = true;
        }
        else if(c == '.')
        {
            accessTokens.push_back("");
            safe.push_back(guarded);
            guarded = false;
            tokenColumns.push_back(column + k + 1);
        }
        else
        {
            accessTokens.back() += c;
        }
    }

    VulpineBind<FlagOperator>::Node* inTypes[FlagData::NONE] = 
    {
        &VulpineBind<FlagOperator>::structures["int"],
        &VulpineBind<FlagOperator>::structures["float"],
        &VulpineBind<FlagOperator>::structures[type_name<std::string>()],
        &VulpineBind<FlagOperator>::structures["bool"],
        &VulpineBind<FlagOperator>::structures[type_name<vec2>()],
        &VulpineBind<FlagOperator>::structures[type_name<vec3>()],
        &VulpineBind<FlagOperator>::structures[type_name<vec4>()],
        &VulpineBind<FlagOperator>::structures[type_name<quat>()],
        &VulpineBind<FlagOperator>::structures[type_name<EntityRef>()]
    };

    bool atLeastOneGood = false;

    for(int in = 0; in < FlagData::NONE; in++)
    {
        baseNodes[in] = inTypes[in];
        for(auto &t : accessTokens)
        {
            
            if(accessPaths[in].empty() and inTypes[in]->branches.contains(t))
            {
                accessPaths[in].push_back(&inTypes[in]->branches[t]);
            }

            else

            if(!accessPaths[in].empty() and accessPaths[in].back()->type->branches.contains(t))
            {
                accessPaths[in].push_back(&accessPaths[in].back()->type->branches[t]);
            }

            else
            {
                failToken[in] = accessPaths[in].size();
                failOwner[in] = accessPaths[in].empty() ? typeName((FlagData::Type)in) : nodeTypeName(accessPaths[in].back()->type);
                accessPaths[in].clear();

                // ERROR_MESSAGE(PRINTVAR(t), PRINTVAR(value), PRINTVAR(accessTokens.front()))

                break;
            }
        }

        atLeastOneGood |= accessPaths[in].size();
    }

    resolved = atLeastOneGood;

    if(!atLeastOneGood)
    {
        size_t k = *std::max_element(failToken, failToken + FlagData::NONE);
        reportError(ErrorInfos::ErrorType::UNKNOWN_ACCESS, tokenColumns[k], tokenColumns[k] + accessTokens[k].size(), "'" + accessTokens[k] + "'");
    }

    nodeType = ACCESS;
    expectedChildren = 1;
}

VulpineScript::Value VulpineScript::AccessNode::missing(FlagData::Type base) const
{
    FlagData::Type type = accessPaths[base].back()->type->unaryType;
    return type < FlagData::NONE ? Value::defaultFor(type) : Value();
}

VulpineScript::Value VulpineScript::AccessNode::evaluate() const
{
    Value base = children[0]->evaluate();
    return apply(base);
}

VulpineScript::Value VulpineScript::AccessNode::apply(Value& base) const
{
    using Iterator = VulpineBind<FlagOperator>::Iterator;
    constexpr size_t INLINE_ITERATORS = 8;
    const int size = accessTokens.size()+1;
    struct Iterators {
        alignas(Iterator) unsigned char storage[INLINE_ITERATORS * sizeof(Iterator)];
        std::unique_ptr<unsigned char[]> heap;
        Iterator* data;
        size_t count = 0;
        Iterators(size_t n)
        {
            if (n > INLINE_ITERATORS)
                heap.reset(new unsigned char[n * sizeof(Iterator)]);
            data = reinterpret_cast<Iterator*>(heap ? heap.get() : storage);
        }
        ~Iterators()
        {
            for (size_t i = 0; i < count; i++)
                data[i].~Iterator();
        }
        Iterator* next() { return data + count++; }
        Iterator& operator[](size_t i) { return data[i]; }
        Iterator& back() { return data[count - 1]; }
    } iterators(size);
    
    /*
        Initialiasing first iterator
    */
    void* data;
    switch (base.type)
    {
        case FlagData::INT    : data = &base.i; break;
        case FlagData::FLOAT  : data = &base.f; break;
        case FlagData::BOOL   : data = &base.b; break;
        case FlagData::STRING :
        {
            static std::string emptyString;
            data = base.str ? &base.str->text : &emptyString;
            break;
        }
        case FlagData::VEC2   : data = &base.v2; break;
        case FlagData::VEC3   : data = (vec3 *)base.v3; break;
        case FlagData::VEC4   : data = (vec4 *)base.v4; break;
        case FlagData::QUAT   : data = (quat *)base.q; break;
        case FlagData::ENTITY : data = base.e && *base.e ? (EntityRef *)base.e : nullptr; break;
        default: 
            if (!failSilenced(ErrorInfos::ErrorType::UNKNOWN_ACCESS))
                reportError(ErrorInfos::ErrorType::UNKNOWN_ACCESS, column, column + accessLength(), std::string("no members on ") + typeName(base.type));
        return Value();
    }
    (new (iterators.next()) Iterator(data))->setNode(baseNodes[base.type]);

    if(!iterators[0] && !accessPaths[base.type].empty())
    {
        if (safe[0])
            return missing(base.type);
        if (!failSilenced(ErrorInfos::ErrorType::UNKNOWN_ACCESS))
            reportError(ErrorInfos::ErrorType::UNKNOWN_ACCESS, tokenColumns[0], tokenColumns[0] + accessTokens[0].size(), "'" + accessTokens[0] + "' on null " + typeName(base.type));
        return Value();
    }
    
    /*
        Browsing trough the structure hierarchy, one tokken at a time
        for(int i = 1; i < size; i++)
        {
            iterators[i] = iterators[i-1].branch(accessTokens[i-1].c_str());
            
            if(!iterators[i])
            {
                // something something invalid access tokken at position i
                ERROR_MESSAGE()
                
                return Value();
            }
        }
    */

    /*
        Browsing trough the structure hierarchy with precomputed branching
    */
    if(accessPaths[base.type].empty())
    {
        size_t k = failToken[base.type];
        if (!failSilenced(ErrorInfos::ErrorType::UNKNOWN_ACCESS))
            reportError(ErrorInfos::ErrorType::UNKNOWN_ACCESS, tokenColumns[k], tokenColumns[k] + accessTokens[k].size(), "'" + accessTokens[k] + "' not on " + failOwner[base.type]);
        return Value();
    }
    else
    {
        for(int i = 1; i < size; i++)
        {
            auto branch = accessPaths[base.type][i-1];
            (new (iterators.next()) Iterator(branch->toChild(iterators[i-1].getData())))->setNode(branch->type);

            if(!iterators[i])
            {
                if (i < size - 1 && safe[i])
                    return missing(base.type);
                if (!failSilenced(ErrorInfos::ErrorType::UNKNOWN_ACCESS))
                    reportError(
                        ErrorInfos::ErrorType::UNKNOWN_ACCESS, tokenColumns[i-1], tokenColumns[i-1] + accessTokens[i-1].size(),
                        "'" + accessTokens[i-1] + "' is null"
                    );
                return Value();
            }
        }
    }
    
        
    auto &last = iterators.back();

    /*
        Evaluating the result
    */
    switch (last->unaryType)
    {
        case FlagData::INT    : return Value(*(int *)last.getData());
        case FlagData::FLOAT  : return Value(*(float *)last.getData());
        case FlagData::BOOL   : return Value(*(bool *)last.getData());
        case FlagData::STRING : return Value(*(std::string *)last.getData());
        case FlagData::VEC2   : return Value(*(vec2 *)last.getData());
        case FlagData::VEC3   : return Value(*(vec3 *)last.getData());
        case FlagData::VEC4   : return Value(*(vec4 *)last.getData());
        case FlagData::QUAT   : return Value(*(quat *)last.getData());
        case FlagData::ENTITY : return Value(*(EntityRef *)last.getData());
        default: 
            if (!failSilenced(ErrorInfos::ErrorType::UNKNOWN_ACCESS))
                reportError(
                    ErrorInfos::ErrorType::UNKNOWN_ACCESS, tokenColumns.back(), tokenColumns.back() + accessTokens.back().size(),
                    "'" + accessTokens.back() + "' has unsupported type " + std::string(last->name)
                );
        break;
    }

    return Value();
}

FlagDataPtr VulpineScript::resolveFlag(const std::string& name)
{
    return Flags::getFlag(name).flag;
}

FlagData* VulpineScript::FlagRefNode::resolve() const
{
    uint32_t generation = flagGeneration.load(std::memory_order_acquire);
    Flag* cached = slot.load(std::memory_order_acquire);
    if (!cached || slotGeneration.load(std::memory_order_acquire) != generation) {
        cached = &Flags::getFlag(name);
        if (!cached->flag)
            return nullptr;
        slot.store(cached, std::memory_order_release);
        slotGeneration.store(generation, std::memory_order_release);
    }
    return cached->flag.get();
}

VulpineScript::Value VulpineScript::FlagRefNode::evaluate() const
{
    if (silent) {
        Value result;
        bool ok = runSilently([&] {
            FlagData* flag = resolve();
            if (!flag) {
                vError.success = false;
                return;
            }
            result = Value::fromFlag(*flag);
        });
        return ok ? result : Value(std::string());
    }

    FlagData* flag = resolve();
    if (!flag) {
        reportError(ErrorInfos::ErrorType::UNKNOWN_FLAG, column, columnEnd, name);
        return Value(false);
    }
    return Value::fromFlag(*flag);
}

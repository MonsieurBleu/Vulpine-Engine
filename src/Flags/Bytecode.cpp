#include "Flags/Bytecode.hpp"
#include "Flags/Internal.hpp"

struct VulpineScript::Bytecode::Builder {
    Bytecode& out;
    size_t depth = 0;
    bool ok = true;
    std::unordered_map<std::string, arg_t> flagIndex;

    Builder(Bytecode& target) : out(target) {}

    size_t emit(Opcode op, size_t arg = 0, size_t count = 0, std::pair<uint32_t, uint32_t> column = { 0, 0 })
    {
        if (arg > 0xFFFF || count > 0xFF)
            ok = false;
        out.program.push_back(Instruction { op, static_cast<count_t>(count), static_cast<arg_t>(arg) });
        out.columns.push_back(column);
        return out.program.size() - 1;
    }

    void push()
    {
        depth++;
        out.maxDepth = std::max(out.maxDepth, depth);
    }

    void patch(size_t jump)
    {
        size_t distance = out.program.size() - jump;
        if (distance > 0xFFFF)
            ok = false;
        out.program[jump].arg = static_cast<arg_t>(distance);
    }

    size_t constant(const Value& value)
    {
        out.constants.push_back(value);
        return out.constants.size() - 1;
    }

    size_t flag(const std::string& name)
    {
        auto it = flagIndex.find(name);
        if (it != flagIndex.end())
            return it->second;
        out.flagTable.emplace_back(name);
        size_t index = out.flagTable.size() - 1;
        if (index <= 0xFFFF)
            flagIndex.emplace(name, static_cast<arg_t>(index));
        return index;
    }

    static Opcode withConstant(Opcode op)
    {
        switch (op) {
            case ADD: return ADD_CONST;
            case SUB: return SUB_CONST;
            case MUL: return MUL_CONST;
            case DIV: return DIV_CONST;
            case EQ: return EQ_CONST;
            case NE: return NE_CONST;
            case LT: return LT_CONST;
            case LE: return LE_CONST;
            case GT: return GT_CONST;
            default: return GE_CONST;
        }
    }

    void binary(const OperationNodePtr& node, Opcode op)
    {
        auto right = dynamic_cast<const FlagValueNode*>(node->children[1].get());
        generate(node->children[0]);
        if (right) {
            emit(withConstant(op), constant(right->value));
            return;
        }
        generate(node->children[1]);
        emit(op);
        depth--;
    }

    void generate(const OperationNodePtr& node)
    {
        if (!ok)
            return;
        const OperationNode* n = node.get();

        if (auto value = dynamic_cast<const FlagValueNode*>(n)) {
            emit(LOAD_CONST, constant(value->value));
            push();
            return;
        }

        if (auto ref = dynamic_cast<const FlagRefNode*>(n)) {
            emit(ref->silent ? LOAD_FLAG_SILENT : LOAD_FLAG, flag(ref->name), 0,
                { static_cast<uint32_t>(ref->column), static_cast<uint32_t>(ref->columnEnd) });
            push();
            return;
        }

        if (auto anchor = dynamic_cast<const AnchorNode*>(n)) {
            uint32_t column = static_cast<uint32_t>(anchor->column);
            emit(LOAD_ANCHOR, 0, 0, { column, column });
            push();
            return;
        }

        if (auto context = dynamic_cast<const ContextRefNode*>(n)) {
            out.contextKeys.push_back(context->key);
            out.contextColumns.push_back({ static_cast<uint32_t>(context->column), static_cast<uint32_t>(context->columnEnd) });
            emit(LOAD_CONTEXT, out.contextKeys.size() - 1, context->silent ? 1 : 0,
                { static_cast<uint32_t>(context->column), static_cast<uint32_t>(context->columnEnd) });
            push();
            return;
        }

        if (auto context = dynamic_cast<const ContextNode*>(n)) {
            size_t count = context->keys.size();
            for (size_t i = 0; i < count; i++)
                generate(node->children[i]);
            size_t start = out.contextKeys.size();
            out.contextKeys.insert(out.contextKeys.end(), context->keys.begin(), context->keys.end());
            out.contextColumns.insert(out.contextColumns.end(), context->columns.begin(), context->columns.end());
            emit(CONTEXT_PUSH, start, count);
            depth -= count;
            generate(node->children[count]);
            emit(CONTEXT_POP, 0, count);
            return;
        }

        if (n->nodeType == OperationNode::ACCESS) {
            generate(node->children[0]);
            out.accessTable.push_back(std::static_pointer_cast<const AccessNode>(node));
            emit(ACCESS, out.accessTable.size() - 1);
            return;
        }

        if (auto function = dynamic_cast<const FunctionNode*>(n)) {
            for (const OperationNodePtr& child : function->children)
                generate(child);
            out.functionTable.emplace_back(function->functionName, function->children.size(), function->argumentStringOffsets);
            uint32_t start = static_cast<uint32_t>(function->errorColumn);
            emit(CALL, out.functionTable.size() - 1, function->children.size(),
                { start, start + static_cast<uint32_t>(function->functionName.size()) });
            depth -= function->children.size();
            push();
            return;
        }

        if (dynamic_cast<const NotOperatorNode*>(n)) {
            generate(node->children[0]);
            emit(NOT);
            return;
        }

        if (auto mul = dynamic_cast<const MultiplicationOperatorNode*>(n)) {
            auto right = dynamic_cast<const FlagValueNode*>(node->children[1].get());
            if (mul->multiplicationType == MultiplicationOperatorNode::MULTIPLY && right &&
                right->value.type == FlagData::INT && right->value.i == -1) {
                generate(node->children[0]);
                emit(NEGATE);
                return;
            }
            binary(node, mul->multiplicationType == MultiplicationOperatorNode::MULTIPLY ? MUL : DIV);
            return;
        }

        if (auto addition = dynamic_cast<const AdditionOperatorNode*>(n)) {
            binary(node, addition->additionType == AdditionOperatorNode::ADD ? ADD : SUB);
            return;
        }

        if (auto comparison = dynamic_cast<const ComparisonOperatorNode*>(n)) {
            switch (comparison->comparisonType) {
                case ComparisonOperatorNode::LESS_THAN: binary(node, LT); break;
                case ComparisonOperatorNode::GREATER_THAN: binary(node, GT); break;
                case ComparisonOperatorNode::LESS_THAN_OR_EQUAL: binary(node, LE); break;
                default: binary(node, GE); break;
            }
            return;
        }

        if (auto equality = dynamic_cast<const EqualityOperatorNode*>(n)) {
            binary(node, equality->equalityType == EqualityOperatorNode::EQUALS ? EQ : NE);
            return;
        }

        if (n->nodeType == OperationNode::LOGICAL_AND || n->nodeType == OperationNode::LOGICAL_OR) {
            generate(node->children[0]);
            size_t jump = emit(n->nodeType == OperationNode::LOGICAL_AND ? JUMP_IF_FALSE_KEEP : JUMP_IF_TRUE_KEEP);
            depth--;
            generate(node->children[1]);
            emit(TO_BOOL);
            patch(jump);
            return;
        }

        if (n->nodeType == OperationNode::FALLBACK) {
            emit(TRY);
            push();
            generate(node->children[0]);
            size_t toEnd = emit(CATCH);
            depth -= 2;
            generate(node->children[1]);
            patch(toEnd);
            return;
        }

        if (n->nodeType == OperationNode::CONDITIONAL) {
            generate(node->children[0]);
            size_t toElse = emit(JUMP_IF_FALSE);
            depth--;
            size_t before = depth;
            generate(node->children[1]);
            size_t toEnd = emit(JUMP);
            patch(toElse);
            depth = before;
            if (node->children.size() > 2)
                generate(node->children[2]);
            else {
                emit(LOAD_CONST, constant(Value(std::string())));
                push();
            }
            patch(toEnd);
            return;
        }

        ok = false;
    }
};

bool Bytecode::build(const OperationNodePtr& root)
{
    program.clear();
    columns.clear();
    constants.clear();
    flagTable.clear();
    functionTable.clear();
    contextKeys.clear();
    contextColumns.clear();
    accessTable.clear();
    maxDepth = 0;
    lone = false;
    program.reserve(DEFAULT_PROGRAM_ALLOC_SIZE);
    columns.reserve(DEFAULT_PROGRAM_ALLOC_SIZE);

    Builder builder(*this);
    builder.generate(root);
    builder.emit(RETURN);

    if (!builder.ok || builder.depth != 1 || constants.size() > 0x10000 || flagTable.size() > 0x10000 || functionTable.size() > 0x10000) {
        program.clear();
        columns.clear();
        constants.clear();
        flagTable.clear();
        functionTable.clear();
        contextKeys.clear();
        contextColumns.clear();
        accessTable.clear();
        maxDepth = 0;
        lone = false;
        return false;
    }

    program.shrink_to_fit();
    columns.shrink_to_fit();
    constants.shrink_to_fit();
    flagTable.shrink_to_fit();
    functionTable.shrink_to_fit();
    contextKeys.shrink_to_fit();
    contextColumns.shrink_to_fit();
    accessTable.shrink_to_fit();
    Opcode first = program[0].op;
    lone = program.size() == 2 && (first <= LOAD_FLAG_SILENT || first == LOAD_ANCHOR || first == LOAD_CONTEXT);
    return true;
}

namespace {

[[gnu::noinline]] void beginFallback(VulpineScript::Value& marker)
{
    marker = VulpineScript::Value(vError.success);
    vError.success = true;
    ErrorInfos::silenced++;
}

[[gnu::noinline]] bool endFallback(VulpineScript::Value& marker, VulpineScript::Value& result)
{
    ErrorInfos::silenced--;
    bool ok = vError.success;
    vError.success = marker.b;
    if (ok)
        marker = std::move(result);
    return ok;
}

}

inline FlagData* Bytecode::cachedFlag(const FlagEntry& entry) const
{
    uint32_t generation = flagGeneration.load(std::memory_order_acquire);
    Flag* cached = entry.slot.load(std::memory_order_acquire);
    if (!cached || entry.generation.load(std::memory_order_acquire) != generation) [[unlikely]] {
        cached = &Flags::getFlag(entry.name);
        entry.slot.store(cached, std::memory_order_release);
        entry.generation.store(generation, std::memory_order_release);
    }
    return cached->flag.get();
}

VulpineScript::Value Bytecode::evaluate() const
{
    if (program.empty()) {
        reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, 0, 0, "bytecode not built");
        return Value();
    }

    if (lone)
        return single();

    Stack stack(maxDepth);
    Value* v = stack.data;
    size_t top = 0;
    const Instruction* begin = program.data();
    const Instruction* ip = begin;

    static_assert(RETURN == 0x01 && TO_BOOL == 0x16 && ADD_CONST == 0x17 && GE_CONST == 0x20 && LOAD_ANCHOR == 0x21 && LOAD_CONTEXT == 0x22 && ACCESS == 0x25 && CATCH == 0x27, "dispatch table must match the opcode values");
    static void* const dispatch[] = {
        &&op_INVALID,
        &&op_RETURN,
        &&op_LOAD_CONST, &&op_LOAD_FLAG, &&op_LOAD_FLAG_SILENT,
        &&op_ADD, &&op_SUB, &&op_MUL, &&op_DIV, &&op_NEGATE,
        &&op_EQ, &&op_NE, &&op_LT, &&op_LE, &&op_GT, &&op_GE,
        &&op_NOT,
        &&op_JUMP, &&op_JUMP_IF_FALSE_KEEP, &&op_JUMP_IF_FALSE, &&op_JUMP_IF_TRUE_KEEP,
        &&op_CALL,
        &&op_TO_BOOL,
        &&op_ADD_CONST, &&op_SUB_CONST, &&op_MUL_CONST, &&op_DIV_CONST,
        &&op_EQ_CONST, &&op_NE_CONST, &&op_LT_CONST, &&op_LE_CONST, &&op_GT_CONST, &&op_GE_CONST,
        &&op_LOAD_ANCHOR,
        &&op_LOAD_CONTEXT, &&op_CONTEXT_PUSH, &&op_CONTEXT_POP, &&op_ACCESS,
        &&op_TRY, &&op_CATCH,
    };
#define VM_OP(name) op_##name:
#define VM_NEXT() goto *dispatch[(++ip)->op]
    goto *dispatch[ip->op];

    VM_OP(LOAD_CONST) v[top++] = constants[ip->arg]; VM_NEXT();

    VM_OP(LOAD_FLAG) {
        FlagData* flag = cachedFlag(flagTable[ip->arg]);
        Value& slot = v[top++];
        if (flag && !flag->isComputed() && !flag->isHooked()) {
            switch (flag->type) {
                case FlagData::INT: slot = Value(static_cast<IntFlag*>(flag)->value); VM_NEXT();
                case FlagData::FLOAT: slot = Value(static_cast<FloatFlag*>(flag)->value); VM_NEXT();
                case FlagData::BOOL: slot = Value(static_cast<BoolFlag*>(flag)->value); VM_NEXT();
                default: break;
            }
        }
        slot = readFlag(ip - begin, false);
        VM_NEXT();
    }
    VM_OP(LOAD_FLAG_SILENT) v[top++] = readFlag(ip - begin, true); VM_NEXT();
    VM_OP(LOAD_ANCHOR) v[top++] = evaluateAnchor(columns[ip - begin].first); VM_NEXT();
    VM_OP(LOAD_CONTEXT) v[top++] = loadContext(ip - begin); VM_NEXT();
    VM_OP(CONTEXT_PUSH)
        top -= ip->count;
        pushContextValues(&contextKeys[ip->arg], &contextColumns[ip->arg], v + top, ip->count);
        VM_NEXT();
    VM_OP(CONTEXT_POP) contextCount -= ip->count; VM_NEXT();
    VM_OP(ACCESS) v[top - 1] = accessTable[ip->arg]->apply(v[top - 1]); VM_NEXT();

    VM_OP(ADD) top--; arithmeticInPlace<'+'>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(SUB) top--; arithmeticInPlace<'-'>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(MUL) top--; arithmeticInPlace<'*'>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(DIV) top--; arithmeticInPlace<'/'>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(NEGATE) {
        Value& a = v[top - 1];
        if (a.type == FlagData::INT) a.i = -a.i;
        else if (a.type == FlagData::FLOAT) a.f = -a.f;
        else a = arithmeticSlow(a, Value(-1), '*');
        VM_NEXT();
    }

    VM_OP(EQ) top--; compareInPlace<Comparison::EQ>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(NE) top--; compareInPlace<Comparison::NE>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(LT) top--; compareInPlace<Comparison::LT>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(LE) top--; compareInPlace<Comparison::LE>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(GT) top--; compareInPlace<Comparison::GT>(v[top - 1], v[top]); VM_NEXT();
    VM_OP(GE) top--; compareInPlace<Comparison::GE>(v[top - 1], v[top]); VM_NEXT();

    VM_OP(ADD_CONST) arithmeticInPlace<'+'>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(SUB_CONST) arithmeticInPlace<'-'>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(MUL_CONST) arithmeticInPlace<'*'>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(DIV_CONST) arithmeticInPlace<'/'>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(EQ_CONST) compareInPlace<Comparison::EQ>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(NE_CONST) compareInPlace<Comparison::NE>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(LT_CONST) compareInPlace<Comparison::LT>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(LE_CONST) compareInPlace<Comparison::LE>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(GT_CONST) compareInPlace<Comparison::GT>(v[top - 1], constants[ip->arg]); VM_NEXT();
    VM_OP(GE_CONST) compareInPlace<Comparison::GE>(v[top - 1], constants[ip->arg]); VM_NEXT();

    VM_OP(NOT) setBool(v[top - 1], !truth(v[top - 1])); VM_NEXT();
    VM_OP(TO_BOOL) setBool(v[top - 1], truth(v[top - 1])); VM_NEXT();

    VM_OP(JUMP) ip += ip->arg - 1; VM_NEXT();
    VM_OP(JUMP_IF_FALSE)
        if (!truth(v[--top]))
            ip += ip->arg - 1;
        VM_NEXT();
    VM_OP(JUMP_IF_FALSE_KEEP)
        if (!truth(v[top - 1])) {
            v[top - 1] = Value(false);
            ip += ip->arg - 1;
        } else
            top--;
        VM_NEXT();
    VM_OP(JUMP_IF_TRUE_KEEP)
        if (truth(v[top - 1])) {
            v[top - 1] = Value(true);
            ip += ip->arg - 1;
        } else
            top--;
        VM_NEXT();

    VM_OP(CALL) {
        size_t base = top - ip->count;
        v[base] = call(ip - begin, v + base);
        top = base + 1;
        VM_NEXT();
    }

    VM_OP(TRY) beginFallback(v[top++]); VM_NEXT();
    VM_OP(CATCH)
        if (endFallback(v[top - 2], v[top - 1])) {
            top--;
            ip += ip->arg - 1;
        } else
            top -= 2;
        VM_NEXT();

    VM_OP(RETURN) return std::move(v[top - 1]);

    op_INVALID:
    reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, 0, 0, "invalid bytecode instruction");
    return Value();

#undef VM_OP
#undef VM_NEXT
}

bool Bytecode::matchNativeHook(NativeHook& out) const
{
    enum Wildcard : u8 { ARITHMETIC = 0xF0, ARITHMETIC_CONST = 0xF1 };

    auto arithmeticOp = [](Opcode op) -> Opcode {
        return op >= ADD_CONST && op <= DIV_CONST ? Opcode(ADD + (op - ADD_CONST)) : op;
    };
    static constexpr auto anchor = []() { return NativeOperand { NativeOperand::ANCHOR, 0 }; };
    static constexpr auto constant = [](const Instruction& i) { return NativeOperand { NativeOperand::CONSTANT, i.arg }; };
    static constexpr auto flag = [](const Instruction& i) { return NativeOperand { NativeOperand::FLAG, i.arg }; };

    struct Pattern {
        std::vector<u8> ops;
        void (*build)(const Instruction* code, NativeHook& out);
    };

    static const Pattern patterns[] = {
        { { LOAD_ANCHOR, ARITHMETIC_CONST, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[1].op, anchor(), constant(c[1]) }; } },
        { { LOAD_ANCHOR, LOAD_CONST, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, anchor(), constant(c[1]) }; } },
        { { LOAD_CONST, LOAD_ANCHOR, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, constant(c[0]), anchor() }; } },
        { { LOAD_ANCHOR, LOAD_FLAG, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, anchor(), flag(c[1]) }; } },
        { { LOAD_FLAG, LOAD_ANCHOR, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, flag(c[0]), anchor() }; } },
        { { LOAD_ANCHOR, LOAD_ANCHOR, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, anchor(), anchor() }; } },
    };

    auto matches = [](u8 wanted, Opcode actual) {
        if (wanted == ARITHMETIC) return actual >= ADD && actual <= DIV;
        if (wanted == ARITHMETIC_CONST) return actual >= ADD_CONST && actual <= DIV_CONST;
        return actual == wanted;
    };

    for (const Pattern& pattern : patterns) {
        if (pattern.ops.size() != program.size())
            continue;
        bool same = true;
        for (size_t i = 0; i < program.size() && same; i++)
            same = matches(pattern.ops[i], program[i].op);
        if (!same)
            continue;

        NativeHook hook;
        pattern.build(program.data(), hook);
        hook.op = arithmeticOp(hook.op);
        if (hook.op == DIV && hook.rhs.kind == NativeOperand::CONSTANT) {
            const Value& divisor = constants[hook.rhs.index];
            if (divisor.isNumeric() && divisor.asFloat() == 0.0f)
                return false;
        }
        out = hook;
        return true;
    }
    return false;
}

bool Bytecode::evaluateNativeHook(const NativeHook& hook, const Value& anchor, Value& out) const
{
    auto operand = [&](const NativeOperand& o, Value& value) -> bool {
        switch (o.kind) {
            case NativeOperand::ANCHOR: value = anchor; return true;
            case NativeOperand::CONSTANT: value = constants[o.index]; return true;
            default: {
                FlagData* flag = cachedFlag(flagTable[o.index]);
                if (!flag)
                    return false;
                value = Value::fromFlag(*flag);
                return true;
            }
        }
    };

    Value rhs;
    if (!operand(hook.lhs, out) || !operand(hook.rhs, rhs))
        return false;
    switch (hook.op) {
        case ADD: arithmeticInPlace<'+'>(out, rhs); return true;
        case SUB: arithmeticInPlace<'-'>(out, rhs); return true;
        case MUL: arithmeticInPlace<'*'>(out, rhs); return true;
        case DIV: arithmeticInPlace<'/'>(out, rhs); return true;
        default: return false;
    }
}

[[gnu::always_inline]] inline VulpineScript::Value Bytecode::loadFlag(size_t pc, size_t index) const
{
    FlagData* flag = cachedFlag(flagTable[index]);
    if (flag && !flag->isComputed() && !flag->isHooked()) {
        switch (flag->type) {
            case FlagData::INT: return Value(static_cast<IntFlag*>(flag)->value);
            case FlagData::FLOAT: return Value(static_cast<FloatFlag*>(flag)->value);
            case FlagData::BOOL: return Value(static_cast<BoolFlag*>(flag)->value);
            default: break;
        }
    }
    return readFlag(pc, false, index);
}

VulpineScript::Value Bytecode::single() const
{
    const Instruction& first = program[0];
    switch (first.op) {
        case LOAD_CONST: return constants[first.arg];
        case LOAD_FLAG: return loadFlag(0, first.arg);
        case LOAD_FLAG_SILENT: return readFlag(0, true);
        case LOAD_CONTEXT: return loadContext(0);
        default: return evaluateAnchor(columns[0].first);
    }
}

VulpineScript::Value Bytecode::loadContext(size_t pc) const
{
    const Instruction& instruction = program[pc];
    const std::string* key = contextKeys[instruction.arg];
    if (const ContextEntry* entry = findContext(key))
        return Value::borrow(entry->entity);
    if (!instruction.count)
        missingContext(key, columns[pc].first, columns[pc].second);
    return Value::nullEntity();
}

VulpineScript::Value Bytecode::readFlag(size_t pc, bool silent, size_t index) const
{
    const FlagEntry& entry = flagTable[index];
    auto resolve = [&]() -> FlagData* { return cachedFlag(entry); };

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
        if (!failSilenced(ErrorInfos::ErrorType::UNKNOWN_FLAG))
            reportError(ErrorInfos::ErrorType::UNKNOWN_FLAG, columns[pc].first, columns[pc].second, entry.name);
        return Value(false);
    }
    return Value::fromFlag(*flag);
}

VulpineScript::Value Bytecode::call(size_t pc, Value* args) const
{
    const Instruction& instruction = program[pc];
    const FunctionEntry& entry = functionTable[instruction.arg];
    size_t columnStart = columns[pc].first;
    size_t columnEnd = columns[pc].second;

    uint32_t generation = functionGeneration.load(std::memory_order_acquire);
    const Function* func = entry.slot.load(std::memory_order_acquire);
    if (!func || entry.generation.load(std::memory_order_acquire) != generation) {
        func = findFunction(entry.name, entry.argumentCount);
        if (func) {
            entry.slot.store(func, std::memory_order_release);
            entry.generation.store(generation, std::memory_order_release);
        }
    }

    if (!func) {
        if (failSilenced(ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT))
            return Value(0);
        auto it = functions.find(entry.name);
        if (it == functions.end()) {
            reportError(ErrorInfos::ErrorType::UNKNOWN_FUNCTION, columnStart, columnEnd, entry.name);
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
            reportError(ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT, columnStart, columnEnd,
                entry.name + " expects " + counts + ", got " +
                std::to_string(entry.argumentCount));
        }
        return Value(0);
    }

    if (!vError.success)
        return Value::defaultFor(func->getReturnType());

    std::optional<Value> result;
    bool ok = runTrackingErrors([&] {
        vError.column_start = columnStart;
        vError.column_end = columnEnd;
        Arguments arguments(args, instruction.count);
        const Function* chosen = func->isOverloaded() ? resolveOverload(*func, arguments) : func;
        if (chosen)
            result = chosen->call(arguments, entry.argumentOffsets);
    });

    if (!ok)
        return Value::defaultFor(func->getReturnType());

    if (!result.has_value() || result->type == FlagData::NONE) {
        reportError(ErrorInfos::ErrorType::FUNCTION_CALL_FAILED, columnStart, columnEnd, entry.name);
        return Value::defaultFor(func->getReturnType());
    }

    return std::move(*result);
}

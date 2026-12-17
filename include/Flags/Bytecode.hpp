#pragma once

#include "TreeEval.hpp"

class VulpineScript::Bytecode {
public:
    enum Opcode : u8
    {
        RETURN             = 0x01,

        LOAD_CONST         = 0x02,
        LOAD_FLAG          = 0x03,
        LOAD_FLAG_SILENT   = 0x04,

        ADD                = 0x05,
        SUB                = 0x06,
        MUL                = 0x07,
        DIV                = 0x08,
        NEGATE             = 0x09,

        EQ                 = 0x0a,
        NE                 = 0x0b,
        LT                 = 0x0c,
        LE                 = 0x0d,
        GT                 = 0x0e,
        GE                 = 0x0f,

        NOT                = 0x10,

        JUMP               = 0x11,
        JUMP_IF_FALSE      = 0x13,
        JUMP_IF_FALSE_KEEP = 0x12,
        JUMP_IF_TRUE_KEEP  = 0x14,

        CALL               = 0x15,

        TO_BOOL            = 0x16,

        ADD_CONST          = 0x17,
        SUB_CONST          = 0x18,
        MUL_CONST          = 0x19,
        DIV_CONST          = 0x1a,
        EQ_CONST           = 0x1b,
        NE_CONST           = 0x1c,
        LT_CONST           = 0x1d,
        LE_CONST           = 0x1e,
        GT_CONST           = 0x1f,
        GE_CONST           = 0x20,

        LOAD_ANCHOR         = 0x21,

        LOAD_CONTEXT       = 0x22,
        CONTEXT_PUSH       = 0x23,
        CONTEXT_POP        = 0x24,
        ACCESS             = 0x25,
        TRY                = 0x26,
        CATCH              = 0x27,
    };

    bool build(const OperationNodePtr& root);
    Value evaluate() const;
    bool isBuilt() const { return !program.empty(); }

    struct NativeOperand {
        enum Kind : u8 { ANCHOR, CONSTANT, FLAG } kind = ANCHOR;
        u16 index = 0;
    };

    struct NativeHook {
        Opcode op = RETURN;
        NativeOperand lhs, rhs;
    };

    bool matchNativeHook(NativeHook& out) const;
    bool evaluateNativeHook(const NativeHook& hook, const Value& anchor, Value& out) const;

private:
    struct FlagEntry {
        std::string name;
        mutable std::atomic<Flag*> slot { nullptr };
        mutable std::atomic<uint32_t> generation { 0 };

        FlagEntry(std::string n) : name(std::move(n)) {}
        FlagEntry(const FlagEntry& other) : name(other.name) {}
    };

    struct FunctionEntry {
        std::string name;
        size_t argumentCount;
        std::vector<std::pair<int, int>> argumentOffsets;
        mutable std::atomic<const Function*> slot { nullptr };
        mutable std::atomic<uint32_t> generation { 0 };

        FunctionEntry(std::string n, size_t count, std::vector<std::pair<int, int>> offsets)
            : name(std::move(n)), argumentCount(count), argumentOffsets(std::move(offsets)) {}
        FunctionEntry(const FunctionEntry& other)
            : name(other.name), argumentCount(other.argumentCount), argumentOffsets(other.argumentOffsets) {}
    };

    typedef u16 arg_t;
    typedef u8 count_t;

    struct Instruction {
        Opcode op;
        count_t count;
        arg_t arg;
    };

    static constexpr size_t DEFAULT_STACK_SIZE = 32;
    static constexpr size_t DEFAULT_PROGRAM_ALLOC_SIZE = 512;

    struct Stack
    {
        alignas(Value) unsigned char inlineStorage[DEFAULT_STACK_SIZE * sizeof(Value)];
        std::unique_ptr<Value[]> heap;
        size_t size = 0;
        Value* data = nullptr;

        Stack(size_t depth)
            : size(depth)
        {
            if (depth > DEFAULT_STACK_SIZE) {
                heap = std::make_unique<Value[]>(depth);
                data = heap.get();
                return;
            }
            data = reinterpret_cast<Value*>(inlineStorage);
            for (size_t i = 0; i < depth; i++)
                new (data + i) Value();
        }

        ~Stack()
        {
            if (!heap)
                for (size_t i = 0; i < size; i++)
                    data[i].~Value();
        }

        Stack(const Stack&) = delete;
        Stack& operator=(const Stack&) = delete;
    };

    struct Builder;

    size_t maxDepth = 0;
    bool lone = false;

    std::vector<Instruction> program;
    std::vector<std::pair<uint32_t, uint32_t>> columns;
    std::vector<Value> constants;
    std::vector<FlagEntry> flagTable;
    std::vector<FunctionEntry> functionTable;
    std::vector<const std::string*> contextKeys;
    std::vector<std::pair<uint32_t, uint32_t>> contextColumns;
    std::vector<std::shared_ptr<const AccessNode>> accessTable;

    FlagData* cachedFlag(const FlagEntry& entry) const;
    Value readFlag(size_t pc, bool silent) const { return readFlag(pc, silent, program[pc].arg); }
    Value readFlag(size_t pc, bool silent, size_t index) const;
    Value loadFlag(size_t pc, size_t index) const;
    Value single() const;
    Value loadContext(size_t pc) const;
    Value call(size_t pc, Value* args) const;
};

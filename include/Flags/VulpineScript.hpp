#pragma once

#include "FlagsRegistry.hpp"

struct ScriptFlag;

constexpr u16 castBit(FlagData::Type t) { return u16(1u << t); }

struct FlagCasts {
    static constexpr u16 scalars = castBit(FlagData::INT) | castBit(FlagData::FLOAT) | castBit(FlagData::BOOL) | castBit(FlagData::STRING);
    static constexpr u16 targets[FlagData::NONE] = {
        /* INT    */ scalars,
        /* FLOAT  */ scalars,
        /* STRING */ scalars,
        /* BOOL   */ scalars,
        /* VEC2   */ castBit(FlagData::VEC2) | castBit(FlagData::STRING),
        /* VEC3   */ castBit(FlagData::VEC3) | castBit(FlagData::STRING),
        /* VEC4   */ castBit(FlagData::VEC4) | castBit(FlagData::STRING),
        /* QUAT   */ castBit(FlagData::QUAT) | castBit(FlagData::STRING),
        /* ENTITY */ castBit(FlagData::ENTITY) | castBit(FlagData::BOOL) | castBit(FlagData::STRING),
    };
    static constexpr bool allowed(FlagData::Type from, FlagData::Type to) { return from < FlagData::NONE && to < FlagData::NONE && (targets[from] & castBit(to)); }
};

class VulpineScript {
public:
    struct Value;

    struct OwnedValue;

    class Arguments;

    class Function;

    static constexpr int MAX_TEMPLATE_DEPTH = 8;
    static constexpr size_t INLINE_ARGUMENTS = 4;
    static constexpr int MAX_SCRIPT_FLAG_DEPTH = 64;

    struct ContextKey;
    static ContextKey contextKey(std::string_view name);
    static ContextKey ectxKey();

    class ContextScope;

    static void invalidateFlagReferences();

    class Expression;

    struct Assignment;

private:

    static std::unordered_map<std::string, std::vector<Function>> functions;

    static inline thread_local int templateDepth = 0;
    static inline std::atomic<uint32_t> flagGeneration { 1 };
    static inline std::atomic<uint32_t> functionGeneration { 1 };

    struct OperationNode;

    typedef std::shared_ptr<OperationNode> OperationNodePtr;

    struct FlagValueNode;

    struct FlagRefNode;

    struct AnchorNode;

    struct ContextRefNode;

    struct ContextNode;

    struct FunctionNode;

    struct NotOperatorNode;

    struct AdditionOperatorNode;

    struct MultiplicationOperatorNode;

    struct ComparisonOperatorNode;

    struct EqualityOperatorNode;

    struct LogicalAndOperatorNode;

    struct LogicalOrOperatorNode;

    struct FallbackNode;

    struct ConditionalNode;

    struct AccessNode;

    class Token;

    struct Parser;

    static OperationNodePtr compileTree(std::string_view expression);
    static OperationNodePtr foldConstants(const OperationNodePtr& node);
    static OperationNodePtr buildOperationTree(const std::vector<Token>& tokens, const std::vector<std::pair<int, int>> &tokenPositions);
    static bool tokenize(std::string_view str, std::vector<Token> &tokens, std::vector<std::pair<int, int>> &tokenPositions);

    static FlagDataPtr resolveFlag(const std::string& name);

    static void expandInto(std::string_view text, std::string& out);

public:

    class Bytecode;

    static void registerFunction(const Function& function);
    static const Function* findFunction(const std::string& name, size_t argCount);
    static const Function* resolveOverload(const Function& first, const Arguments& args);

    using Casts = FlagCasts;

    static void registerTypecast(const char* name, FlagData::Type to);

    static void registerAllFunctions();

    static void dumpDeclarations(nlohmann::json& out);

    static FlagDataPtr evaluate(std::string_view expression);

    static FlagDataPtr evaluateIsolated(const std::string& expression, bool* success = nullptr, std::string* fileName = nullptr);

    static std::string expand(const std::string& text, std::string* filename = nullptr);

    static std::string expandTemplate(const std::string& text, const ScriptOrigin* origin = nullptr);

    static void parse_string(std::string& str, std::string* filename = nullptr);
    static FlagDataPtr parse_substring(const std::string& str, size_t idx_start, size_t idx_end);

    static void parse_string_cstr(char ** input, size_t &len, size_t allocated, std::string* filename = nullptr);
    static FlagDataPtr parse_substring_cstr(const char* input, const size_t len, const size_t idx_start, const size_t idx_end);
};

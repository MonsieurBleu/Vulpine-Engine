#pragma once

#include "Parser.hpp"

struct VulpineScript::OperationNode : std::enable_shared_from_this<OperationNode> {
    enum type {
        VALUE, // all the stuff that's not an operator
        LOGICAL_NOT,
        MULTIPLICATION, // and division
        ADDITION, // and subtraction
        COMPARISON,
        EQUALITY,
        LOGICAL_AND,
        LOGICAL_OR,
        CONDITIONAL,
        ACCESS,
        CONTEXT,
        FALLBACK
    } nodeType;

    std::vector<std::shared_ptr<OperationNode>> children;
    int expectedChildren = 0;

    std::weak_ptr<OperationNode> parent;
    virtual ~OperationNode() = default;
    virtual Value evaluate() const = 0;

    void addChild(std::shared_ptr<OperationNode> child)
    {
        if (children.size() + 1 > (size_t)expectedChildren) {
            vError.success = false;
            vError.errorType = ErrorInfos::ErrorType::SYNTAX_ERROR;
            vError.printError();
            return;
        }
        child->parent = shared_from_this();
        children.push_back(child);
    }
};

struct VulpineScript::FlagValueNode : OperationNode {
    Value value;

    FlagValueNode(Value v)
        : value(std::move(v))
    {
        nodeType = VALUE;
        expectedChildren = 0;
    }

    Value evaluate() const override
    {
        return value;
    }
};

struct VulpineScript::FlagRefNode : OperationNode {
    std::string name;
    bool silent;
    size_t column;
    size_t columnEnd;

    FlagRefNode(const std::string& flagName, bool isSilent, size_t start, size_t end)
        : name(flagName)
        , silent(isSilent)
        , column(start)
        , columnEnd(end)
    {
        nodeType = VALUE;
        expectedChildren = 0;
    }

    mutable std::atomic<Flag*> slot { nullptr };
    mutable std::atomic<uint32_t> slotGeneration { 0 };

    FlagData* resolve() const;
    Value evaluate() const override;
};

struct VulpineScript::AnchorNode : OperationNode {
    size_t column;

    AnchorNode(size_t start)
        : column(start)
    {
        nodeType = VALUE;
        expectedChildren = 0;
    }

    Value evaluate() const override;
};

struct VulpineScript::ContextRefNode : OperationNode {
    const std::string* key;
    bool silent;
    size_t column;
    size_t columnEnd;

    ContextRefNode(const std::string* contextKey, bool isSilent, size_t start, size_t end)
        : key(contextKey)
        , silent(isSilent)
        , column(start)
        , columnEnd(end)
    {
        nodeType = VALUE;
        expectedChildren = 0;
    }

    Value evaluate() const override;
};

struct VulpineScript::ContextNode : OperationNode {
    std::vector<const std::string*> keys;
    std::vector<std::pair<uint32_t, uint32_t>> columns;

    ContextNode()
    {
        nodeType = CONTEXT;
    }

    Value evaluate() const override;
};

struct VulpineScript::FunctionNode : OperationNode {
    std::string functionName;

    std::vector<std::pair<int, int>> argumentStringOffsets;

    size_t errorColumn = 0;

    FunctionNode(const std::string& fname, const std::vector<std::pair<int, int>>& argOffsets, size_t column)
        : functionName(fname)
        , argumentStringOffsets(argOffsets)
        , errorColumn(column)
    {
        nodeType = VALUE;
        expectedChildren = (int)argOffsets.size();
    }

    mutable std::atomic<const Function*> cachedFunction { nullptr };
    mutable std::atomic<uint32_t> cachedGeneration { 0 };

    Value evaluate() const override;
};

struct VulpineScript::NotOperatorNode : OperationNode {
    NotOperatorNode()
    {
        nodeType = LOGICAL_NOT;
        expectedChildren = 1;
    }

    Value evaluate() const override;
};

struct VulpineScript::AdditionOperatorNode : OperationNode {
    enum AdditionType {
        ADD,
        SUBTRACT
    } additionType;

    AdditionOperatorNode(AdditionType at)
        : additionType(at)
    {
        nodeType = ADDITION;
        expectedChildren = 2;
    }

    Value evaluate() const override;
};

struct VulpineScript::MultiplicationOperatorNode : OperationNode {
    enum MultiplicationType {
        MULTIPLY,
        DIVIDE
    } multiplicationType;

    MultiplicationOperatorNode(MultiplicationType mt)
        : multiplicationType(mt)
    {
        nodeType = MULTIPLICATION;
        expectedChildren = 2;
    }

    Value evaluate() const override;
};

struct VulpineScript::ComparisonOperatorNode : OperationNode {
    enum ComparisonType {
        LESS_THAN,
        GREATER_THAN,
        LESS_THAN_OR_EQUAL,
        GREATER_THAN_OR_EQUAL
    } comparisonType;

    ComparisonOperatorNode(ComparisonType ct)
        : comparisonType(ct)
    {
        nodeType = COMPARISON;
        expectedChildren = 2;
    }

    Value evaluate() const override;
};

struct VulpineScript::EqualityOperatorNode : OperationNode {
    enum EqualityType {
        EQUALS,
        NOT_EQUALS
    } equalityType;

    EqualityOperatorNode(EqualityType et)
        : equalityType(et)
    {
        nodeType = EQUALITY;
        expectedChildren = 2;
    }

    Value evaluate() const override;
};

struct VulpineScript::LogicalAndOperatorNode : OperationNode {
    LogicalAndOperatorNode()
    {
        nodeType = LOGICAL_AND;
        expectedChildren = 2;
    }

    Value evaluate() const override;
};

struct VulpineScript::LogicalOrOperatorNode : OperationNode {
    LogicalOrOperatorNode()
    {
        nodeType = LOGICAL_OR;
        expectedChildren = 2;
    }

    Value evaluate() const override;
};

struct VulpineScript::FallbackNode : OperationNode {
    FallbackNode()
    {
        nodeType = FALLBACK;
        expectedChildren = 2;
    }

    Value evaluate() const override;
};

struct VulpineScript::ConditionalNode : OperationNode {
    ConditionalNode()
    {
        nodeType = CONDITIONAL;
        expectedChildren = 3;
    }

    Value evaluate() const override;
};

struct VulpineScript::AccessNode : OperationNode {

    std::vector<std::string> accessTokens; 
    std::vector<bool> safe;

    std::vector<VulpineBind<FlagOperator>::Branching *> accessPaths[FlagData::NONE];
    VulpineBind<FlagOperator>::Node* baseNodes[FlagData::NONE] = {};

    size_t column = 0;
    bool resolved = false;
    std::vector<size_t> tokenColumns;
    size_t failToken[FlagData::NONE] = {};
    std::string failOwner[FlagData::NONE];

    size_t accessLength() const { return tokenColumns.empty() ? 1 : tokenColumns.back() + accessTokens.back().size() - column; }

    AccessNode(const std::string & value, size_t column = 0);

    Value evaluate() const override;
    Value apply(Value& base) const;
    Value missing(FlagData::Type base) const;
};

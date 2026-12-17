#pragma once

#include "Bytecode.hpp"

struct VulpineScript::Assignment {
    std::string flagName;
    std::string expression;
    std::string condition;
    std::string source;
    std::shared_ptr<const Expression> compiledExpression;
    std::shared_ptr<const Expression> compiledCondition;

    static std::optional<Assignment> parse(std::string_view text, std::string* fileName = nullptr);

    bool execute(std::string* fileName = nullptr) const;
};

class VulpineScript::Expression {
public:
    static std::shared_ptr<const Expression> compile(std::string source, std::string* fileName = nullptr);

    bool isValid() const { return valid; }
    const std::string& getSource() const { return source; }
    const Bytecode* getBytecode() const { return root ? nullptr : &bytecode; }

    FlagDataPtr evaluate(bool* success = nullptr, std::string* fileName = nullptr) const;
    Value evaluateValue(bool* success = nullptr, std::string* fileName = nullptr) const;
    OwnedValue evaluateOwned(bool* success = nullptr, std::string* fileName = nullptr) const;

private:
    friend class VulpineScript;

    Expression() = default;

    std::string source;
    ScriptOriginPtr origin;
    OperationNodePtr root;
    Bytecode bytecode;
    bool valid = false;
};

struct ScriptFlag : FlagData {
    ScriptFlag(Type t, const std::string& logic)
        : FlagData(t, false, true)
        , origin(loadingOrigin())
        , source(logic)
    {
    }

    ScriptOriginPtr origin;

    std::string getSource() const;
    void setSource(const std::string& logic);

    VulpineScript::Value evaluateValue();

    int raw_int() override { return evaluateValue().asInt(); }
    float raw_float() override { return evaluateValue().asFloat(); }
    std::string raw_string() override { return evaluateValue().asString(); }
    bool raw_bool() override { return evaluateValue().asBool(); }

private:
    static inline std::mutex compileMutex;
    static inline thread_local int depth = 0;

    std::string source;
    std::atomic<const VulpineScript::Expression*> expression { nullptr };
    std::vector<std::shared_ptr<const VulpineScript::Expression>> compiled;

    const VulpineScript::Expression* getExpression();
    VulpineScript::Value evaluateChecked();
};

struct IntScriptFlag : ScriptFlag {
    IntScriptFlag(const std::string& logic)
        : ScriptFlag(INT, logic)
    {
    }
};

struct FloatScriptFlag : ScriptFlag {
    FloatScriptFlag(const std::string& logic)
        : ScriptFlag(FLOAT, logic)
    {
    }
};

struct StrScriptFlag : ScriptFlag {
    StrScriptFlag(const std::string& logic)
        : ScriptFlag(STRING, logic)
    {
    }
};

struct BoolScriptFlag : ScriptFlag {
    BoolScriptFlag(const std::string& logic)
        : ScriptFlag(BOOL, logic)
    {
    }
};

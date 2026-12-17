#pragma once

#include "Value.hpp"

class VulpineScript::Arguments {
public:
    Arguments(const Value* values, size_t count)
        : values(values)
        , count(count)
    {
    }

    size_t size() const { return count; }
    bool empty() const { return count == 0; }
    const Value& operator[](size_t index) const { return values[index]; }
    const Value* begin() const { return values; }
    const Value* end() const { return values + count; }

private:
    const Value* values;
    size_t count;
};

class VulpineScript::Function {
private:
    std::string name;
    std::vector<FlagData::Type> expectedArgTypes;
    FlagData::Type expectedReturnType = FlagData::Type::NONE;

    bool typeChecked = false;
    bool overloaded = false;

    friend class VulpineScript;

public:
    typedef std::function<Value(const Arguments&)> FuncType;
    typedef std::function<FlagDataPtr(const std::vector<FlagDataPtr>&)> LegacyFuncType;

private:
    FuncType func;

    static FuncType adaptLegacy(LegacyFuncType legacy);

public:
    Function(const std::string& name, FuncType func)
        : name(name)
        , func(std::move(func))
    {
        WARNING_MESSAGE(
            "Function " + name + " created without argument type checking. This may lead to runtime errors.");
    }

    Function(const std::string& name, FlagData::Type expectedReturnType, const std::vector<FlagData::Type>& argTypes, FuncType func)
        : name(name)
        , expectedArgTypes(argTypes)
        , expectedReturnType(expectedReturnType)
        , typeChecked(true)
        , func(std::move(func))
    {
    }

    Function(const std::string& name, LegacyFuncType func)
        : Function(name, adaptLegacy(std::move(func)))
    {
    }

    Function(const std::string& name, FlagData::Type expectedReturnType, const std::vector<FlagData::Type>& argTypes, LegacyFuncType func)
        : Function(name, expectedReturnType, argTypes, adaptLegacy(std::move(func)))
    {
    }

    Function() : name(""), func(nullptr) {}

    const std::string& getName() const
    {
        return name;
    }

    FlagData::Type getReturnType() const
    {
        return expectedReturnType;
    }

    bool isTypeChecked() const { return typeChecked; }
    bool isOverloaded() const { return overloaded; }
    size_t getArgCount() const { return expectedArgTypes.size(); }

    FlagData::Type getArgType(size_t index) const
    {
        if (index >= expectedArgTypes.size()) {
            return FlagData::Type::NONE;
        }
        return expectedArgTypes[index];
    }

    std::optional<Value> call(const Arguments& args, const std::vector<std::pair<int, int>>& argumentStringOffsets) const;
};

inline std::unordered_map<std::string, std::vector<VulpineScript::Function>> VulpineScript::functions;

#pragma once

#include "Hooks.hpp"

std::string expandFileSymbol(std::string_view expression, const std::string& stem);
std::string expandFileSymbolInName(std::string_view name, const std::string& stem);
std::string expandFileSymbolInTemplate(std::string_view text, const std::string& stem);

class Flags {
private:
    std::unordered_map<std::string, Flag> flags;

public:

    Filewatcher filewatcher;

    bool writeAsSaveFileMode = false;

    static Flag& getFlag(const std::string& name);
    Flag& getFlagLocal(const std::string& name);

    static Flag& flag(const std::string& name) { return getFlag(name); }
    static FlagData* tryFlag(const std::string& name);
    static bool exists(const std::string& name) { return tryFlag(name) != nullptr; }
    static bool remove(const std::string& name);
    Flag& flagLocal(const std::string& name) { return getFlagLocal(name); }

    static bool addHook(const std::string& name, const std::string& target, const std::string& expression, int priority = HookPriority::Default, const std::string& group = "");
    static bool removeHook(const std::string& name);
    static bool setHookPriority(const std::string& name, int priority);
    static bool isHookNative(const std::string& name);
    static bool setHookEnabled(const std::string& name, bool enabled);
    static void setGroupEnabled(const std::string& group, bool enabled);
    static void removeGroup(const std::string& group);
    static void attachHooks(const std::string& name, Flag& slot);
    static void reattachHooks();
    static void reportDormantHooks();

    template <typename T>
    void setFlag(const std::string& flag, T value)
    {
        flags[flag] = FlagData::MakeFlag(value);
    }

    template<typename T>
    void setFlagFromScript(const std::string& flag, const std::string& source)
    {
        flags[flag] = FlagData::MakeFlagFromScript<T>(source);
    }

    void setTemplateFlag(const std::string& flag, const std::string& text)
    {
        flags[flag] = FlagData::MakeTemplateFlag(text);
    }

    template <typename T>
    void setFlagFromLua(const std::string& flag, const std::string& scriptName)
    {
        flags[flag] = FlagData::MakeFlagFromLua<T>(scriptName);
    }

    template <typename T>
    void setFlag(const std::string& flag, const LuaNameWrapper& value)
    {
        flags[flag] = FlagData::MakeFlagFromLua<T>(value.scriptName);
    }

    void setFlag(const std::string& flag, FlagDataPtr value)
    {
        flags[flag] = value;
    }

    std::vector<std::pair<std::string, Flag>> getAllFlags() const
    {
        std::vector<std::pair<std::string, Flag>> result;
        for (const auto& pair : flags) {
            result.push_back(pair);
        }
        return result;
    }

    const std::unordered_map<std::string, Flag>& getAllFlagsMap() const
    {
        return flags;
    }

    std::vector<std::pair<std::string, Flag>> getAllByValueFlags() const
    {
        std::vector<std::pair<std::string, Flag>> result;
        for (const auto& pair : flags) {
            if (!pair.second->isLua)
                result.push_back(pair);
        }
        return result;
    }

    std::vector<std::pair<std::string, Flag>> getAllLuaFlags() const
    {
        std::vector<std::pair<std::string, Flag>> result;
        for (const auto& pair : flags) {
            if (pair.second->isLua)
                result.push_back(pair);
        }
        return result;
    }

    Flag& operator[](const std::string& name)
    {
        return getFlagLocal(name);
    }
};

// static inline Flags flags;

struct FlagOperator
{
    FlagOperator(){};
    FlagOperator(FlagData::Type type) : unaryType(type){};
    FlagData::Type unaryType = FlagData::NONE;
    static void BindAll();
};

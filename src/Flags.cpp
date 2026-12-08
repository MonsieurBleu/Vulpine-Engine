#include "Flags.hpp"
#include "AssetManager.hpp"
#include "AssetManagerUtils.hpp"
#include "Utils.hpp"
#include <algorithm>
#include <cctype>
#include <mutex>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <iostream>

thread_local ErrorInfos vError;

template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<int>(const std::string& scriptName);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<float>(const std::string& scriptName);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<std::string>(const std::string& scriptName);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<bool>(const std::string& scriptName);

template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLogicBlock<int>(const std::string& logicBlock);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLogicBlock<float>(const std::string& logicBlock);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLogicBlock<std::string>(const std::string& logicBlock);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLogicBlock<bool>(const std::string& logicBlock);

template <>
FlagData& FlagData::operator= <int>(const ScriptNameWrapper& v);
template <>
FlagData& FlagData::operator= <float>(const ScriptNameWrapper& v);
template <>
FlagData& FlagData::operator= <std::string>(const ScriptNameWrapper& v);
template <>
FlagData& FlagData::operator= <bool>(const ScriptNameWrapper& v);

template <>
Flag& Flag::operator= <int>(const ScriptNameWrapper& v)
{
    setData(FlagData::MakeFlagFromScript<int>(v.scriptName));

    return *this;
}

template <>
Flag& Flag::operator= <float>(const ScriptNameWrapper& v)
{
    setData(FlagData::MakeFlagFromScript<float>(v.scriptName));
    return *this;
}

template <>
Flag& Flag::operator= <std::string>(const ScriptNameWrapper& v)
{
    setData(FlagData::MakeFlagFromScript<std::string>(v.scriptName));
    return *this;
}

template <>
Flag& Flag::operator= <bool>(const ScriptNameWrapper& v)
{
    setData(FlagData::MakeFlagFromScript<bool>(v.scriptName));
    return *this;
}

FlagDataPtr FlagData::MakeFlag(int value) {
    return std::make_shared<IntFlag>(value);
}

FlagDataPtr FlagData::MakeFlag(float value) {
    return std::make_shared<FloatFlag>(value);
}

FlagDataPtr FlagData::MakeFlag(const std::string& value) {
    return std::make_shared<StrFlag>(value);
}

FlagDataPtr FlagData::MakeFlag(const char* value) {
    return std::make_shared<StrFlag>(std::string(value));
}

FlagDataPtr FlagData::MakeFlag(bool value) {
    return std::make_shared<BoolFlag>(value);
}

FlagDataPtr FlagData::MakeTemplateFlag(const std::string& text) {
    return std::make_shared<StrTemplateFlag>(text);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<int>(const std::string& scriptName) {
    return std::make_shared<IntScriptFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<float>(const std::string& scriptName) {
    return std::make_shared<FloatScriptFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<std::string>(const std::string& scriptName) {
    return std::make_shared<StrScriptFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<bool>(const std::string& scriptName) {
    return std::make_shared<BoolScriptFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLogicBlock<int>(const std::string& logicBlock) {
    return std::make_shared<IntLogicFlag>(logicBlock);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLogicBlock<float>(const std::string& logicBlock) {
    return std::make_shared<FloatLogicFlag>(logicBlock);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLogicBlock<std::string>(const std::string& logicBlock) {
    return std::make_shared<StrLogicFlag>(logicBlock);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLogicBlock<bool>(const std::string& logicBlock) {
    return std::make_shared<BoolLogicFlag>(logicBlock);
}

std::string StrTemplateFlag::raw_string()
{
    return LogicBlock::expandTemplate(value);
}

int StrTemplateFlag::raw_int()
{
    std::string s = raw_string();
    try {
        return std::stoi(s);
    } catch (...) {
        WARNING_MESSAGE("Failed to convert string to int: " + s);
        return 0;
    }
}

float StrTemplateFlag::raw_float()
{
    std::string s = raw_string();
    try {
        return std::stof(s);
    } catch (...) {
        WARNING_MESSAGE("Failed to convert string to float: " + s);
        return 0.0f;
    }
}

Flag& Flags::getFlag(const std::string& name) {
    // auto it = .find(name);
    // if (it != .end()) {
    //     return it->second;
    // }

    // [name] = Flag();
    // return [name];

    // return Loader<Flag>::get(name, true);

    if (Flag* slot = Loader<Flag>::getIfExist(name))
        return *slot;
    if (Loader<Flag>::loadingInfos.count(name))
        return Loader<Flag>::get(name);
    Flag& slot = Loader<Flag>::loadedAssets[name];
    attachHooks(name, slot);
    return slot;
}

Flag& Flags::getFlagLocal(const std::string& name) {
    return flags[name];
}

FlagData& FlagData::operator=(int v)
{
    invalidateHookCache();
    if(type != INT) {
        WARNING_MESSAGE("Trying to assign int to non-int Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Trying to assign int to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Trying to assign int to logic block Flag");
        return *this;
    }

    static_cast<IntFlag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(float v)
{
    invalidateHookCache();
    if(type != FLOAT) {
        WARNING_MESSAGE("Trying to assign float to non-float Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Trying to assign float to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Trying to assign float to logic block Flag");
        return *this;
    }

    static_cast<FloatFlag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(const std::string& v)
{
    invalidateHookCache();
    if(type != STRING) {
        WARNING_MESSAGE("Trying to assign string to non-string Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Trying to assign string to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Trying to assign string to logic block Flag");
        return *this;
    }

    if(isTemplate) {

        WARNING_MESSAGE("Trying to assign string to template Flag");
        return *this;
    }

    static_cast<StrFlag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(bool v)
{
    invalidateHookCache();
    if(type != BOOL) {
        WARNING_MESSAGE("Trying to assign bool to non-bool Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Trying to assign bool to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Trying to assign bool to logic block Flag");
        return *this;
    }

    static_cast<BoolFlag*>(this)->value = v;
    return *this;
}

template <>
FlagData& FlagData::operator=<int>(const ScriptNameWrapper& v)
{
    if(type != INT) {
        WARNING_MESSAGE("Trying to assign scripted int to non-int Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Trying to assign scripted int to non-scripted Flag");
        return *this;
    }

    static_cast<IntScriptFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<float>(const ScriptNameWrapper& v)
{
    if(type != FLOAT) {
        WARNING_MESSAGE("Trying to assign scripted float to non-float Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Trying to assign scripted float to non-scripted Flag");
        return *this;
    }

    static_cast<FloatScriptFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<std::string>(const ScriptNameWrapper& v)
{
    if(type != STRING) {
        WARNING_MESSAGE("Trying to assign scripted string to non-string Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Trying to assign scripted string to non-scripted Flag");
        return *this;
    }

    static_cast<StrScriptFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<bool>(const ScriptNameWrapper& v)
{
    if(type != BOOL) {
        WARNING_MESSAGE("Trying to assign scripted bool to non-bool Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Trying to assign scripted bool to non-scripted Flag");
        return *this;
    }

    static_cast<BoolScriptFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

std::string FlagData::typeToString() {
    switch (type) {
        case INT: return "int";
        case FLOAT: return "float";
        case STRING: return "string";
        case BOOL: return "bool";
        case NONE: return "none";
        default: return "unknown";
    }
}

// DATA_WRITE_FUNC_INIT(Flags)
template <>
VulpineTextOutputRef DataLoader<Flags>::write(const Flags &data, VulpineTextOutputRef out)
{
    out->write("~ ", 2);
    out->Entry();
    out->write("Flags",sizeof("Flags") -1);
    out->Tabulate();

        std::vector<std::pair<std::string, Flag>> valueFlags = data.getAllByValueFlags();
        out->Entry();
        out->write("ValueFlags", sizeof("ValueFlags") - 1);
        out->Tabulate();
            for (const auto& pair : valueFlags) {
                std::string s;
                if (pair.second->isTemplate)
                {

                    if (data.writeAsSaveFileMode)
                        continue;

                    s = "template \"" + pair.first + "\" \"" + static_cast<StrTemplateFlag*>(pair.second.flag.get())->value + "\"";
                }
                else if (pair.second->isLogicBlock)
                {
                    s = pair.second->typeToString() + " \"" + pair.first + "\" \"$(" + static_cast<LogicFlag*>(pair.second.flag.get())->getLogicBlock() + ")\"";
                }
                else {
                    s = pair.second->typeToString() + " \"" + pair.first + "\" \"" + pair.second->raw_string() + "\"";
                }
                out->Entry();
                out->write(CONST_STRING_SIZED(s));
            }
        out->Break();

        if(!data.writeAsSaveFileMode)
        {
            std::vector<std::pair<std::string, Flag>> scriptFlags = data.getAllFlags();
            out->Entry();
            out->write("ScriptFlags", sizeof("ScriptFlags") - 1);
            out->Tabulate();
                for (const auto& pair : scriptFlags) {
                    if (pair.second->isScripted) {
                        out->Entry();
                        std::string s = "\"" + pair.second->typeToString() + "\" \"" + pair.first + "\" \"" + ((ScriptFlagBase*)(pair.second.flag.get()))->luaScriptName + "\"";
                        out->write(CONST_STRING_SIZED(s));
                    }
                }
            out->Break();
        }

    out->Break();
    return out;
}

template <>
Flags DataLoader<Flags>::read(VulpineTextBuffRef buff)
{
    Flags data;

    data.filewatcher = Filewatcher(buff->getSource());

    // buff->read();

    const char* name = buff->read();
    if (strcmp(name, "Flags") != 0) {
        ERROR_MESSAGE("Expected to read 'Flags' but read '" + std::string(name) + "'");
        return data;
    }

    while (NEW_VALUE)
    {
        const char* member = buff->read();
        // std::cout << "Reading Flags member: " << member << std::endl;
        if (strcmp(member, "ValueFlags") == 0) {
            while (NEW_VALUE) {
                const char* typeStr = buff->read();
                str2upper((char*)typeStr);

                if (strcmp(typeStr, "TEMPLATE") == 0) {
                    std::string templateName = buff->read();
                    const char* templateText = buff->read();
                    data.setTemplateFlag(templateName, std::string(templateText));
                    continue;
                }

                FlagData::Type type = FlagData::NONE;
                MAP_SAFE_READ(FlagData::TypeMap, buff, type, typeStr);
                if (type == FlagData::NONE) {
                    WARNING_MESSAGE("Unknown flag type: " + std::string(typeStr));
                    continue;
                }
                // buff->read();
                const char* name = buff->read();
                // buff->read();
                const char* valueStr = buff->read();
                bool isLogicBlock = false;
                std::string logicBlockStr;
                if (valueStr[0] == '$' && valueStr[1] == '(')
                {
                    isLogicBlock = true;
                    logicBlockStr = std::string(valueStr);

                    // remove $() from logicBlockStr
                    logicBlockStr = logicBlockStr.substr(2, logicBlockStr.length() - 3);
                }

                switch (type) {
                    case FlagData::INT:
                    {
                        if (isLogicBlock)
                        {
                            data.setFlagFromLogicBlock<int>(name, logicBlockStr);
                            break;
                        }

                        int intValue;
                        if (!isInteger(std::string(valueStr), intValue))
                        {
                            WARNING_MESSAGE("Invalid integer value for flag '" + std::string(name) + "': " + std::string(valueStr));
                            intValue = 0;
                        }
                        data.setFlag<int>(name, intValue);
                        break;
                    }
                    case FlagData::FLOAT:
                    {
                        if (isLogicBlock)
                        {
                            data.setFlagFromLogicBlock<float>(name, logicBlockStr);
                            break;
                        }

                        float floatValue;
                        if (!isFloat(std::string(valueStr), floatValue))
                        {
                            WARNING_MESSAGE("Invalid float value for flag '" + std::string(name) + "': " + std::string(valueStr));
                            floatValue = 0.0f;
                        }
                        data.setFlag<float>(name, floatValue);
                        break;
                    }
                    case FlagData::STRING:
                        if (isLogicBlock)
                        {
                            data.setFlagFromLogicBlock<std::string>(name, logicBlockStr);
                            break;
                        }

                        data.setFlag<std::string>(name, std::string(valueStr));
                        break;
                    case FlagData::BOOL:
                        if (isLogicBlock)
                        {
                            data.setFlagFromLogicBlock<bool>(name, logicBlockStr);
                            break;
                        }
                        data.setFlag<bool>(name, FastTextParser::read<bool>(valueStr));
                        break;
                    default:
                        WARNING_MESSAGE("Unsupported flag type: " + std::string(typeStr));
                        break;
                }
            }
        } else if (strcmp(member, "Hooks") == 0) {
            while (NEW_VALUE) {
                std::string kind = buff->read();
                if (kind != "hook") {
                    WARNING_MESSAGE("Unknown hook entry '" + kind + "', expected 'hook'");
                    continue;
                }
                std::string hookName = buff->read();
                std::string target = buff->read();
                std::string expression = buff->read();
                int priority = HookPriority::Default;
                if (!(expression.size() >= 2 && expression[0] == '$' && expression[1] == '(')) {
                    if (!HookPriority::parse(expression, priority))
                        WARNING_MESSAGE("Invalid priority '" + expression + "' in hook '" + hookName + "'. Use a number or base, additive, multiplicative, override (or very_high, high, low, very_low), with an optional offset such as additive+2");
                    expression = buff->read();
                }
                if (expression.size() >= 3 && expression[0] == '$' && expression[1] == '(' && expression.back() == ')')
                    expression = expression.substr(2, expression.size() - 3);
                if (!Flags::addHook(hookName, target, expression, priority))
                    WARNING_MESSAGE("Invalid expression in hook '" + hookName + "'");
            }
        } else if (strcmp(member, "ScriptFlags") == 0) {
            while (NEW_VALUE) {
                const char* typeStr = buff->read();
                str2upper((char*)typeStr);
                FlagData::Type type = FlagData::NONE;
                MAP_SAFE_READ(FlagData::TypeMap, buff, type, typeStr);
                if (type == FlagData::NONE) {
                    WARNING_MESSAGE("Unknown flag type: " + std::string(typeStr));
                    continue;
                }
                const char* name = buff->read();
                const char* scriptName = buff->read();

                switch (type) {
                    case FlagData::INT:
                        data.setFlagFromScript<int>(name, std::string(scriptName));
                        break;
                    case FlagData::FLOAT:
                        data.setFlagFromScript<float>(name, std::string(scriptName));
                        break;
                    case FlagData::STRING:
                        data.setFlagFromScript<std::string>(name, std::string(scriptName));
                        break;
                    case FlagData::BOOL:
                        data.setFlagFromScript<bool>(name, std::string(scriptName));
                        break;
                    default:
                        WARNING_MESSAGE("Unsupported flag type: " + std::string(typeStr));
                        break;
                }
            }
        }
    }

    return data;
}

static bool isNumericType(FlagData::Type t)
{
    return t == FlagData::INT || t == FlagData::FLOAT;
}

static bool useFloat(const FlagDataPtr& a, const FlagDataPtr& b)
{
    return a->type == FlagData::FLOAT || b->type == FlagData::FLOAT;
}

bool FlagData::equals(const FlagDataPtr a, const FlagDataPtr b) {
    if (isNumericType(a->type) && isNumericType(b->type)) {
        if (useFloat(a, b))
            return a->as_float() == b->as_float();
        return a->as_int() == b->as_int();
    }
    switch(a->type) {
        case FlagData::INT:
            return a->as_int() == b->as_int();
        case FlagData::FLOAT:
            return a->as_float() == b->as_float();
        case FlagData::STRING:
            return a->as_string() == b->as_string();
        case FlagData::BOOL:
            return a->as_bool() == b->as_bool();
        default:
            WARNING_MESSAGE("Unsupported flag type for equality operation");
            return false;
    }
}

bool FlagData::notEquals(const FlagDataPtr a, const FlagDataPtr b) {
    return !equals(a, b);
}

bool FlagData::lessThan(const FlagDataPtr a, const FlagDataPtr b) {
    if (isNumericType(a->type) && isNumericType(b->type)) {
        if (useFloat(a, b))
            return a->as_float() < b->as_float();
        return a->as_int() < b->as_int();
    }
    switch(a->type) {
        case FlagData::INT:
            return a->as_int() < b->as_int();
        case FlagData::FLOAT:
            return a->as_float() < b->as_float();
        default:
            WARNING_MESSAGE("Unsupported flag type for less than operation");
            return false;
    }
}

bool FlagData::greaterThan(const FlagDataPtr a, const FlagDataPtr b) {
    if (isNumericType(a->type) && isNumericType(b->type)) {
        if (useFloat(a, b))
            return a->as_float() > b->as_float();
        return a->as_int() > b->as_int();
    }
    switch(a->type) {
        case FlagData::INT:
            return a->as_int() > b->as_int();
        case FlagData::FLOAT:
            return a->as_float() > b->as_float();
        default:
            WARNING_MESSAGE("Unsupported flag type for greater than operation");
            return false;
    }
}

bool FlagData::lessThanOrEqual(const FlagDataPtr a, const FlagDataPtr b) {
    return !greaterThan(a, b);
}

bool FlagData::greaterThanOrEqual(const FlagDataPtr a, const FlagDataPtr b) {
    return !lessThan(a, b);
}

bool FlagData::logicalAnd(const FlagDataPtr a, const FlagDataPtr b) {
    return a->as_bool() && b->as_bool();
}

bool FlagData::logicalOr(const FlagDataPtr a, const FlagDataPtr b) {
    return a->as_bool() || b->as_bool();
}

bool FlagData::logicalNot(const FlagDataPtr a) {
    return !a->as_bool();
}

FlagDataPtr FlagData::add(const FlagDataPtr a, const FlagDataPtr b)
{
    if (a->type == STRING || b->type == STRING)
    {
        return FlagData::MakeFlag(a->as_string() + b->as_string());
    }

    if (isNumericType(a->type) && isNumericType(b->type))
    {
        if (useFloat(a, b))
            return FlagData::MakeFlag(a->as_float() + b->as_float());
        return FlagData::MakeFlag(a->as_int() + b->as_int());
    }

    WARNING_MESSAGE("Unsupported flag type for addition operation, returning 0");
    return FlagData::MakeFlag(0);
}

FlagDataPtr FlagData::subtract(const FlagDataPtr a, const FlagDataPtr b)
{
    if (isNumericType(a->type) && isNumericType(b->type))
    {
        if (useFloat(a, b))
            return FlagData::MakeFlag(a->as_float() - b->as_float());
        return FlagData::MakeFlag(a->as_int() - b->as_int());
    }

    WARNING_MESSAGE("Unsupported flag type for subtraction operation, returning 0");
    return FlagData::MakeFlag(0);
}

FlagDataPtr FlagData::multiply(const FlagDataPtr a, const FlagDataPtr b)
{
    if (isNumericType(a->type) && isNumericType(b->type))
    {
        if (useFloat(a, b))
            return FlagData::MakeFlag(a->as_float() * b->as_float());
        return FlagData::MakeFlag(a->as_int() * b->as_int());
    }

    WARNING_MESSAGE("Unsupported flag type for multiplication operation, returning 0");
    return FlagData::MakeFlag(0);
}

FlagDataPtr FlagData::divide(const FlagDataPtr a, const FlagDataPtr b)
{
    if (isNumericType(a->type) && isNumericType(b->type))
    {
        if (useFloat(a, b)) {
            if (b->as_float() == 0.0f) {
                WARNING_MESSAGE("Division by zero in float division, returning 0.0f");
                return FlagData::MakeFlag(0.0f);
            }
            return FlagData::MakeFlag(a->as_float() / b->as_float());
        }
        if (b->as_int() == 0) {
            WARNING_MESSAGE("Division by zero in int division, returning 0");
            return FlagData::MakeFlag(0);
        }
        return FlagData::MakeFlag(a->as_int() / b->as_int());
    }

    WARNING_MESSAGE("Unsupported flag type for division operation, returning 0");
    return FlagData::MakeFlag(0);
}

FlagDataPtr FlagData::clone()
{
    if (isScripted)
    {
        switch (type) {
            case INT:
                return FlagData::MakeFlagFromScript<int>(((ScriptFlagBase*)this)->luaScriptName);
            case FLOAT:
                return FlagData::MakeFlagFromScript<float>(((ScriptFlagBase*)this)->luaScriptName);
            case STRING:
                return FlagData::MakeFlagFromScript<std::string>(((ScriptFlagBase*)this)->luaScriptName);
            case BOOL:
                return FlagData::MakeFlagFromScript<bool>(((ScriptFlagBase*)this)->luaScriptName);
            default:
                WARNING_MESSAGE("Unsupported flag type for cloning");
                return nullptr;
        }
    }
    else if (isLogicBlock)
    {
        switch (type) {
            case INT:
                return FlagData::MakeFlagFromLogicBlock<int>(static_cast<LogicFlag*>(this)->getLogicBlock());
            case FLOAT:
                return FlagData::MakeFlagFromLogicBlock<float>(static_cast<LogicFlag*>(this)->getLogicBlock());
            case STRING:
                return FlagData::MakeFlagFromLogicBlock<std::string>(static_cast<LogicFlag*>(this)->getLogicBlock());
            case BOOL:
                return FlagData::MakeFlagFromLogicBlock<bool>(static_cast<LogicFlag*>(this)->getLogicBlock());
            default:
                WARNING_MESSAGE("Unsupported flag type for cloning");
                return nullptr;
        }
    }
    else if (isTemplate)
    {

        return FlagData::MakeTemplateFlag(static_cast<StrTemplateFlag*>(this)->value);
    }
    else {
        switch (type) {
            case INT:
                return FlagData::MakeFlag(raw_int());
            case FLOAT:
                return FlagData::MakeFlag(raw_float());
            case STRING:
                return FlagData::MakeFlag(raw_string());
            case BOOL:
                return FlagData::MakeFlag(raw_bool());
            default:
                WARNING_MESSAGE("Unsupported flag type for cloning");
                return nullptr;
        }
    }
}

FlagData::operator Flag()
{
    return Flag(shared_from_this());
}

ErrorContextScope::ErrorContextScope(const char* content, std::string* file)
    : success(vError.success)
    , errorType(vError.errorType)
    , fileName(vError.fileName)
    , lineContent(vError.LineContent)
    , lineNumber(vError.lineNumber)
    , columnStart(vError.column_start)
    , columnEnd(vError.column_end)
    , messageExtra(vError.messageExtra)
{
    vError.success = true;
    vError.errorType = ErrorInfos::ErrorType::NONE;
    vError.fileName = file;
    vError.lineNumber = 0;
    vError.LineContent = content;
    vError.column_start = 1;
    vError.column_end = 1;
    vError.messageExtra = nullptr;
}

ErrorContextScope::~ErrorContextScope()
{
    vError.success = success;
    vError.errorType = errorType;
    vError.fileName = fileName;
    vError.LineContent = lineContent;
    vError.lineNumber = lineNumber;
    vError.column_start = columnStart;
    vError.column_end = columnEnd;
    vError.messageExtra = messageExtra;
}

namespace {

constexpr size_t npos = std::string_view::npos;

bool isIdentifierChar(char c)
{
    return std::isalnum((unsigned char)c) || c == '_';
}

std::string_view trimView(std::string_view s)
{
    size_t b = 0;
    while (b < s.size() && std::isspace((unsigned char)s[b])) b++;
    size_t e = s.size();
    while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

size_t skipStringLiteral(std::string_view s, size_t i)
{
    char quote = s[i];
    i++;
    while (i < s.size()) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            i += 2;
            continue;
        }
        if (s[i] == quote)
            return i + 1;
        i++;
    }
    return npos;
}

size_t skipOpaque(std::string_view s, size_t i)
{
    if (s[i] == '"' || s[i] == '\'')
        return skipStringLiteral(s, i);
    if (s[i] == '$' && i + 1 < s.size() && s[i + 1] == '{') {
        size_t close = s.find('}', i + 2);
        return close == npos ? npos : close + 1;
    }
    return i;
}

size_t findClosingParen(std::string_view s, size_t openIdx)
{
    int depth = 0;
    size_t i = openIdx;
    while (i < s.size()) {
        size_t skipped = skipOpaque(s, i);
        if (skipped == npos)
            return npos;
        if (skipped != i) {
            i = skipped;
            continue;
        }
        if (s[i] == '(') {
            depth++;
        } else if (s[i] == ')') {
            depth--;
            if (depth == 0)
                return i;
        }
        i++;
    }
    return npos;
}

size_t findTopLevelKeyword(std::string_view s, std::string_view keyword)
{
    int depth = 0;
    size_t i = 0;
    while (i < s.size()) {
        size_t skipped = skipOpaque(s, i);
        if (skipped == npos)
            return npos;
        if (skipped != i) {
            i = skipped;
            continue;
        }
        char c = s[i];
        if (c == '(') {
            depth++;
        } else if (c == ')') {
            depth--;
        } else if (depth == 0 && s.compare(i, keyword.size(), keyword) == 0) {
            bool startOk = (i == 0) || !isIdentifierChar(s[i - 1]);
            size_t after = i + keyword.size();
            bool endOk = (after >= s.size()) || !isIdentifierChar(s[after]);
            if (startOk && endOk)
                return i;
        }
        i++;
    }
    return npos;
}

std::string unescapeStringLiteral(std::string_view inner)
{
    std::string out;
    out.reserve(inner.size());
    for (size_t i = 0; i < inner.size(); i++) {
        if (inner[i] == '\\' && i + 1 < inner.size()) {
            char next = inner[i + 1];
            if (next == '"' || next == '\'' || next == '\\') {
                out += next;
                i++;
                continue;
            }
        }
        out += inner[i];
    }
    return out;
}

void reportError(ErrorInfos::ErrorType type, size_t columnStart, size_t columnEnd, std::string message)
{
    vError.success = false;
    vError.errorType = type;
    vError.column_start = columnStart;
    vError.column_end = columnEnd;
    if (message.empty())
        vError.messageExtra = nullptr;
    else
        vError.setMessage(std::move(message));
    vError.printError();
}

template <typename F>
bool runTrackingErrors(F&& f)
{
    bool previous = vError.success;
    vError.success = true;
    f();
    bool ok = vError.success;
    vError.success = previous && ok;
    return ok;
}

template <typename F>
bool runInContext(const char* text, std::string* fileName, F&& f)
{
    bool ok;
    {
        ErrorContextScope scope(text, fileName);
        f();
        ok = vError.success;
    }
    if (!ok)
        vError.success = false;
    return ok;
}

template <typename F>
bool runSilently(F&& f)
{
    struct Guard {
        bool previous = vError.success;
        Guard() { ErrorInfos::silenced++; vError.success = true; }
        ~Guard() { ErrorInfos::silenced--; vError.success = previous; }
    } guard;
    f();
    return vError.success;
}

}

LogicBlock::Function::FuncType LogicBlock::Function::adaptLegacy(LegacyFuncType legacy)
{
    return [legacy = std::move(legacy)](const Arguments& args) -> Value {
        std::vector<FlagDataPtr> flags;
        flags.reserve(args.size());
        for (const Value& arg : args)
            flags.push_back(arg.toFlag());
        FlagDataPtr result = legacy(flags);
        return result ? Value::fromFlag(*result) : Value();
    };
}

std::optional<LogicBlock::Value> LogicBlock::Function::call(const Arguments& args, const std::vector<std::pair<int, int>>& argumentStringOffsets) const
{
    if (!typeChecked)
        return func(args);

    if (expectedArgTypes.size() != args.size()) {
        vError.success = false;
        vError.errorType = ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT;
        vError.setMessage("In function " + name + ", expected " +
            std::to_string(expectedArgTypes.size()) + " arguments, got " + std::to_string(args.size()) + ".");
        vError.printError();
        return std::nullopt;
    }

    for (size_t i = 0; i < expectedArgTypes.size(); i++) {
        if (expectedArgTypes[i] != args[i].type) {

            if ((expectedArgTypes[i] == FlagData::INT && args[i].type == FlagData::FLOAT) ||
                (expectedArgTypes[i] == FlagData::FLOAT && args[i].type == FlagData::INT)) {
                continue;
            }

            vError.success = false;
            vError.errorType = ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_TYPE;
            vError.setMessage("In function " + name + ", argument " +
                std::to_string(i) + ": Expected " +
                FlagData::TypeReverseMap[expectedArgTypes[i]] + ", got " +
                FlagData::TypeReverseMap[args[i].type] + ".");
            if (i < argumentStringOffsets.size()) {
                size_t base = vError.column_start;
                vError.column_start = base + argumentStringOffsets[i].first;
                vError.column_end = base + argumentStringOffsets[i].second;
            }
            vError.printError();
            return std::nullopt;
        }
    }

    return func(args);
}

void LogicBlock::registerFunction(const Function& function)
{
    functionGeneration.fetch_add(1, std::memory_order_acq_rel);
    std::vector<Function>& overloads = functions[function.getName()];
    for (Function& existing : overloads) {
        bool sameSignature = existing.isTypeChecked() == function.isTypeChecked() &&
            (!function.isTypeChecked() || existing.getArgCount() == function.getArgCount());
        if (sameSignature) {
            existing = function;
            return;
        }
    }
    overloads.push_back(function);
}

const LogicBlock::Function* LogicBlock::findFunction(const std::string& name, size_t argCount)
{
    auto it = functions.find(name);
    if (it == functions.end())
        return nullptr;

    const Function* untyped = nullptr;
    for (const Function& f : it->second) {
        if (f.isTypeChecked() && f.getArgCount() == argCount)
            return &f;
        if (!f.isTypeChecked())
            untyped = &f;
    }
    return untyped;
}

using Value = LogicBlock::Value;

void LogicBlock::Value::releaseString()
{
    if (str->refs.fetch_sub(1, std::memory_order_acq_rel) == 1)
        delete str;
}

int LogicBlock::Value::stringToInt() const
{
    if (type != FlagData::STRING)
        return 0;
    try {
        return std::stoi(text());
    } catch (...) {
        WARNING_MESSAGE("Failed to convert string to int: " + text());
        return 0;
    }
}

float LogicBlock::Value::stringToFloat() const
{
    if (type != FlagData::STRING)
        return 0.0f;
    try {
        return std::stof(text());
    } catch (...) {
        WARNING_MESSAGE("Failed to convert string to float: " + text());
        return 0.0f;
    }
}

std::string LogicBlock::Value::asString() const
{
    switch (type) {
        case FlagData::INT: return std::to_string(i);
        case FlagData::FLOAT: return std::to_string(f);
        case FlagData::BOOL: return b ? "true" : "false";
        case FlagData::STRING: return text();
        default: return std::string();
    }
}

LogicBlock::Value LogicBlock::Value::convertTo(FlagData::Type target) const
{
    if (target == type)
        return *this;
    switch (target) {
        case FlagData::INT: return Value(asInt());
        case FlagData::FLOAT: return Value(asFloat());
        case FlagData::BOOL: return Value(asBool());
        case FlagData::STRING: return Value(asString());
        default: return *this;
    }
}

FlagDataPtr LogicBlock::Value::toFlag() const
{
    switch (type) {
        case FlagData::INT: return FlagData::MakeFlag(i);
        case FlagData::FLOAT: return FlagData::MakeFlag(f);
        case FlagData::BOOL: return FlagData::MakeFlag(b);
        case FlagData::STRING: return FlagData::MakeFlag(text());
        default: return FlagData::MakeFlag("");
    }
}

struct FlagHook {
    std::string name;
    std::string target;
    std::string group;
    int priority = HookPriority::Default;
    std::shared_ptr<const LogicBlock::Expression> expression;
    const LogicBlock::LogicBytecode* nativeCode = nullptr;
    LogicBlock::LogicBytecode::NativeHook native;
    std::atomic<bool> enabled { true };
};

typedef std::shared_ptr<FlagHook> FlagHookPtr;
typedef std::vector<FlagHookPtr> FlagHookVector;

struct FlagHookList {
    std::mutex mutex;
    std::shared_ptr<const FlagHookVector> hooks = std::make_shared<const FlagHookVector>();

    std::shared_ptr<const FlagHookVector> snapshot()
    {
        std::lock_guard<std::mutex> lock(mutex);
        return hooks;
    }

    template <typename F>
    void modify(F&& f)
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto copy = std::make_shared<FlagHookVector>(*hooks);
        f(*copy);
        hooks = std::move(copy);
    }
};

namespace {

struct HookRegistry {
    std::mutex mutex;
    std::unordered_map<std::string, FlagHookPtr> byName;
    std::unordered_map<std::string, std::unique_ptr<FlagHookList>> byTarget;
    std::unordered_map<std::string, std::vector<FlagHookPtr>> byGroup;
};

HookRegistry& hookRegistry()
{
    static HookRegistry registry;
    return registry;
}

struct HookFrame {
    FlagData* flag;
    const FlagHook* const* chain;
    size_t level;
    bool hasTilde = false;
    Value tilde;
};

thread_local HookFrame* currentHookFrame = nullptr;
constexpr size_t MAX_ACTIVE_HOOKED_FLAGS = 128;
thread_local const FlagData* flagsInHooks[MAX_ACTIVE_HOOKED_FLAGS];
thread_local size_t flagsInHooksCount = 0;

constexpr size_t HOOK_CACHE_SIZE = 8;

struct HookCacheEntries {
    const FlagData* flags[HOOK_CACHE_SIZE];
    Value values[HOOK_CACHE_SIZE];
};

thread_local int hookCacheDepth = 0;
thread_local size_t hookCacheCount = 0;
thread_local HookCacheEntries hookCache;

void clearHookCache()
{
    HookCacheEntries& cache = hookCache;
    for (size_t i = 0; i < hookCacheCount; i++)
        cache.values[i] = Value();
    hookCacheCount = 0;
}

struct HookCacheScope {
    HookCacheScope() { hookCacheDepth++; }
    ~HookCacheScope()
    {
        if (--hookCacheDepth == 0 && hookCacheCount)
            clearHookCache();
    }
};

struct HookFrameMask {
    HookFrame* saved = currentHookFrame;
    HookFrameMask() { currentHookFrame = nullptr; }
    ~HookFrameMask() { currentHookFrame = saved; }
};

Value rawValue(FlagData& flag)
{
    if (flag.isLogicBlock)
        return static_cast<LogicFlag&>(flag).evaluateValue();
    switch (flag.type) {
        case FlagData::INT: return Value(flag.raw_int());
        case FlagData::FLOAT: return Value(flag.raw_float());
        case FlagData::BOOL: return Value(flag.raw_bool());
        case FlagData::STRING: return Value(flag.raw_string());
        default: return Value();
    }
}

Value evaluateHookExpression(FlagData& flag, const FlagHook* const* chain, size_t level, Value* tilde);

Value evaluateHookLevel(FlagData& flag, const FlagHook* const* chain, size_t level)
{
    if (level == 0)
        return rawValue(flag);

    const FlagHook* hook = chain[level - 1];
    if (hook->nativeCode) {
        Value tilde = evaluateHookLevel(flag, chain, level - 1);
        Value result;
        if (hook->nativeCode->evaluateNativeHook(hook->native, tilde, result))
            return result.type == flag.type ? result : result.convertTo(flag.type);
        return evaluateHookExpression(flag, chain, level, &tilde);
    }
    return evaluateHookExpression(flag, chain, level, nullptr);
}

Value evaluateHookExpression(FlagData& flag, const FlagHook* const* chain, size_t level, Value* tilde)
{
    const FlagHook* hook = chain[level - 1];
    HookFrame frame { &flag, chain, level, false, Value() };
    if (tilde) {
        frame.hasTilde = true;
        frame.tilde = std::move(*tilde);
    }

    struct Restore {
        HookFrame* previous;
        ~Restore() { currentHookFrame = previous; }
    } restore { currentHookFrame };
    currentHookFrame = &frame;

    return hook->expression->evaluateValue().convertTo(flag.type);
}

Value hookedValue(FlagData& flag)
{
    size_t active = flagsInHooksCount;
    for (size_t i = 0; i < active; i++)
        if (flagsInHooks[i] == &flag)
            return rawValue(flag);
    if (active == MAX_ACTIVE_HOOKED_FLAGS)
        return rawValue(flag);

    bool cacheable = hookCacheDepth > 0 && active == 0;
    if (cacheable) {
        HookCacheEntries& cache = hookCache;
        for (size_t i = 0; i < hookCacheCount; i++)
            if (cache.flags[i] == &flag)
                return cache.values[i];
    }

    std::shared_ptr<const FlagHookVector> hooks = flag.hooks.load(std::memory_order_relaxed)->snapshot();
    constexpr size_t INLINE_HOOKS = 16;
    const FlagHook* inlineChain[INLINE_HOOKS];
    std::vector<const FlagHook*> heapChain;
    const FlagHook** chain = inlineChain;
    if (hooks->size() > INLINE_HOOKS) {
        heapChain.resize(hooks->size());
        chain = heapChain.data();
    }
    size_t count = 0;
    for (const FlagHookPtr& hook : *hooks)
        if (hook->enabled.load(std::memory_order_relaxed))
            chain[count++] = hook.get();
    if (count == 0)
        return rawValue(flag);

    Value result;
    {
        flagsInHooks[flagsInHooksCount++] = &flag;
        struct Pop {
            ~Pop() { flagsInHooksCount--; }
        } pop;
        result = evaluateHookLevel(flag, chain, count);
    }

    if (cacheable && hookCacheCount < HOOK_CACHE_SIZE) {
        HookCacheEntries& cache = hookCache;
        cache.flags[hookCacheCount] = &flag;
        cache.values[hookCacheCount] = result;
        hookCacheCount++;
    }
    return result;
}

Value evaluateTilde(size_t column)
{
    HookFrame* frame = currentHookFrame;
    if (!frame) {
        reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column, "'~' can only be used in a hook");
        return Value(false);
    }
    if (!frame->hasTilde) {
        Value value = evaluateHookLevel(*frame->flag, frame->chain, frame->level - 1);
        frame->tilde = std::move(value);
        frame->hasTilde = true;
    }
    return frame->tilde;
}

void attachHookList(Flag& slot, FlagHookList* list)
{
    slot.hooks = list;
    if (slot.flag)
        slot.flag->hooks.store(list, std::memory_order_relaxed);
}

void attachHookList(const std::string& target, FlagHookList* list)
{
    if (Flag* slot = Loader<Flag>::getIfExist(target))
        attachHookList(*slot, list);
}

void insertByPriority(FlagHookVector& hooks, const FlagHookPtr& hook)
{
    auto at = std::upper_bound(hooks.begin(), hooks.end(), hook,
        [](const FlagHookPtr& a, const FlagHookPtr& b) { return a->priority != b->priority ? a->priority < b->priority : a->name < b->name; });
    hooks.insert(at, hook);
}

void detachHook(HookRegistry& registry, const FlagHookPtr& hook)
{
    auto list = registry.byTarget.find(hook->target);
    if (list != registry.byTarget.end())
        list->second->modify([&](FlagHookVector& hooks) {
            hooks.erase(std::remove(hooks.begin(), hooks.end(), hook), hooks.end());
        });
    auto group = registry.byGroup.find(hook->group);
    if (group != registry.byGroup.end()) {
        auto& members = group->second;
        members.erase(std::remove(members.begin(), members.end(), hook), members.end());
        if (members.empty())
            registry.byGroup.erase(group);
    }
}

}

void FlagData::invalidateHookCache()
{
    if (hookCacheCount)
        clearHookCache();
}

int FlagData::hookedInt() { return hookedValue(*this).asInt(); }
float FlagData::hookedFloat() { return hookedValue(*this).asFloat(); }
std::string FlagData::hookedString() { return hookedValue(*this).asString(); }
bool FlagData::hookedBool() { return hookedValue(*this).asBool(); }

bool Flags::addHook(const std::string& name, const std::string& target, const std::string& expression, int priority, const std::string& group)
{
    std::shared_ptr<const LogicBlock::Expression> compiled = LogicBlock::Expression::compile(expression);
    if (!compiled->isValid())
        return false;

    auto hook = std::make_shared<FlagHook>();
    hook->name = name;
    hook->target = target;
    hook->group = group;
    hook->priority = priority;
    hook->expression = std::move(compiled);
    if (const LogicBlock::LogicBytecode* code = hook->expression->getBytecode())
        if (code->matchNativeHook(hook->native))
            hook->nativeCode = code;

    FlagData::invalidateHookCache();

    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);

    std::unique_ptr<FlagHookList>& list = registry.byTarget[target];
    if (!list) {
        list = std::make_unique<FlagHookList>();
        attachHookList(target, list.get());
    }

    auto existing = registry.byName.find(name);
    if (existing != registry.byName.end() && existing->second->target == target) {
        FlagHookPtr old = existing->second;
        hook->enabled.store(old->enabled.load());
        list->modify([&](FlagHookVector& hooks) {
            if (old->priority == priority) {
                std::replace(hooks.begin(), hooks.end(), old, hook);
                return;
            }
            hooks.erase(std::remove(hooks.begin(), hooks.end(), old), hooks.end());
            insertByPriority(hooks, hook);
        });
        auto oldGroup = registry.byGroup.find(old->group);
        if (oldGroup != registry.byGroup.end()) {
            auto& members = oldGroup->second;
            members.erase(std::remove(members.begin(), members.end(), old), members.end());
            if (members.empty())
                registry.byGroup.erase(oldGroup);
        }
    } else {
        if (existing != registry.byName.end())
            detachHook(registry, existing->second);
        list->modify([&](FlagHookVector& hooks) { insertByPriority(hooks, hook); });
    }

    registry.byName[name] = hook;
    if (!group.empty())
        registry.byGroup[group].push_back(hook);
    return true;
}

bool Flags::removeHook(const std::string& name)
{
    FlagData::invalidateHookCache();
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto it = registry.byName.find(name);
    if (it == registry.byName.end())
        return false;
    detachHook(registry, it->second);
    registry.byName.erase(it);
    return true;
}

bool Flags::setHookPriority(const std::string& name, int priority)
{
    FlagData::invalidateHookCache();
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto it = registry.byName.find(name);
    if (it == registry.byName.end())
        return false;
    FlagHookPtr hook = it->second;
    if (hook->priority == priority)
        return true;
    registry.byTarget[hook->target]->modify([&](FlagHookVector& hooks) {
        hooks.erase(std::remove(hooks.begin(), hooks.end(), hook), hooks.end());
        hook->priority = priority;
        insertByPriority(hooks, hook);
    });
    return true;
}

bool Flags::setHookEnabled(const std::string& name, bool enabled)
{
    FlagData::invalidateHookCache();
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto it = registry.byName.find(name);
    if (it == registry.byName.end())
        return false;
    it->second->enabled.store(enabled, std::memory_order_relaxed);
    return true;
}

void Flags::setGroupEnabled(const std::string& group, bool enabled)
{
    FlagData::invalidateHookCache();
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto it = registry.byGroup.find(group);
    if (it == registry.byGroup.end())
        return;
    for (const FlagHookPtr& hook : it->second)
        hook->enabled.store(enabled, std::memory_order_relaxed);
}

void Flags::removeGroup(const std::string& group)
{
    FlagData::invalidateHookCache();
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto it = registry.byGroup.find(group);
    if (it == registry.byGroup.end())
        return;
    std::vector<FlagHookPtr> members = it->second;
    for (const FlagHookPtr& hook : members) {
        detachHook(registry, hook);
        registry.byName.erase(hook->name);
    }
}

bool Flags::isHookNative(const std::string& name)
{
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto it = registry.byName.find(name);
    return it != registry.byName.end() && it->second->nativeCode;
}

void Flags::attachHooks(const std::string& name, Flag& slot)
{
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto it = registry.byTarget.find(name);
    if (it != registry.byTarget.end())
        attachHookList(slot, it->second.get());
}

void Flags::reattachHooks()
{
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    for (auto& [target, list] : registry.byTarget)
        attachHookList(target, list.get());
}

void Flags::reportDormantHooks()
{
    HookRegistry& registry = hookRegistry();
    std::lock_guard<std::mutex> lock(registry.mutex);
    for (auto& [name, hook] : registry.byName)
        if (!Loader<Flag>::loadingInfos.count(hook->target) && !(Loader<Flag>::getIfExist(hook->target) && Loader<Flag>::getIfExist(hook->target)->flag))
            WARNING_MESSAGE("Hook '" + name + "' targets the flag '" + hook->target + "', which doesn't exist");
}

LogicBlock::Value LogicBlock::TildeNode::evaluate() const
{
    return evaluateTilde(column);
}

LogicBlock::Value LogicBlock::Value::fromFlag(FlagData& flag)
{
    if (flag.isHooked())
        return hookedValue(flag);
    if (flag.isLogicBlock)
        return static_cast<LogicFlag&>(flag).evaluateValue();
    if (!flag.isComputed()) {
        switch (flag.type) {
            case FlagData::INT: return Value(static_cast<IntFlag&>(flag).value);
            case FlagData::FLOAT: return Value(static_cast<FloatFlag&>(flag).value);
            case FlagData::BOOL: return Value(static_cast<BoolFlag&>(flag).value);
            case FlagData::STRING: return Value(static_cast<StrFlag&>(flag).value);
            default: break;
        }
    }
    switch (flag.type) {
        case FlagData::INT: return Value(flag.raw_int());
        case FlagData::FLOAT: return Value(flag.raw_float());
        case FlagData::BOOL: return Value(flag.raw_bool());
        case FlagData::STRING: return Value(flag.raw_string());
        default: return Value();
    }
}

LogicBlock::Value LogicBlock::Value::defaultFor(FlagData::Type type)
{
    switch (type) {
        case FlagData::FLOAT: return Value(0.0f);
        case FlagData::STRING: return Value(std::string());
        case FlagData::BOOL: return Value(false);
        default: return Value(0);
    }
}

void LogicBlock::invalidateFlagReferences()
{
    flagGeneration.fetch_add(1, std::memory_order_acq_rel);
    Flags::reattachHooks();
}

namespace {

bool equalsSlow(const Value& a, const Value& b)
{
    switch (a.type) {
        case FlagData::INT: return a.asInt() == b.asInt();
        case FlagData::FLOAT: return a.asFloat() == b.asFloat();
        case FlagData::STRING: return a.text() == b.asString();
        case FlagData::BOOL: return a.b == b.asBool();
        default:
            WARNING_MESSAGE("Unsupported flag type for equality operation");
            return false;
    }
}

inline bool valueEquals(const Value& a, const Value& b)
{
    if (a.type == FlagData::INT && b.type == FlagData::INT)
        return a.i == b.i;
    if (a.isNumeric() && b.isNumeric())
        return a.asFloat() == b.asFloat();
    return equalsSlow(a, b);
}

bool compareSlow(const Value& a, const Value& b, bool less)
{
    switch (a.type) {
        case FlagData::INT: return less ? a.asInt() < b.asInt() : a.asInt() > b.asInt();
        case FlagData::FLOAT: return less ? a.asFloat() < b.asFloat() : a.asFloat() > b.asFloat();
        default:
            WARNING_MESSAGE(less ? "Unsupported flag type for less than operation" : "Unsupported flag type for greater than operation");
            return false;
    }
}

inline bool valueLess(const Value& a, const Value& b)
{
    if (a.type == FlagData::INT && b.type == FlagData::INT)
        return a.i < b.i;
    if (a.isNumeric() && b.isNumeric())
        return a.asFloat() < b.asFloat();
    return compareSlow(a, b, true);
}

inline bool valueGreater(const Value& a, const Value& b)
{
    if (a.type == FlagData::INT && b.type == FlagData::INT)
        return a.i > b.i;
    if (a.isNumeric() && b.isNumeric())
        return a.asFloat() > b.asFloat();
    return compareSlow(a, b, false);
}

Value arithmeticSlow(const Value& a, const Value& b, char op)
{
    if (op == '+' && (a.type == FlagData::STRING || b.type == FlagData::STRING))
        return Value(a.asString() + b.asString());

    WARNING_MESSAGE(std::string("Unsupported flag type for '") + op + "' operation, returning 0");
    return Value(0);
}

Value divisionByZero(bool isFloat)
{
    if (isFloat) {
        WARNING_MESSAGE("Division by zero in float division, returning 0.0f");
        return Value(0.0f);
    }
    WARNING_MESSAGE("Division by zero in int division, returning 0");
    return Value(0);
}

template <char Op>
inline Value arithmetic(const Value& a, const Value& b)
{
    if (a.type == FlagData::INT && b.type == FlagData::INT) {
        if (Op == '+') return Value(a.i + b.i);
        if (Op == '-') return Value(a.i - b.i);
        if (Op == '*') return Value(a.i * b.i);
        if (b.i == 0) return divisionByZero(false);
        return Value(a.i / b.i);
    }

    if (a.isNumeric() && b.isNumeric()) {
        float x = a.asFloat(), y = b.asFloat();
        if (Op == '+') return Value(x + y);
        if (Op == '-') return Value(x - y);
        if (Op == '*') return Value(x * y);
        if (y == 0.0f) return divisionByZero(true);
        return Value(x / y);
    }

    return arithmeticSlow(a, b, Op);
}

}

namespace {

template <char Op>
inline void arithmeticInPlace(Value& a, const Value& b)
{
    if (a.type == FlagData::INT && b.type == FlagData::INT) {
        if (Op == '+') a.i += b.i;
        else if (Op == '-') a.i -= b.i;
        else if (Op == '*') a.i *= b.i;
        else if (b.i == 0) a = divisionByZero(false);
        else a.i /= b.i;
        return;
    }

    if (a.isNumeric() && b.isNumeric()) {
        float x = a.asFloat(), y = b.asFloat();
        if (Op == '/' && y == 0.0f) {
            a = divisionByZero(true);
            return;
        }
        a.type = FlagData::FLOAT;
        if (Op == '+') a.f = x + y;
        else if (Op == '-') a.f = x - y;
        else if (Op == '*') a.f = x * y;
        else a.f = x / y;
        return;
    }

    a = arithmeticSlow(a, b, Op);
}

enum class Comparison { EQ, NE, LT, LE, GT, GE };

template <Comparison C, typename T>
inline bool compareNumbers(T x, T y)
{
    switch (C) {
        case Comparison::EQ: return x == y;
        case Comparison::NE: return !(x == y);
        case Comparison::LT: return x < y;
        case Comparison::LE: return !(x > y);
        case Comparison::GT: return x > y;
        default: return !(x < y);
    }
}

template <Comparison C>
inline void compareInPlace(Value& a, const Value& b)
{
    bool result;
    if (a.type == FlagData::INT && b.type == FlagData::INT)
        result = compareNumbers<C>(a.i, b.i);
    else if (a.isNumeric() && b.isNumeric())
        result = compareNumbers<C>(a.asFloat(), b.asFloat());
    else {
        switch (C) {
            case Comparison::EQ: result = valueEquals(a, b); break;
            case Comparison::NE: result = !valueEquals(a, b); break;
            case Comparison::LT: result = valueLess(a, b); break;
            case Comparison::LE: result = !valueGreater(a, b); break;
            case Comparison::GT: result = valueGreater(a, b); break;
            default: result = !valueLess(a, b); break;
        }
        a = Value(result);
        return;
    }
    a.type = FlagData::BOOL;
    a.raw = 0;
    a.b = result;
}

inline void setBool(Value& a, bool value)
{
    if (a.type == FlagData::STRING) {
        a = Value(value);
        return;
    }
    a.type = FlagData::BOOL;
    a.raw = 0;
    a.b = value;
}

}

LogicBlock::Value LogicBlock::FunctionNode::evaluate() const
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
            std::string counts;
            for (size_t i = 0; i < it->second.size(); i++) {
                if (i > 0)
                    counts += (i + 1 == it->second.size()) ? " or " : ", ";
                counts += std::to_string(it->second[i].getArgCount());
            }
            reportError(ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT, errorColumn, errorColumn + functionName.size(),
                "In function " + functionName + ", expected " + counts + " arguments, got " +
                std::to_string(children.size()) + ".");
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
        result = func->call(Arguments(arguments, children.size()), argumentStringOffsets);
    });

    if (!ok)
        return Value::defaultFor(func->getReturnType());

    if (!result.has_value() || result->type == FlagData::NONE) {
        reportError(ErrorInfos::ErrorType::FUNCTION_CALL_FAILED, errorColumn, errorColumn + functionName.size(), functionName);
        return Value::defaultFor(func->getReturnType());
    }

    return std::move(*result);
}

LogicBlock::Value LogicBlock::NotOperatorNode::evaluate() const
{
    return Value(!children[0]->evaluate().asBool());
}

LogicBlock::Value LogicBlock::AdditionOperatorNode::evaluate() const
{
    Value a = children[0]->evaluate();
    Value b = children[1]->evaluate();
    return additionType == ADD ? arithmetic<'+'>(a, b) : arithmetic<'-'>(a, b);
}

LogicBlock::Value LogicBlock::MultiplicationOperatorNode::evaluate() const
{
    Value a = children[0]->evaluate();
    Value b = children[1]->evaluate();
    return multiplicationType == MULTIPLY ? arithmetic<'*'>(a, b) : arithmetic<'/'>(a, b);
}

LogicBlock::Value LogicBlock::ComparisonOperatorNode::evaluate() const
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

LogicBlock::Value LogicBlock::EqualityOperatorNode::evaluate() const
{
    bool equal = valueEquals(children[0]->evaluate(), children[1]->evaluate());
    return Value(equalityType == EQUALS ? equal : !equal);
}

LogicBlock::Value LogicBlock::LogicalAndOperatorNode::evaluate() const
{
    if (!children[0]->evaluate().asBool())
        return Value(false);
    return Value(children[1]->evaluate().asBool());
}

LogicBlock::Value LogicBlock::LogicalOrOperatorNode::evaluate() const
{
    if (children[0]->evaluate().asBool())
        return Value(true);
    return Value(children[1]->evaluate().asBool());
}

LogicBlock::Value LogicBlock::ConditionalNode::evaluate() const
{
    if (children[0]->evaluate().asBool())
        return children[1]->evaluate();
    if (children.size() > 2)
        return children[2]->evaluate();
    return Value(std::string());
}

bool LogicBlock::tokenize(std::string_view str, std::vector<Token> &tokens, std::vector<std::pair<int, int>> &tokenPositions)
{
    const size_t base = vError.column_start;
    const size_t n = str.size();
    size_t i = 0;

    auto push = [&](Token::TokenType type, std::string_view value, size_t start, size_t end) {
        tokens.emplace_back(type, std::string(value));
        tokenPositions.push_back(std::make_pair((int)start, (int)end));
    };
    auto fail = [&](ErrorInfos::ErrorType type, size_t start, size_t end, std::string message) {
        reportError(type, base + start, base + end, std::move(message));
        return false;
    };

    while (i < n) {
        char c = str[i];
        char next = (i + 1 < n) ? str[i + 1] : '\0';

        if (std::isspace((unsigned char)c)) {
            i++;
            continue;
        }

        switch (c) {
            case '(': push(Token::PARENS_OPEN, "(", i, i); i++; continue;
            case ')': push(Token::PARENS_CLOSE, ")", i, i); i++; continue;
            case '+': push(Token::ADD, "+", i, i); i++; continue;
            case '-': push(Token::SUBTRACT, "-", i, i); i++; continue;
            case '*': push(Token::MULTIPLY, "*", i, i); i++; continue;
            case '/': push(Token::DIVIDE, "/", i, i); i++; continue;
            case '&':
                if (next != '&')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '&', did you mean '&&'?");
                push(Token::LOGICAL_AND, "&&", i, i + 1); i += 2; continue;
            case '|':
                if (next != '|')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '|', did you mean '||'?");
                push(Token::LOGICAL_OR, "||", i, i + 1); i += 2; continue;
            case '!':

                if (next == '=') { push(Token::NOT_EQUALS, "!=", i, i + 1); i += 2; }
                else { push(Token::NOT, "!", i, i); i++; }
                continue;
            case '=':
                if (next != '=')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "'=' is not an operator here, use '==' to compare");
                push(Token::EQUALS, "==", i, i + 1); i += 2; continue;
            case '<':
                if (next == '=') { push(Token::LESS_THAN_OR_EQUAL, "<=", i, i + 1); i += 2; }
                else { push(Token::LESS_THAN, "<", i, i); i++; }
                continue;
            case '>':
                if (next == '=') { push(Token::GREATER_THAN_OR_EQUAL, ">=", i, i + 1); i += 2; }
                else { push(Token::GREATER_THAN, ">", i, i); i++; }
                continue;
            case ',':
                return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected ',' outside of a function call");
            case '~': push(Token::FLAG, "~", i, i); i++; continue;
            case '"':
            case '\'': {
                size_t end = skipStringLiteral(str, i);
                if (end == npos)
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, n, "unterminated string");
                push(Token::FLAG, str.substr(i, end - i), i, end - 1);
                i = end;
                continue;
            }
            default:
                break;
        }

        bool silentRef = c == '$' && next == '!' && i + 2 < n && str[i + 2] == '{';
        if ((c == '$' && next == '{') || silentRef) {
            size_t close = str.find('}', i + 2);
            if (close == npos)
                return fail(ErrorInfos::ErrorType::UNMATCHED_BRACES, i, n, silentRef ? "missing '}' for '$!{'" : "missing '}' for '${'");
            push(Token::FLAG, str.substr(i, close + 1 - i), i, close);
            i = close + 1;
            continue;
        }

        size_t start = i;
        while (i < n) {
            char w = str[i];
            if (std::isspace((unsigned char)w) || std::strchr("()&|!=<>+-*/,\"'~", w))
                break;
            if (w == '$' && i + 1 < n && str[i + 1] == '{')
                break;
            i++;
        }
        if (i == start)
            return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, std::string("unexpected character '") + c + "'");

        std::string_view word = str.substr(start, i - start);

        if (word == "if") { push(Token::IF, word, start, i - 1); continue; }
        if (word == "then") { push(Token::THEN, word, start, i - 1); continue; }
        if (word == "else") { push(Token::ELSE, word, start, i - 1); continue; }

        size_t j = i;
        while (j < n && std::isspace((unsigned char)str[j]))
            j++;
        if (j < n && str[j] == '(') {
            size_t close = findClosingParen(str, j);
            if (close == npos)
                return fail(ErrorInfos::ErrorType::UNMATCHED_PARENS, j, n, "missing ')' for function call");
            push(Token::FUNCTION, str.substr(start, close + 1 - start), start, close);
            i = close + 1;
            continue;
        }

        push(Token::FLAG, word, start, i - 1);
    }
    return true;
}

LogicBlock::OperationNodePtr LogicBlock::Token::toOperationNode(size_t column) const
{
    switch (type) {
        case FLAG: {

            if (value == "true" || value == "false") {
                return std::make_shared<FlagValueNode>(Value(value == "true"));
            }
            int intValue;
            if (isInteger(value, intValue)) {
                return std::make_shared<FlagValueNode>(Value(intValue));
            }
            float floatValue;
            if (isFloat(value, floatValue)) {
                return std::make_shared<FlagValueNode>(Value(floatValue));
            }
            if (
                value.length() >= 2 &&
                ((value.front() == '\"' && value.back() == '\"') || (value.front() == '\'' && value.back() == '\''))
            ) {
                std::string_view inner = std::string_view(value).substr(1, value.length() - 2);
                return std::make_shared<FlagValueNode>(Value(unescapeStringLiteral(inner)));
            }
            if (value.length() >= 4 && value.compare(0, 3, "$!{") == 0 && value.back() == '}')
                return std::make_shared<FlagRefNode>(value.substr(3, value.length() - 4), true, column, column + value.size() - 1);
            if (value.length() >= 3 && value[0] == '$' && value[1] == '{' && value.back() == '}')
                return std::make_shared<FlagRefNode>(value.substr(2, value.length() - 3), false, column, column + value.size() - 1);
            if (value == "~")
                return std::make_shared<TildeNode>(column);
            if (std::isalpha((unsigned char)value[0]) || value[0] == '_')
                return std::make_shared<FlagRefNode>(value, false, column, column + value.size() - 1);
            reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column + value.size() - 1,
                "unrecognized value '" + value + "' (flag names start with a letter or '_', use ${...} for other names)");
            return nullptr;
        }
        case FUNCTION:
        {

            size_t parenOpenPos = value.find('(');
            if (parenOpenPos == std::string::npos || value.back() != ')') {
                reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column + value.size() - 1, "malformed function call");
                return nullptr;
            }
            std::string functionName = std::string(trimView(std::string_view(value).substr(0, parenOpenPos)));
            size_t parenClosePos = value.size() - 1;
            std::string_view all(value);

            std::vector<std::pair<int, int>> argumentStringOffsets;
            std::vector<OperationNodePtr> argumentNodes;
            std::vector<std::pair<size_t, size_t>> pieces;
            size_t pieceStart = parenOpenPos + 1;
            int depth = 0;
            size_t i = parenOpenPos + 1;
            while (i < parenClosePos) {
                size_t skipped = skipOpaque(all, i);
                if (skipped == npos)
                    break;
                if (skipped != i) {
                    i = skipped;
                    continue;
                }
                char c = all[i];
                if (c == '(') depth++;
                else if (c == ')') depth--;
                else if (c == ',' && depth == 0) {
                    pieces.emplace_back(pieceStart, i);
                    pieceStart = i + 1;
                }
                i++;
            }
            pieces.emplace_back(pieceStart, parenClosePos);

            bool noArguments = pieces.size() == 1 && trimView(all.substr(pieces[0].first, pieces[0].second - pieces[0].first)).empty();
            if (!noArguments) {
                for (const auto& piece : pieces) {
                    size_t s = piece.first;
                    size_t e = piece.second;
                    while (s < e && std::isspace((unsigned char)all[s])) s++;
                    while (e > s && std::isspace((unsigned char)all[e - 1])) e--;
                    if (s == e) {
                        reportError(ErrorInfos::ErrorType::INVALID_ARGUMENTS, column + piece.first, column + piece.first,
                            "empty argument in call to " + functionName);
                        return nullptr;
                    }
                    argumentStringOffsets.emplace_back((int)s, (int)(e - 1));

                    size_t savedStart = vError.column_start;
                    size_t savedEnd = vError.column_end;
                    vError.column_start = column + s;
                    vError.column_end = vError.column_start;
                    OperationNodePtr argument = compileTree(all.substr(s, e - s));
                    vError.column_start = savedStart;
                    vError.column_end = savedEnd;
                    if (!argument)
                        return nullptr;
                    argumentNodes.push_back(argument);
                }
            }

            std::shared_ptr<FunctionNode> node = std::make_shared<FunctionNode>(functionName, argumentStringOffsets, column);
            for (const OperationNodePtr& argument : argumentNodes)
                node->addChild(argument);
            return node;
        }
        case LOGICAL_AND:
            return std::make_shared<LogicalAndOperatorNode>();
        case LOGICAL_OR:
            return std::make_shared<LogicalOrOperatorNode>();
        case NOT:
            return std::make_shared<NotOperatorNode>();
        case EQUALS:
            return std::make_shared<EqualityOperatorNode>(EqualityOperatorNode::EqualityType::EQUALS);
        case NOT_EQUALS:
            return std::make_shared<EqualityOperatorNode>(EqualityOperatorNode::EqualityType::NOT_EQUALS);
        case LESS_THAN:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::LESS_THAN);
        case GREATER_THAN:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::GREATER_THAN);
        case LESS_THAN_OR_EQUAL:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::LESS_THAN_OR_EQUAL);
        case GREATER_THAN_OR_EQUAL:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::GREATER_THAN_OR_EQUAL);
        case ADD:
            return std::make_shared<AdditionOperatorNode>(AdditionOperatorNode::AdditionType::ADD);
        case SUBTRACT:
            return std::make_shared<AdditionOperatorNode>(AdditionOperatorNode::AdditionType::SUBTRACT);
        case MULTIPLY:
            return std::make_shared<MultiplicationOperatorNode>(MultiplicationOperatorNode::MultiplicationType::MULTIPLY);
        case DIVIDE:
            return std::make_shared<MultiplicationOperatorNode>(MultiplicationOperatorNode::MultiplicationType::DIVIDE);
        default:
            WARNING_MESSAGE("Unsupported token type for operation node conversion");
            return nullptr;
    }
}

struct LogicBlock::Parser {
    const std::vector<Token>& tokens;
    const std::vector<std::pair<int, int>>& positions;
    size_t base;
    size_t i = 0;
    bool failed = false;

    Parser(const std::vector<Token>& t, const std::vector<std::pair<int, int>>& p, size_t b)
        : tokens(t), positions(p), base(b) { }

    bool atEnd() const { return i >= tokens.size(); }
    bool is(Token::TokenType type) const { return !atEnd() && tokens[i].type == type; }
    size_t columnOf(size_t idx) const { return base + positions[idx].first; }

    void error(ErrorInfos::ErrorType type, size_t idx, std::string message)
    {
        if (failed)
            return;
        failed = true;
        size_t start, end;
        if (idx < tokens.size()) {
            start = base + positions[idx].first;
            end = base + positions[idx].second;
        } else {
            start = end = tokens.empty() ? base : base + positions.back().second + 1;
        }
        reportError(type, start, end, std::move(message));
    }

    static int precedence(Token::TokenType type)
    {
        switch (type) {
            case Token::LOGICAL_OR: return 1;
            case Token::LOGICAL_AND: return 2;
            case Token::EQUALS:
            case Token::NOT_EQUALS: return 3;
            case Token::LESS_THAN:
            case Token::GREATER_THAN:
            case Token::LESS_THAN_OR_EQUAL:
            case Token::GREATER_THAN_OR_EQUAL: return 4;
            case Token::ADD:
            case Token::SUBTRACT: return 5;
            case Token::MULTIPLY:
            case Token::DIVIDE: return 6;
            default: return -1;
        }
    }

    OperationNodePtr makeNode(size_t idx)
    {
        OperationNodePtr node = tokens[idx].toOperationNode(columnOf(idx));
        if (!node)
            failed = true;
        return node;
    }

    OperationNodePtr parseExpression(int minPrecedence = 1)
    {
        OperationNodePtr lhs = parseUnary();
        if (!lhs)
            return nullptr;

        while (!atEnd()) {
            int p = precedence(tokens[i].type);
            if (p < minPrecedence)
                break;
            size_t opIdx = i++;
            OperationNodePtr rhs = parseExpression(p + 1);
            if (!rhs)
                return nullptr;
            OperationNodePtr node = makeNode(opIdx);
            if (!node)
                return nullptr;
            node->addChild(lhs);
            node->addChild(rhs);
            lhs = node;
        }
        return lhs;
    }

    OperationNodePtr parseUnary()
    {
        if (atEnd()) {
            error(ErrorInfos::ErrorType::SYNTAX_ERROR, i, "expected a value");
            return nullptr;
        }

        if (is(Token::NOT)) {
            i++;
            OperationNodePtr operand = parseUnary();
            if (!operand)
                return nullptr;
            OperationNodePtr node = std::make_shared<NotOperatorNode>();
            node->addChild(operand);
            return node;
        }

        if (is(Token::SUBTRACT)) {

            i++;
            OperationNodePtr operand = parseUnary();
            if (!operand)
                return nullptr;
            OperationNodePtr node = std::make_shared<MultiplicationOperatorNode>(MultiplicationOperatorNode::MULTIPLY);
            node->addChild(operand);
            node->addChild(std::make_shared<FlagValueNode>(Value(-1)));
            return node;
        }

        return parsePrimary();
    }

    OperationNodePtr parsePrimary()
    {
        const Token& token = tokens[i];
        switch (token.type) {
            case Token::PARENS_OPEN: {
                size_t openIdx = i++;
                if (is(Token::PARENS_CLOSE)) {
                    error(ErrorInfos::ErrorType::SYNTAX_ERROR, openIdx, "empty parentheses");
                    return nullptr;
                }
                OperationNodePtr inner = parseExpression();
                if (!inner)
                    return nullptr;
                if (!is(Token::PARENS_CLOSE)) {
                    error(ErrorInfos::ErrorType::UNMATCHED_PARENS, atEnd() ? openIdx : i,
                        atEnd() ? "missing ')'" : "expected ')' here");
                    return nullptr;
                }
                i++;
                return inner;
            }
            case Token::IF: {
                size_t ifIdx = i++;
                if (atEnd()) {
                    error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, ifIdx, " missing condition");
                    return nullptr;
                }
                OperationNodePtr condition = parseUnary();
                if (!condition)
                    return nullptr;
                if (!is(Token::THEN)) {
                    error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, atEnd() ? ifIdx : i,
                        " missing 'then' (put compound conditions in parentheses)");
                    return nullptr;
                }
                i++;
                OperationNodePtr thenBranch = parseUnary();
                if (!thenBranch)
                    return nullptr;
                OperationNodePtr node = std::make_shared<ConditionalNode>();
                node->addChild(condition);
                node->addChild(thenBranch);
                if (is(Token::ELSE)) {
                    i++;
                    OperationNodePtr elseBranch = parseUnary();
                    if (!elseBranch)
                        return nullptr;
                    node->addChild(elseBranch);
                }
                return node;
            }
            case Token::THEN:
            case Token::ELSE:
                error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, i, " '" + token.value + "' without 'if'");
                return nullptr;
            case Token::PARENS_CLOSE:
                error(ErrorInfos::ErrorType::UNMATCHED_PARENS, i, "unexpected ')'");
                return nullptr;
            case Token::FLAG:
            case Token::FUNCTION: {
                size_t idx = i++;
                return makeNode(idx);
            }
            default:
                error(ErrorInfos::ErrorType::SYNTAX_ERROR, i, "operator '" + token.value + "' is missing its left operand");
                return nullptr;
        }
    }
};

LogicBlock::OperationNodePtr LogicBlock::buildOperationTree(const std::vector<Token>& tokens, const std::vector<std::pair<int, int>> &tokenPositions)
{
    if (tokens.empty())
        return nullptr;

    Parser parser(tokens, tokenPositions, vError.column_start);
    OperationNodePtr root = parser.parseExpression();
    if (!root || parser.failed)
        return nullptr;

    if (!parser.atEnd()) {
        parser.error(ErrorInfos::ErrorType::SYNTAX_ERROR, parser.i, "unexpected '" + tokens[parser.i].value + "'");
        return nullptr;
    }
    return root;
}

FlagDataPtr LogicBlock::resolveFlag(const std::string& name)
{
    return Flags::getFlag(name).flag;
}

FlagData* LogicBlock::FlagRefNode::resolve() const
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

LogicBlock::Value LogicBlock::FlagRefNode::evaluate() const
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

LogicBlock::OperationNodePtr LogicBlock::compileTree(std::string_view expression)
{
    std::vector<Token> tokens;
    std::vector<std::pair<int, int>> tokenPositions;
    if (!tokenize(expression, tokens, tokenPositions) || tokens.empty())
        return nullptr;
    OperationNodePtr root = buildOperationTree(tokens, tokenPositions);
    return root ? foldConstants(root) : nullptr;
}

LogicBlock::OperationNodePtr LogicBlock::foldConstants(const OperationNodePtr& node)
{
    for (OperationNodePtr& child : node->children) {
        child = foldConstants(child);
        child->parent = node;
    }

    auto isConstant = [](const OperationNodePtr& n) { return dynamic_cast<const FlagValueNode*>(n.get()) != nullptr; };
    auto constant = [](Value v) -> OperationNodePtr { return std::make_shared<FlagValueNode>(std::move(v)); };

    switch (node->nodeType) {
        case OperationNode::VALUE:
            return node;
        case OperationNode::CONDITIONAL:
            if (!isConstant(node->children[0]))
                return node;
            if (node->children[0]->evaluate().asBool())
                return node->children[1];
            return node->children.size() > 2 ? node->children[2] : constant(Value(std::string()));
        case OperationNode::LOGICAL_AND:
        case OperationNode::LOGICAL_OR:
            if (isConstant(node->children[0])) {
                bool left = node->children[0]->evaluate().asBool();
                bool isAnd = node->nodeType == OperationNode::LOGICAL_AND;
                if (isAnd != left)
                    return constant(Value(left));
            }
            break;
        default:
            break;
    }

    for (const OperationNodePtr& child : node->children)
        if (!isConstant(child))
            return node;
    return constant(node->evaluate());
}

FlagDataPtr LogicBlock::evaluate(std::string_view expression)
{
    OperationNodePtr root = compileTree(expression);
    if (!root)
        return FlagData::MakeFlag("");

    HookCacheScope cacheScope;
    return root->evaluate().toFlag();
}

std::shared_ptr<const LogicBlock::Expression> LogicBlock::Expression::compile(std::string source, std::string* fileName)
{
    std::shared_ptr<Expression> expression(new Expression());
    expression->source = std::move(source);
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
    });
    return expression;
}

LogicBlock::Value LogicBlock::Expression::evaluateValue(bool* success, std::string* fileName) const
{
    HookCacheScope cacheScope;
    Value result;
    bool ok = false;
    if (valid)
        ok = runInContext(source.c_str(), fileName, [&] { result = root ? root->evaluate() : bytecode.evaluate(); });
    else {
        vError.success = false;
        result = Value(std::string());
    }
    if (success)
        *success = ok;
    return result;
}

FlagDataPtr LogicBlock::Expression::evaluate(bool* success, std::string* fileName) const
{
    return evaluateValue(success, fileName).toFlag();
}

std::string LogicFlag::getLogicBlock() const
{
    std::lock_guard<std::mutex> lock(compileMutex);
    return logicBlock;
}

void LogicFlag::setLogicBlock(const std::string& logic)
{
    FlagData::invalidateHookCache();
    std::lock_guard<std::mutex> lock(compileMutex);
    logicBlock = logic;
    expression.store(nullptr, std::memory_order_release);
}

const LogicBlock::Expression* LogicFlag::getExpression()
{
    const LogicBlock::Expression* e = expression.load(std::memory_order_acquire);
    if (e)
        return e;

    std::lock_guard<std::mutex> lock(compileMutex);
    e = expression.load(std::memory_order_acquire);
    if (!e) {
        compiled.push_back(LogicBlock::Expression::compile(logicBlock));
        e = compiled.back().get();
        expression.store(e, std::memory_order_release);
    }
    return e;
}

LogicBlock::Value LogicFlag::evaluateValue()
{
    const LogicBlock::Expression* e = getExpression();
    if (!e->isValid()) {
        vError.success = false;
        return LogicBlock::Value::defaultFor(type);
    }

    if (depth >= LogicBlock::MAX_LOGIC_FLAG_DEPTH) {
        runInContext(e->getSource().c_str(), nullptr, [&] {
            reportError(ErrorInfos::ErrorType::RECURSION_LIMIT, 0, 0,
                "logic flags nested more than " + std::to_string(LogicBlock::MAX_LOGIC_FLAG_DEPTH) +
                " levels deep, check for logic flags that reference each other");
        });
        return LogicBlock::Value::defaultFor(type);
    }

    struct DepthGuard {
        DepthGuard() { depth++; }
        ~DepthGuard() { depth--; }
    } guard;
    HookFrameMask mask;

    return e->evaluateValue().convertTo(type);
}

FlagDataPtr LogicBlock::evaluateIsolated(const std::string& expression, bool* success, std::string* fileName)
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

void LogicBlock::expandInto(std::string_view text, std::string& out)
{
    const size_t n = text.size();
    size_t lineNumber = 0;
    size_t lineStart = 0;
    size_t lineScan = 0;
    auto updateLine = [&](size_t upTo) {
        for (; lineScan < upTo; lineScan++) {
            if (text[lineScan] == '\n') {
                lineNumber++;
                lineStart = lineScan + 1;
            }
        }
        vError.lineNumber = (int)lineNumber;
    };

    size_t i = 0;
    while (i < n) {
        char c = text[i];

        if (c == '\\' && i + 1 < n) {
            out.append(text.substr(i, 2));
            i += 2;
            continue;
        }

        bool silent = c == '$' && i + 2 < n && text[i + 1] == '!' && (text[i + 2] == '(' || text[i + 2] == '{');
        if (silent || (c == '$' && i + 1 < n && (text[i + 1] == '(' || text[i + 1] == '{'))) {
            updateLine(i);
            size_t column = i - lineStart + 1;
            size_t open = i + (silent ? 2 : 1);
            const char* prefix = silent ? (text[open] == '(' ? "$!(" : "$!{") : (text[open] == '(' ? "$(" : "${");

            size_t close = text[open] == '(' ? findClosingParen(text, open) : text.find('}', open + 1);
            if (close == npos) {
                if (text[open] == '(')
                    reportError(ErrorInfos::ErrorType::UNMATCHED_PARENS, column, open - i + column, std::string("missing ')' for '") + prefix + "'");
                else
                    reportError(ErrorInfos::ErrorType::UNMATCHED_BRACES, column, open - i + column, std::string("missing '}' for '") + prefix + "'");
                out.append(text.substr(i));
                return;
            }

            std::string_view inner = text.substr(open + 1, close - (open + 1));
            std::string value;
            auto produce = [&] {
                if (text[open] == '(') {
                    vError.column_start = column + (open - i) + 1;
                    vError.column_end = vError.column_start;
                    value = evaluate(inner)->as_string();
                } else {
                    std::string name(inner);
                    FlagDataPtr flag = resolveFlag(name);
                    if (flag)
                        value = flag->as_string();
                    else
                        reportError(ErrorInfos::ErrorType::UNKNOWN_FLAG, column, column + (close - i), name);
                }
            };

            if (silent) {
                if (runSilently(produce))
                    out += value;
            } else {
                produce();
                out += value;
            }
            i = close + 1;
            continue;
        }

        out += c;
        i++;
    }
}

std::string LogicBlock::expand(const std::string& text, std::string* filename)
{
    vError.clear();
    vError.fileName = filename;
    vError.lineNumber = 0;
    vError.LineContent = text.c_str();

    std::string out;
    out.reserve(text.size());
    expandInto(text, out);

    vError.LineContent = nullptr;
    vError.fileName = nullptr;
    return out;
}

std::string LogicBlock::expandTemplate(const std::string& text)
{
    if (templateDepth >= MAX_TEMPLATE_DEPTH) {
        {
            ErrorContextScope scope(text.c_str());
            reportError(ErrorInfos::ErrorType::RECURSION_LIMIT, 0, 0,
                "template flags nested more than " + std::to_string(MAX_TEMPLATE_DEPTH) +
                " levels deep, check for templates that reference each other");
        }
        vError.success = false;
        return "";
    }

    struct DepthGuard {
        DepthGuard() { templateDepth++; }
        ~DepthGuard() { templateDepth--; }
    } guard;
    HookFrameMask mask;

    std::string out;
    bool ok;
    {
        ErrorContextScope scope(text.c_str());
        out.reserve(text.size());
        expandInto(text, out);
        ok = vError.success;
    }
    if (!ok)
        vError.success = false;
    return out;
}

void LogicBlock::parse_string(std::string& str, std::string* filename)
{

    str = expand(str, filename);
}

FlagDataPtr LogicBlock::parse_substring(const std::string& str, size_t idx_start, size_t idx_end)
{
    return evaluate(std::string_view(str).substr(idx_start, idx_end - idx_start));
}

void writeInBuffer(
    char **buffer,
    char **writeHead,
    const char *readHead,
    size_t size,
    size_t & allocated
)
{
    size_t wanted = ((*writeHead)-(*buffer)+size);
    if(wanted > allocated)
    {
        if (allocated == 0)
            allocated = 1;
        while(wanted > allocated) allocated *= 2;

        char *newBuffer = new char[allocated];

        size_t writeHeadPos = (*writeHead)-(*buffer);
        memcpy(newBuffer, *buffer, writeHeadPos);

        delete [] *buffer;
        *writeHead = newBuffer+writeHeadPos;
        *buffer = newBuffer;
    }

    memcpy(*writeHead, readHead, size);
    *writeHead += size;
};

void LogicBlock::parse_string_cstr(char ** input, size_t &len, size_t allocated, std::string* filename)
{
    std::string out = expand(std::string(*input, len), filename);

    char* writeHead = *input;
    writeInBuffer(input, &writeHead, out.c_str(), out.size() + 1, allocated);
    len = out.size();
}

FlagDataPtr LogicBlock::parse_substring_cstr(const char* input, const size_t len, const size_t idx_start, const size_t idx_end)
{
    (void)len;
    return evaluate(std::string_view(input + idx_start, idx_end - idx_start));
}

std::optional<LogicBlock::Assignment> LogicBlock::Assignment::parse(std::string_view text, std::string* fileName)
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
        while (i < n && !std::isspace((unsigned char)src[i]) && !std::strchr("+-*/=", src[i]))
            i++;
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
        return fail(i, i, "expected =, +=, -=, *=, /=, ++ or -- after the flag name");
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
            return fail(i, n, "'" + op + "' doesn't take a value");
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

bool LogicBlock::Assignment::execute(std::string* fileName) const
{
    if (!condition.empty()) {
        std::shared_ptr<const Expression> conditionExpression = compiledCondition ? compiledCondition : Expression::compile(condition, fileName);
        bool ok = true;
        Value conditionValue = conditionExpression->evaluateValue(&ok, fileName);
        if (!ok || !conditionValue.asBool())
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
            "can't assign to '" + flagName + "': its value is computed (script, logic block or template flag)");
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
        case FlagData::STRING:
        default:
            target = value.asString();
            break;
    }
    return true;
}

void LogicBlock::registerAllFunctions()
{
    LogicBlock::registerFunction(
        LogicBlock::Function(
            "base",
            FlagData::Type::STRING,
            {
                FlagData::Type::STRING
            },
            [](const Arguments& args) -> Value
            {
                Flag& slot = Flags::getFlag(args[0].asString());
                if (!slot.flag)
                    return Value();
                return rawValue(*slot.flag);
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "pow",
            FlagData::Type::FLOAT,
            {
                FlagData::Type::FLOAT,
                FlagData::Type::FLOAT
            },
            [](const Arguments& args) -> Value
            {
                return Value((float)std::pow((double)args[0].asFloat(), (double)args[1].asFloat()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "print",
            FlagData::Type::STRING,
            {
                FlagData::Type::STRING
            },
            [](const Arguments& args) -> Value
            {
                std::cout << args[0].asString() << std::endl;
                return Value(std::string());
            }
        )
    );
}

void ErrorInfos::clear()
{
    success = true;
    errorType = ErrorType::NONE;
    fileName = nullptr;
    LineContent = nullptr;
    messageExtra = nullptr;
    lineNumber = -1;
    column_start = 0;
    column_end = 0;
}

void ErrorInfos::printError() const
{
    if (success || silenced > 0)
        return;

    const std::string extra = messageExtra ? *messageExtra : std::string();
    auto withExtra = [&](const std::string& label) {
        return extra.empty() ? label : label + ": " + extra;
    };

    std::string errorMsg = "Error: ";
    switch (errorType) {
        case ErrorType::UNKNOWN_FLAG:
            errorMsg += "Unknown flag: " + extra;
            break;
        case ErrorType::UNSUPPORTED_OPERATION:
            errorMsg += withExtra("Unsupported operation");
            break;
        case ErrorType::SYNTAX_ERROR:
            errorMsg += withExtra("Syntax error");
            break;
        case ErrorType::UNMATCHED_PARENS:
            errorMsg += withExtra("Unmatched parentheses");
            break;
        case ErrorType::UNMATCHED_BRACES:
            errorMsg += withExtra("Unmatched braces");
            break;
        case ErrorType::UNKNOWN_FUNCTION:
            errorMsg += "Unknown function: " + extra;
            break;
        case ErrorType::FUNCTION_CALL_FAILED:
            errorMsg += withExtra("Function call failed");
            break;
        case ErrorType::INVALID_ARGUMENTS:
            errorMsg += "Invalid argument: " + extra;
            break;
        case ErrorType::MALFORMED_IF_STATEMENT:
            errorMsg += "Malformed if statement:" + extra;
            break;
        case ErrorType::FUNCTION_CALL_ERROR_COUNT:
            errorMsg += "Wrong number of arguments in function call. " + extra;
            break;
        case ErrorType::FUNCTION_CALL_ERROR_TYPE:
            errorMsg += "Wrong argument type in function call. " + extra;
            break;
        case ErrorType::INVALID_ASSIGNMENT:
            errorMsg += withExtra("Invalid assignment");
            break;
        case ErrorType::RECURSION_LIMIT:
            errorMsg += withExtra("Recursion too deep");
            break;
        default:
            errorMsg += "Unknown error";
            break;
    }

    if (vError.column_start > 0 && LineContent != nullptr)
    {
        std::string line = getLineFromString(LineContent, lineNumber);

        size_t tabCount = 0;
        for (size_t i = 0; i < vError.column_start - 1 && i < line.length(); i++) {
            if (line[i] == '\t') {
                tabCount++;
            }
        }

        std::string adjustedLine;
        for (char c : line) {
            if (c == '\t') {
                adjustedLine += "    ";
            } else {
                adjustedLine += c;
            }
        }
        line = adjustedLine;
        size_t adjustedColumnStart = vError.column_start + tabCount * 3; // each tab is replaced by 4 spaces, so we add 3 extra spaces
        vError.column_start = adjustedColumnStart;
        size_t adjustedColumnEnd = vError.column_end + tabCount * 3;
        vError.column_end = adjustedColumnEnd;

        std::cerr << TERMINAL_ERROR << "ERROR   |" << TERMINAL_RESET << " While Parsing Logic Block: " << TERMINAL_INFO << TERMINAL_BOLD << "\"" << line << "\"";
        if (fileName != nullptr) {
            std::cerr << TERMINAL_RESET << " in file " << TERMINAL_FILENAME << *fileName;
            if (lineNumber > 0) {
                std::cerr << ":" << lineNumber;
            }
        }
        std::cerr << "\n";
        std::cerr << TERMINAL_ERROR << "        |> " << errorMsg << "\n";
        std::cerr << "           \"" << line << "\"\n            ";
        for (size_t i = 0; i < vError.column_start - 1; i++) {
            std::cerr << " ";
        }
        std::cerr << "^";

        if (vError.column_end > vError.column_start)
        {
            for (size_t i = vError.column_start + 1; i < vError.column_end; i++) {
                std::cerr << "~";
            }
        }
        std::cerr << "\n\n";

        std::cerr << TERMINAL_RESET;
    }
    else
    {

        std::cerr << TERMINAL_ERROR << "ERROR   |" << TERMINAL_RESET << " While Parsing Logic Block";
        if (fileName != nullptr)
            std::cerr << " in file " << TERMINAL_FILENAME << *fileName << TERMINAL_RESET;
        std::cerr << "\n" << TERMINAL_ERROR << "        |> " << errorMsg << "\n\n" << TERMINAL_RESET;
    }
}

using LogicBytecode = LogicBlock::LogicBytecode;

struct LogicBlock::LogicBytecode::Builder {
    LogicBytecode& out;
    size_t depth = 0;
    bool ok = true;
    std::unordered_map<std::string, arg_t> flagIndex;

    Builder(LogicBytecode& target) : out(target) {}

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
        generate(node->children[0]);
        if (auto right = dynamic_cast<const FlagValueNode*>(node->children[1].get())) {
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

        if (auto tilde = dynamic_cast<const TildeNode*>(n)) {
            uint32_t column = static_cast<uint32_t>(tilde->column);
            emit(LOAD_TILDE, 0, 0, { column, column });
            push();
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

bool LogicBytecode::build(const OperationNodePtr& root)
{
    program.clear();
    columns.clear();
    constants.clear();
    flagTable.clear();
    functionTable.clear();
    maxDepth = 0;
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
        maxDepth = 0;
        return false;
    }

    program.shrink_to_fit();
    columns.shrink_to_fit();
    constants.shrink_to_fit();
    flagTable.shrink_to_fit();
    functionTable.shrink_to_fit();
    return true;
}

inline FlagData* LogicBytecode::cachedFlag(const FlagEntry& entry) const
{
    uint32_t generation = flagGeneration.load(std::memory_order_acquire);
    Flag* cached = entry.slot.load(std::memory_order_acquire);
    if (!cached || entry.generation.load(std::memory_order_acquire) != generation) [[unlikely]] {
        cached = &Flags::getFlag(entry.name);
        if (!cached->flag)
            return nullptr;
        entry.slot.store(cached, std::memory_order_release);
        entry.generation.store(generation, std::memory_order_release);
    }
    return cached->flag.get();
}

LogicBlock::Value LogicBytecode::evaluate() const
{
    if (program.empty()) {
        reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, 0, 0, "evaluating bytecode that wasn't built");
        return Value();
    }

    Stack stack(maxDepth);
    Value* v = stack.data;
    size_t top = 0;
    const Instruction* begin = program.data();
    const Instruction* ip = begin;

    static_assert(RETURN == 0x01 && TO_BOOL == 0x16 && ADD_CONST == 0x17 && GE_CONST == 0x20 && LOAD_TILDE == 0x21, "dispatch table must match the opcode values");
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
        &&op_LOAD_TILDE,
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
    VM_OP(LOAD_TILDE) v[top++] = evaluateTilde(columns[ip - begin].first); VM_NEXT();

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

    VM_OP(NOT) setBool(v[top - 1], !v[top - 1].asBool()); VM_NEXT();
    VM_OP(TO_BOOL) setBool(v[top - 1], v[top - 1].asBool()); VM_NEXT();

    VM_OP(JUMP) ip += ip->arg - 1; VM_NEXT();
    VM_OP(JUMP_IF_FALSE)
        if (!v[--top].asBool())
            ip += ip->arg - 1;
        VM_NEXT();
    VM_OP(JUMP_IF_FALSE_KEEP)
        if (!v[top - 1].asBool()) {
            v[top - 1] = Value(false);
            ip += ip->arg - 1;
        } else
            top--;
        VM_NEXT();
    VM_OP(JUMP_IF_TRUE_KEEP)
        if (v[top - 1].asBool()) {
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

    VM_OP(RETURN) return std::move(v[top - 1]);

    op_INVALID:
    reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, 0, 0, "invalid bytecode instruction");
    return Value();

#undef VM_OP
#undef VM_NEXT
}

bool LogicBytecode::matchNativeHook(NativeHook& out) const
{
    enum Wildcard : u8 { ARITHMETIC = 0xF0, ARITHMETIC_CONST = 0xF1 };

    auto arithmeticOp = [](Opcode op) -> Opcode {
        return op >= ADD_CONST && op <= DIV_CONST ? Opcode(ADD + (op - ADD_CONST)) : op;
    };
    static constexpr auto tilde = []() { return NativeOperand { NativeOperand::TILDE, 0 }; };
    static constexpr auto constant = [](const Instruction& i) { return NativeOperand { NativeOperand::CONSTANT, i.arg }; };
    static constexpr auto flag = [](const Instruction& i) { return NativeOperand { NativeOperand::FLAG, i.arg }; };

    struct Pattern {
        std::vector<u8> ops;
        void (*build)(const Instruction* code, NativeHook& out);
    };

    static const Pattern patterns[] = {
        { { LOAD_TILDE, ARITHMETIC_CONST, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[1].op, tilde(), constant(c[1]) }; } },
        { { LOAD_TILDE, LOAD_CONST, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, tilde(), constant(c[1]) }; } },
        { { LOAD_CONST, LOAD_TILDE, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, constant(c[0]), tilde() }; } },
        { { LOAD_TILDE, LOAD_FLAG, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, tilde(), flag(c[1]) }; } },
        { { LOAD_FLAG, LOAD_TILDE, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, flag(c[0]), tilde() }; } },
        { { LOAD_TILDE, LOAD_TILDE, ARITHMETIC, RETURN }, [](const Instruction* c, NativeHook& h) { h = { c[2].op, tilde(), tilde() }; } },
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

bool LogicBytecode::evaluateNativeHook(const NativeHook& hook, const Value& tilde, Value& out) const
{
    auto operand = [&](const NativeOperand& o, Value& value) -> bool {
        switch (o.kind) {
            case NativeOperand::TILDE: value = tilde; return true;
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

LogicBlock::Value LogicBytecode::readFlag(size_t pc, bool silent) const
{
    const FlagEntry& entry = flagTable[program[pc].arg];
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
        reportError(ErrorInfos::ErrorType::UNKNOWN_FLAG, columns[pc].first, columns[pc].second, entry.name);
        return Value(false);
    }
    return Value::fromFlag(*flag);
}

LogicBlock::Value LogicBytecode::call(size_t pc, Value* args) const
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
        auto it = functions.find(entry.name);
        if (it == functions.end()) {
            reportError(ErrorInfos::ErrorType::UNKNOWN_FUNCTION, columnStart, columnEnd, entry.name);
        } else {
            std::string counts;
            for (size_t i = 0; i < it->second.size(); i++) {
                if (i > 0)
                    counts += (i + 1 == it->second.size()) ? " or " : ", ";
                counts += std::to_string(it->second[i].getArgCount());
            }
            reportError(ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT, columnStart, columnEnd,
                "In function " + entry.name + ", expected " + counts + " arguments, got " +
                std::to_string(entry.argumentCount) + ".");
        }
        return Value(0);
    }

    if (!vError.success)
        return Value::defaultFor(func->getReturnType());

    std::optional<Value> result;
    bool ok = runTrackingErrors([&] {
        vError.column_start = columnStart;
        vError.column_end = columnEnd;
        result = func->call(Arguments(args, instruction.count), entry.argumentOffsets);
    });

    if (!ok)
        return Value::defaultFor(func->getReturnType());

    if (!result.has_value() || result->type == FlagData::NONE) {
        reportError(ErrorInfos::ErrorType::FUNCTION_CALL_FAILED, columnStart, columnEnd, entry.name);
        return Value::defaultFor(func->getReturnType());
    }

    return std::move(*result);
}

namespace {
struct HookPriorityName { const char* name; int value; };
constexpr HookPriorityName hookPriorityNames[] = {
    { "base", HookPriority::Base }, { "very_high", HookPriority::VeryHigh },
    { "additive", HookPriority::Additive }, { "high", HookPriority::High },
    { "multiplicative", HookPriority::Multiplicative }, { "low", HookPriority::Low },
    { "override", HookPriority::Override }, { "very_low", HookPriority::VeryLow },
};
constexpr int canonicalHookPriorities[] = { 0, 2, 4, 6 };

bool equalsIgnoreCase(std::string_view a, const char* b)
{
    size_t i = 0;
    for (; i < a.size() && b[i]; i++)
        if (std::tolower((unsigned char)a[i]) != b[i])
            return false;
    return i == a.size() && !b[i];
}

bool parseSignedDigits(std::string_view text, long long& out)
{
    size_t i = 0;
    bool negative = false;
    if (i < text.size() && (text[i] == '+' || text[i] == '-'))
        negative = text[i++] == '-';
    if (i == text.size())
        return false;
    long long value = 0;
    for (; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9')
            return false;
        value = value * 10 + (text[i] - '0');
        if (value > 4294967296LL)
            return false;
    }
    out = negative ? -value : value;
    return true;
}
}

bool HookPriority::parse(std::string_view text, int& out)
{
    long long value = 0;
    size_t split = text.find_first_of("+-", 1);
    std::string_view base = text.substr(0, split);
    if (!base.empty() && (std::isalpha((unsigned char)base[0]) || base[0] == '_')) {
        const HookPriorityName* found = nullptr;
        for (const auto& entry : hookPriorityNames)
            if (equalsIgnoreCase(base, entry.name))
                found = &entry;
        if (!found)
            return false;
        long long offset = 0;
        if (split != std::string_view::npos && !parseSignedDigits(text.substr(split), offset))
            return false;
        value = found->value + offset;
    } else if (!parseSignedDigits(text, value)) {
        return false;
    }
    if (value < INT32_MIN || value > INT32_MAX)
        return false;
    out = (int)value;
    return true;
}

std::string HookPriority::name(int priority)
{
    const HookPriorityName* best = &hookPriorityNames[canonicalHookPriorities[0]];
    for (int index : canonicalHookPriorities) {
        const HookPriorityName& entry = hookPriorityNames[index];
        if (std::llabs((long long)priority - entry.value) < std::llabs((long long)priority - best->value))
            best = &entry;
    }
    long long offset = (long long)priority - best->value;
    if (offset == 0)
        return best->name;
    return std::string(best->name) + (offset > 0 ? "+" : "") + std::to_string(offset);
}
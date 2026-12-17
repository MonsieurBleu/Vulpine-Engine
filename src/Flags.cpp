#include "Flags.hpp"
#include "AssetManager.hpp"
#include "AssetManagerUtils.hpp"
#include "MathsUtils.hpp"
#include "Utils.hpp"
#include <climits>
#include <array>
#include <utility>
#include <algorithm>
#include <charconv>
#include <cctype>
#include <mutex>
#include <unordered_set>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <filesystem>
#ifndef _WIN32
#include <stacktrace>
#endif

thread_local ErrorInfos vError;
LogicOriginPtr& loadingOrigin()
{
    thread_local LogicOriginPtr origin;
    return origin;
}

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

FlagDataPtr FlagData::MakeFlag(const vec2& value) {
    return std::make_shared<Vec2Flag>(value);
}

FlagDataPtr FlagData::MakeFlag(const vec3& value) {
    return std::make_shared<Vec3Flag>(value);
}

FlagDataPtr FlagData::MakeFlag(const vec4& value) {
    return std::make_shared<Vec4Flag>(value);
}

FlagDataPtr FlagData::MakeFlag(const quat& value) {
    return std::make_shared<QuatFlag>(value);
}

FlagDataPtr FlagData::MakeFlag(const EntityRef& value) {
    return std::make_shared<EntityFlag>(value);
}

FlagDataPtr FlagData::MakeLogicFlag(Type type, const std::string& logicBlock) {
    return std::make_shared<LogicFlag>(type, logicBlock);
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
FlagDataPtr FlagData::MakeFlagFromScript<vec2>(const std::string& scriptName) {
    return std::make_shared<Vec2ScriptFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<vec3>(const std::string& scriptName) {
    return std::make_shared<Vec3ScriptFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<vec4>(const std::string& scriptName) {
    return std::make_shared<Vec4ScriptFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<quat>(const std::string& scriptName) {
    return std::make_shared<QuatScriptFlag>(scriptName);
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
    return LogicBlock::expandTemplate(value, origin.get());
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

namespace {

struct MissingFlag : FlagData {
    MissingFlag()
        : FlagData(NONE)
    {
    }
    int raw_int() override { return 0; }
    float raw_float() override { return 0.0f; }
    std::string raw_string() override { return std::string(); }
    bool raw_bool() override { return false; }
};

struct MissingFlagName {
    const Flag* slot = nullptr;
    std::string name;
};

thread_local MissingFlagName lastMissingFlag;

struct RuntimeFlags {
    std::mutex mutex;
    std::unordered_map<std::string, Flag> slots;
};

RuntimeFlags& runtimeFlags()
{
    static RuntimeFlags flags;
    return flags;
}

Flag* existingSlot(const std::string& name)
{
    if (Flag* slot = Loader<Flag>::getIfExist(name))
        return slot;
    RuntimeFlags& runtime = runtimeFlags();
    std::lock_guard<std::mutex> lock(runtime.mutex);
    auto it = runtime.slots.find(name);
    return it == runtime.slots.end() ? nullptr : &it->second;
}

Flag& runtimeSlot(const std::string& name)
{
    Flag* slot;
    bool created;
    {
        RuntimeFlags& runtime = runtimeFlags();
        std::lock_guard<std::mutex> lock(runtime.mutex);
        auto [it, inserted] = runtime.slots.try_emplace(name);
        slot = &it->second;
        created = inserted;
    }
    if (created)
        Flags::attachHooks(name, *slot);
    return *slot;
}

[[gnu::noinline, gnu::cold]] void noteMissingFlag(const std::string& name, const Flag& slot)
{
    lastMissingFlag.slot = &slot;
    lastMissingFlag.name = name;
}

}

Flag& Flags::getFlag(const std::string& name) {
    // auto it = .find(name);
    // if (it != .end()) {
    //     return it->second;
    // }

    // [name] = Flag();
    // return [name];

    Flag* slot = existingSlot(name);
    if (!slot)
        slot = Loader<Flag>::loadingInfos.count(name) ? &Loader<Flag>::get(name, true) : &runtimeSlot(name);
    if (!slot->flag)
        noteMissingFlag(name, *slot);
    return *slot;
}

bool Flags::remove(const std::string& name)
{
    Flag* slot = existingSlot(name);
    if (!slot || !slot->flag)
        return false;
    slot->setData(nullptr);
    return true;
}

FlagData* Flags::tryFlag(const std::string& name)
{
    Flag* slot = existingSlot(name);
    if (!slot && Loader<Flag>::loadingInfos.find(name) != Loader<Flag>::loadingInfos.end())
        slot = &Loader<Flag>::get(name, true);
    return slot ? slot->flag.get() : nullptr;
}

FlagData* Flag::missing() const
{
    static MissingFlag sentinel;
    std::string key;
    std::string name;
    if (lastMissingFlag.slot == this) {
        name = std::move(lastMissingFlag.name);
        key = name;
    } else {
        key = "@" + std::to_string(reinterpret_cast<uintptr_t>(this));
    }
    lastMissingFlag.slot = nullptr;

    static std::mutex mutex;
    static std::unordered_set<std::string> warned;
    bool first;
    {
        std::lock_guard<std::mutex> lock(mutex);
        first = warned.insert(key).second;
    }
    if (first) {
        if (name.empty())
            WARNING_MESSAGE("Using a flag that has no value")
        else
            WARNING_MESSAGE("Unknown flag: " + name)
    }
    return &sentinel;
}

Flag& Flags::getFlagLocal(const std::string& name) {
    Flag& slot = flags[name];
    if (!slot.flag)
        noteMissingFlag(name, slot);
    return slot;
}

FlagData& FlagData::operator=(int v)
{
    invalidateHookCache();
    if(type != INT) {
        WARNING_MESSAGE("Can't assign int to non-int Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Can't assign int to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Can't assign int to logic block Flag");
        return *this;
    }

    static_cast<IntFlag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(float v)
{
    invalidateHookCache();
    if(type != FLOAT) {
        WARNING_MESSAGE("Can't assign float to non-float Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Can't assign float to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Can't assign float to logic block Flag");
        return *this;
    }

    static_cast<FloatFlag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(const std::string& v)
{
    invalidateHookCache();
    if(type != STRING) {
        WARNING_MESSAGE("Can't assign string to non-string Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Can't assign string to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Can't assign string to logic block Flag");
        return *this;
    }

    if(isTemplate) {

        WARNING_MESSAGE("Can't assign string to template Flag");
        return *this;
    }

    static_cast<StrFlag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(bool v)
{
    invalidateHookCache();
    if(type != BOOL) {
        WARNING_MESSAGE("Can't assign bool to non-bool Flag");
        return *this;
    }

    if(isScripted) {
        WARNING_MESSAGE("Can't assign bool to scripted Flag");
        return *this;
    }

    if(isLogicBlock) {
        WARNING_MESSAGE("Can't assign bool to logic block Flag");
        return *this;
    }

    static_cast<BoolFlag*>(this)->value = v;
    return *this;
}

namespace {

bool checkAssignable(FlagData& flag, FlagData::Type type)
{
    FlagData::invalidateHookCache();
    const char* name = FlagData::TypeReverseMap[type].c_str();
    if (flag.type != type) {
        WARNING_MESSAGE("Can't assign ", name, " to a ", flag.typeToString(), " Flag");
        return false;
    }
    if (flag.isComputed()) {
        WARNING_MESSAGE("Can't assign ", name, " to a computed Flag");
        return false;
    }
    return true;
}

}

FlagData& FlagData::operator=(const vec2& v)
{
    if (checkAssignable(*this, VEC2))
        static_cast<Vec2Flag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(const vec3& v)
{
    if (checkAssignable(*this, VEC3))
        static_cast<Vec3Flag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(const vec4& v)
{
    if (checkAssignable(*this, VEC4))
        static_cast<Vec4Flag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(const quat& v)
{
    if (checkAssignable(*this, QUAT))
        static_cast<QuatFlag*>(this)->value = v;
    return *this;
}

FlagData& FlagData::operator=(EntityRef v)
{
    if (checkAssignable(*this, ENTITY))
        static_cast<EntityFlag*>(this)->set(std::move(v));
    return *this;
}

template <>
FlagData& FlagData::operator=<int>(const ScriptNameWrapper& v)
{
    if(type != INT) {
        WARNING_MESSAGE("Can't assign scripted int to non-int Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Can't assign scripted int to non-scripted Flag");
        return *this;
    }

    static_cast<IntScriptFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<float>(const ScriptNameWrapper& v)
{
    if(type != FLOAT) {
        WARNING_MESSAGE("Can't assign scripted float to non-float Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Can't assign scripted float to non-scripted Flag");
        return *this;
    }

    static_cast<FloatScriptFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<std::string>(const ScriptNameWrapper& v)
{
    if(type != STRING) {
        WARNING_MESSAGE("Can't assign scripted string to non-string Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Can't assign scripted string to non-scripted Flag");
        return *this;
    }

    static_cast<StrScriptFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<bool>(const ScriptNameWrapper& v)
{
    if(type != BOOL) {
        WARNING_MESSAGE("Can't assign scripted bool to non-bool Flag");
        return *this;
    }

    if(!isScripted) {
        WARNING_MESSAGE("Can't assign scripted bool to non-scripted Flag");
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
        case VEC2: return "vec2";
        case VEC3: return "vec3";
        case VEC4: return "vec4";
        case QUAT: return "quat";
        case ENTITY: return "entity";
        case NONE: return "none";
        default: return "unknown";
    }
}

static std::string vectorFileText(FlagData& flag)
{
    float c[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    int count = 4;
    switch (flag.type) {
        case FlagData::VEC2: { vec2 v = static_cast<Vec2Flag&>(flag).value; c[0] = v.x; c[1] = v.y; count = 2; break; }
        case FlagData::VEC3: { vec3 v = static_cast<Vec3Flag&>(flag).value; c[0] = v.x; c[1] = v.y; c[2] = v.z; count = 3; break; }
        case FlagData::VEC4: { vec4 v = static_cast<Vec4Flag&>(flag).value; c[0] = v.x; c[1] = v.y; c[2] = v.z; c[3] = v.w; break; }
        default: { quat q = static_cast<QuatFlag&>(flag).value; c[0] = q.w; c[1] = q.x; c[2] = q.y; c[3] = q.z; break; }
    }
    std::string text = formatVector(c, count);
    std::string out;
    for (char ch : text)
        if (ch != '(' && ch != ')' && ch != ',')
            out += ch;
    return out;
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

                    s = "template \"" + pair.first + "\" \"" + static_cast<StrTemplateFlag*>(pair.second.flag.get())->value.get() + "\"";
                }
                else if (pair.second->isLogicBlock)
                {
                    s = pair.second->typeToString() + " \"" + pair.first + "\" \"$(" + static_cast<LogicFlag*>(pair.second.flag.get())->getLogicBlock() + ")\"";
                }
                else if (pair.second->type == FlagData::ENTITY) {
                    if (data.writeAsSaveFileMode)
                        continue;
                    s = "entity \"" + pair.first + "\" \"null\"";
                }
                else if (FlagData::isVectorType(pair.second->type)) {
                    s = pair.second->typeToString() + " \"" + pair.first + "\" \"" + vectorFileText(*pair.second) + "\"";
                }
                else if (pair.second->type == FlagData::FLOAT) {
                    s = pair.second->typeToString() + " \"" + pair.first + "\" \"" + floatToSaveString(pair.second->raw_float()) + "\"";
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

namespace {

bool fileSymbolAt(std::string_view s, size_t i)
{
    return s[i] == '/' && i + 2 < s.size() && s[i + 1] == '/' && (std::isalpha((unsigned char)s[i + 2]) || s[i + 2] == '_')
        && (i == 0 || s[i - 1] != '/');
}

void expandFileSymbolIn(std::string_view s, const std::string& prefix, std::string& out)
{
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"' || c == '\'') {
            size_t j = i + 1;
            while (j < s.size() && s[j] != c)
                j += s[j] == '\\' ? 2 : 1;
            j = std::min(j, s.size() - 1);
            out.append(s.substr(i, j + 1 - i));
            i = j;
        } else if (fileSymbolAt(s, i)) {
            out += prefix;
            i++;
        } else
            out += c;
    }
}

}

std::string expandFileSymbol(std::string_view expression, const std::string& stem)
{
    if (stem.empty() || expression.find("//") == std::string_view::npos)
        return std::string(expression);
    std::string out;
    expandFileSymbolIn(expression, stem + "--", out);
    return out;
}

std::string expandFileSymbolInName(std::string_view name, const std::string& stem)
{
    if (stem.empty() || name.size() < 3 || !fileSymbolAt(name, 0))
        return std::string(name);
    return stem + "--" + std::string(name.substr(2));
}

std::string expandFileSymbolInTemplate(std::string_view text, const std::string& stem)
{
    if (stem.empty() || text.find("//") == std::string_view::npos)
        return std::string(text);
    std::string prefix = stem + "--";
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        size_t open = i + (i + 1 < text.size() && text[i + 1] == '!' ? 2 : 1);
        if (text[i] != '$' || open >= text.size() || (text[open] != '(' && text[open] != '{')) {
            out += text[i];
            continue;
        }
        char closing = text[open] == '(' ? ')' : '}';
        size_t j = open + 1;
        int depth = 1;
        for (; j < text.size(); j++) {
            char c = text[j];
            if (closing == ')' && (c == '"' || c == '\'')) {
                for (j++; j < text.size() && text[j] != c; j += text[j] == '\\' ? 2 : 1) {}
                continue;
            }
            if (c == text[open])
                depth++;
            else if (c == closing && --depth == 0)
                break;
        }
        out.append(text.substr(i, open + 1 - i));
        expandFileSymbolIn(text.substr(open + 1, std::min(j, text.size()) - open - 1), prefix, out);
        i = std::min(j, text.size()) - 1;
    }
    return out;
}

template <>
Flags DataLoader<Flags>::read(VulpineTextBuffRef buff)
{
    Flags data;

    data.filewatcher = Filewatcher(buff->getSource());

    const std::string source = buff->getSource();
    const std::string stem = std::filesystem::path(source).stem().string();
    size_t scanned = 0;
    int line = 1;
    auto originOf = [&](const char* token) -> LogicOriginPtr {
        if (!buff->data || token < buff->data || token > buff->data + buff->getSize())
            return nullptr;
        size_t offset = size_t(token - buff->data);
        for (; scanned < offset; scanned++)
            if (buff->originalData[scanned] == '\n')
                line++;
        return std::make_shared<LogicOrigin>(LogicOrigin { source, line });
    };

    // buff->read();

    const char* name = buff->read();
    if (strcmp(name, "Flags") != 0) {
        ERROR_MESSAGE("Expected 'Flags', got '" + std::string(name) + "'");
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
                    std::string templateName = expandFileSymbolInName(buff->read(), stem);
                    const char* templateText = buff->read();
                    LogicOriginScope origin(originOf(templateText));
                    data.setTemplateFlag(templateName, expandFileSymbolInTemplate(templateText, stem));
                    continue;
                }

                FlagData::Type type = FlagData::NONE;
                MAP_SAFE_READ(FlagData::TypeMap, buff, type, typeStr);
                if (type == FlagData::NONE) {
                    WARNING_MESSAGE("Unknown flag type: " + std::string(typeStr));
                    continue;
                }
                // buff->read();
                const std::string nameText = expandFileSymbolInName(buff->read(), stem);
                const char* name = nameText.c_str();
                const char* valueStr = buff->peek();
                bool missing = valueStr[0] == ':' || valueStr[0] == ';';
                if (missing)
                    valueStr = "";
                else
                    buff->read();
                bool isLogicBlock = false;
                std::string logicBlockStr;
                LogicOriginScope origin(nullptr);
                if (valueStr[0] == '$' && valueStr[1] == '(')
                {
                    loadingOrigin() = originOf(valueStr);
                    isLogicBlock = true;
                    logicBlockStr = std::string(valueStr);

                    // remove $() from logicBlockStr
                    logicBlockStr = expandFileSymbol(std::string_view(logicBlockStr).substr(2, logicBlockStr.length() - 3), stem);
                }

                switch (type) {
                    case FlagData::INT:
                    {
                        if (isLogicBlock)
                        {
                            data.setFlagFromLogicBlock<int>(name, logicBlockStr);
                            break;
                        }

                        int intValue = 0;
                        if (!missing && !isInteger(std::string(valueStr), intValue))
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

                        float floatValue = 0.0f;
                        if (!missing && !isFloat(std::string(valueStr), floatValue))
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
                    case FlagData::VEC2:
                    case FlagData::VEC3:
                    case FlagData::VEC4:
                    case FlagData::QUAT:
                    {
                        if (isLogicBlock)
                        {
                            data.setFlag(name, FlagData::MakeLogicFlag(type, logicBlockStr));
                            break;
                        }
                        float c[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
                        int count = type == FlagData::VEC2 ? 2 : type == FlagData::VEC3 ? 3 : 4;
                        if (type == FlagData::QUAT)
                            c[0] = 1.0f;
                        if (!missing && !parseVector(valueStr, c, count))
                        {
                            WARNING_MESSAGE("Invalid " + std::string(FlagData::TypeReverseMap[type]) + " value for flag '" + std::string(name) + "': " + std::string(valueStr));
                            c[0] = c[1] = c[2] = c[3] = 0.0f;
                            if (type == FlagData::QUAT)
                                c[0] = 1.0f;
                        }
                        switch (type) {
                            case FlagData::VEC2: data.setFlag(name, FlagData::MakeFlag(vec2(c[0], c[1]))); break;
                            case FlagData::VEC3: data.setFlag(name, FlagData::MakeFlag(vec3(c[0], c[1], c[2]))); break;
                            case FlagData::VEC4: data.setFlag(name, FlagData::MakeFlag(vec4(c[0], c[1], c[2], c[3]))); break;
                            default: data.setFlag(name, FlagData::MakeFlag(quat(c[0], c[1], c[2], c[3]))); break;
                        }
                        break;
                    }
                    case FlagData::ENTITY:
                        if (isLogicBlock)
                        {
                            data.setFlag(name, FlagData::MakeLogicFlag(type, logicBlockStr));
                            break;
                        }
                        if (valueStr[0] != '\0' && strcmp(valueStr, "null") != 0)
                            WARNING_MESSAGE("Entity flag '" + std::string(name) + "' can't have a value");
                        data.setFlag(name, FlagData::MakeFlag(EntityRef()));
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
                    WARNING_MESSAGE("Unknown hook entry '" + kind + "'");
                    continue;
                }
                std::string hookName = buff->read();
                std::string target = expandFileSymbolInName(buff->read(), stem);
                const char* expressionToken = buff->read();
                std::string expression = expressionToken;
                int priority = HookPriority::Default;
                if (!(expression.size() >= 2 && expression[0] == '$' && expression[1] == '(')) {
                    if (!HookPriority::parse(expression, priority))
                        WARNING_MESSAGE("Invalid priority '" + expression + "' in hook '" + hookName + "'");
                    expressionToken = buff->read();
                    expression = expressionToken;
                }
                LogicOriginScope origin(originOf(expressionToken));
                if (expression.size() >= 3 && expression[0] == '$' && expression[1] == '(' && expression.back() == ')')
                    expression = expandFileSymbol(std::string_view(expression).substr(2, expression.size() - 3), stem);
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
                const std::string nameText = expandFileSymbolInName(buff->read(), stem);
                const char* name = nameText.c_str();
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
                    case FlagData::VEC2:
                        data.setFlagFromScript<vec2>(name, std::string(scriptName));
                        break;
                    case FlagData::VEC3:
                        data.setFlagFromScript<vec3>(name, std::string(scriptName));
                        break;
                    case FlagData::VEC4:
                        data.setFlagFromScript<vec4>(name, std::string(scriptName));
                        break;
                    case FlagData::QUAT:
                        data.setFlagFromScript<quat>(name, std::string(scriptName));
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
            WARNING_MESSAGE("Unsupported types for '=='");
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
            WARNING_MESSAGE("Unsupported types for '<'");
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
            WARNING_MESSAGE("Unsupported types for '>'");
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

    WARNING_MESSAGE("Unsupported types for '+'");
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

    WARNING_MESSAGE("Unsupported types for '-'");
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

    WARNING_MESSAGE("Unsupported types for '*'");
    return FlagData::MakeFlag(0);
}

FlagDataPtr FlagData::divide(const FlagDataPtr a, const FlagDataPtr b)
{
    if (isNumericType(a->type) && isNumericType(b->type))
    {
        if (useFloat(a, b)) {
            if (b->as_float() == 0.0f) {
                WARNING_MESSAGE("Division by zero");
                return FlagData::MakeFlag(0.0f);
            }
            return FlagData::MakeFlag(a->as_float() / b->as_float());
        }
        if (b->as_int() == 0) {
            WARNING_MESSAGE("Division by zero");
            return FlagData::MakeFlag(0);
        }
        return FlagData::MakeFlag(a->as_int() / b->as_int());
    }

    WARNING_MESSAGE("Unsupported types for '/'");
    return FlagData::MakeFlag(0);
}

Flag& Flag::operator=(const Flag& other)
{
    if (this != &other)
        setData(other.flag ? other.flag->clone() : nullptr);
    return *this;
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
            case VEC2:
                return FlagData::MakeFlagFromScript<vec2>(((ScriptFlagBase*)this)->luaScriptName);
            case VEC3:
                return FlagData::MakeFlagFromScript<vec3>(((ScriptFlagBase*)this)->luaScriptName);
            case VEC4:
                return FlagData::MakeFlagFromScript<vec4>(((ScriptFlagBase*)this)->luaScriptName);
            case QUAT:
                return FlagData::MakeFlagFromScript<quat>(((ScriptFlagBase*)this)->luaScriptName);
            default:
                WARNING_MESSAGE("Unsupported flag type for cloning");
                return nullptr;
        }
    }
    else if (isLogicBlock)
    {
        LogicOriginScope scope(static_cast<LogicFlag*>(this)->origin);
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
                return FlagData::MakeLogicFlag(type, static_cast<LogicFlag*>(this)->getLogicBlock());
        }
    }
    else if (isTemplate)
    {
        LogicOriginScope scope(static_cast<StrTemplateFlag*>(this)->origin);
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
            case VEC2:
                return FlagData::MakeFlag(static_cast<Vec2Flag*>(this)->value);
            case VEC3:
                return FlagData::MakeFlag(static_cast<Vec3Flag*>(this)->value);
            case VEC4:
                return FlagData::MakeFlag(static_cast<Vec4Flag*>(this)->value);
            case QUAT:
                return FlagData::MakeFlag(static_cast<QuatFlag*>(this)->value);
            case ENTITY:
                return FlagData::MakeFlag(static_cast<EntityFlag*>(this)->get());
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

namespace {

struct LazyErrorScope {
    const char* content;
    std::string* file;
    LazyErrorScope* previous;
    size_t columnStart;
    size_t columnEnd;
    bool success;
    bool prepared = false;
    ErrorInfos::ErrorType errorType;
    std::string* fileName;
    const LogicOrigin* origin;
    const char* lineContent;
    int lineNumber;
    std::string* messageExtra;
    const LogicOrigin* contentOrigin;

    LazyErrorScope(const char* text, std::string* fileName, const LogicOrigin* contentOrigin);
    ~LazyErrorScope();
    LazyErrorScope(const LazyErrorScope&) = delete;
    LazyErrorScope& operator=(const LazyErrorScope&) = delete;
};

thread_local LazyErrorScope* lazyErrorScope = nullptr;

[[gnu::always_inline]] inline LazyErrorScope::LazyErrorScope(const char* text, std::string* name, const LogicOrigin* textOrigin)
    : content(text)
    , file(name)
    , previous(lazyErrorScope)
    , columnStart(vError.column_start)
    , columnEnd(vError.column_end)
    , success(vError.success)
    , contentOrigin(textOrigin)
{
    vError.success = true;
    vError.column_start = 1;
    vError.column_end = 1;
    lazyErrorScope = this;
}

[[gnu::always_inline]] inline LazyErrorScope::~LazyErrorScope()
{
    if (prepared) [[unlikely]] {
        vError.errorType = errorType;
        vError.fileName = fileName;
        vError.origin = origin;
        vError.LineContent = lineContent;
        vError.lineNumber = lineNumber;
        vError.messageExtra = messageExtra;
    }
    vError.success = success;
    vError.column_start = columnStart;
    vError.column_end = columnEnd;
    lazyErrorScope = previous;
}

}

void prepareErrorContext()
{
    LazyErrorScope* scope = lazyErrorScope;
    if (!scope || scope->prepared)
        return;
    scope->prepared = true;
    scope->errorType = vError.errorType;
    scope->fileName = vError.fileName;
    scope->origin = vError.origin;
    scope->lineContent = vError.LineContent;
    scope->lineNumber = vError.lineNumber;
    scope->messageExtra = vError.messageExtra;
    vError.errorType = ErrorInfos::ErrorType::NONE;
    vError.fileName = scope->file;
    vError.origin = scope->contentOrigin;
    vError.LineContent = scope->content;
    vError.lineNumber = 0;
    vError.messageExtra = nullptr;
}

ErrorContextScope::ErrorContextScope(const char* content, std::string* file, const LogicOrigin* contentOrigin)
    : success(vError.success)
    , errorType(vError.errorType)
    , fileName(vError.fileName)
    , origin(vError.origin)
    , lineContent(vError.LineContent)
    , lineNumber(vError.lineNumber)
    , columnStart(vError.column_start)
    , columnEnd(vError.column_end)
    , messageExtra(vError.messageExtra)
    , lazyScope(lazyErrorScope)
{
    lazyErrorScope = nullptr;
    vError.success = true;
    vError.errorType = ErrorInfos::ErrorType::NONE;
    vError.fileName = file;
    vError.origin = contentOrigin;
    vError.lineNumber = 0;
    vError.LineContent = content;
    vError.column_start = 1;
    vError.column_end = 1;
    vError.messageExtra = nullptr;
}

ErrorContextScope::~ErrorContextScope()
{
    lazyErrorScope = static_cast<LazyErrorScope*>(lazyScope);
    vError.success = success;
    vError.errorType = errorType;
    vError.fileName = fileName;
    vError.origin = origin;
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

size_t skipComment(std::string_view s, size_t i)
{
    if (s[i] == '#') {
        size_t end = s.find('\n', i);
        return end == npos ? s.size() : end;
    }
    if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '*') {
        size_t end = s.find("*/", i + 2);
        return end == npos ? npos : end + 2;
    }
    return i;
}

size_t skipOpaque(std::string_view s, size_t i)
{
    if (s[i] == '#' || s[i] == '/')
        return skipComment(s, i);
    if (s[i] == '"' || s[i] == '\'')
        return skipStringLiteral(s, i);
    if (s[i] == '$' && i + 1 < s.size() && s[i + 1] == '{') {
        size_t close = s.find('}', i + 2);
        return close == npos ? npos : close + 1;
    }
    return i;
}

size_t findClosingBracket(std::string_view s, size_t openIdx)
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
        if (s[i] == '[')
            depth++;
        else if (s[i] == ']' && --depth == 0)
            return i;
        i++;
    }
    return npos;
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

bool failSilenced(ErrorInfos::ErrorType type)
{
    if (ErrorInfos::silenced == 0) [[likely]]
        return false;
    vError.success = false;
    vError.errorType = type;
    return true;
}

void reportError(ErrorInfos::ErrorType type, size_t columnStart, size_t columnEnd, std::string message)
{
    if (failSilenced(type))
        return;
    prepareErrorContext();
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
[[gnu::always_inline]] inline bool runInLazyContext(const char* text, std::string* fileName, const LogicOrigin* origin, F&& f)
{
    bool ok;
    {
        LazyErrorScope scope(text, fileName, origin);
        f();
        ok = vError.success;
    }
    if (!ok)
        vError.success = false;
    return ok;
}

template <typename F>
bool runInContext(const char* text, std::string* fileName, F&& f, const LogicOrigin* origin = nullptr)
{
    bool ok;
    {
        ErrorContextScope scope(text, fileName, origin);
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
        prepareErrorContext();
        vError.success = false;
        vError.errorType = ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT;
        vError.setMessage(name + " expects " +
            std::to_string(expectedArgTypes.size()) + ", got " + std::to_string(args.size()));
        vError.printError();
        return std::nullopt;
    }

    for (size_t i = 0; i < expectedArgTypes.size(); i++) {
        if (expectedArgTypes[i] != args[i].type) {

            if ((expectedArgTypes[i] == FlagData::INT && args[i].type == FlagData::FLOAT) ||
                (expectedArgTypes[i] == FlagData::FLOAT && args[i].type == FlagData::INT) ||
                expectedArgTypes[i] == FlagData::NONE) {
                continue;
            }

            prepareErrorContext();
            vError.success = false;
            vError.errorType = ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_TYPE;
            vError.setMessage(name + " argument " +
                std::to_string(i) + ": expected " +
                FlagData::TypeReverseMap[expectedArgTypes[i]] + ", got " +
                FlagData::TypeReverseMap[args[i].type]);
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
    bool replaced = false;
    for (Function& existing : overloads) {
        bool sameSignature = existing.isTypeChecked() == function.isTypeChecked() &&
            (!function.isTypeChecked() || existing.expectedArgTypes == function.expectedArgTypes);
        if (sameSignature) {
            existing = function;
            replaced = true;
            break;
        }
    }
    if (!replaced)
        overloads.push_back(function);
    for (Function& f : overloads) {
        f.overloaded = false;
        if (f.isTypeChecked())
            for (const Function& other : overloads)
                if (&other != &f && other.isTypeChecked() && other.getArgCount() == f.getArgCount())
                    f.overloaded = true;
    }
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
using OwnedValue = LogicBlock::OwnedValue;

namespace {

constexpr size_t ARENA_INLINE = 16;
constexpr size_t ARENA_CHUNK = 32;

struct alignas(16) VecSlot { unsigned char bytes[16]; };
struct alignas(EntityRef) EntitySlot { unsigned char bytes[sizeof(EntityRef)]; };
struct VecChunk { VecSlot slots[ARENA_CHUNK]; VecChunk* next = nullptr; };
struct EntityChunk { EntitySlot slots[ARENA_CHUNK]; EntityChunk* next = nullptr; };

thread_local int evalDepth = 0;
thread_local bool evalDirty = false;
thread_local size_t arenaVecCount = 0;
thread_local size_t arenaEntityCount = 0;
thread_local VecSlot arenaVecs[ARENA_INLINE];
thread_local EntitySlot arenaEntities[ARENA_INLINE];
thread_local VecChunk* vecChunks = nullptr;
thread_local VecChunk* vecCurrent = nullptr;
thread_local EntityChunk* entityChunks = nullptr;
thread_local EntityChunk* entityCurrent = nullptr;

thread_local VecSlot resultVec;
thread_local bool resultEntityHeld = false;

EntityRef& resultEntity()
{
    thread_local EntityRef ref;
    return ref;
}

struct ChunkReaper {
    ~ChunkReaper()
    {
        while (vecChunks) {
            VecChunk* next = vecChunks->next;
            delete vecChunks;
            vecChunks = next;
        }
        while (entityChunks) {
            EntityChunk* next = entityChunks->next;
            delete entityChunks;
            entityChunks = next;
        }
    }
};

thread_local ChunkReaper chunkReaper;

template <typename Chunk>
Chunk* nextChunk(Chunk*& head, Chunk*& current)
{
    Chunk* next = current ? current->next : head;
    if (!next) {
        (void)&chunkReaper;
        next = new Chunk;
        if (current)
            current->next = next;
        else
            head = next;
    }
    current = next;
    return next;
}

void* arenaVecSlot()
{
    evalDirty = true;
    size_t n = arenaVecCount++;
    if (n < ARENA_INLINE) [[likely]]
        return arenaVecs[n].bytes;
    size_t i = (n - ARENA_INLINE) % ARENA_CHUNK;
    if (i == 0)
        nextChunk(vecChunks, vecCurrent);
    return vecCurrent->slots[i].bytes;
}

void* arenaEntitySlot()
{
    evalDirty = true;
    size_t n = arenaEntityCount++;
    if (n < ARENA_INLINE) [[likely]]
        return arenaEntities[n].bytes;
    size_t i = (n - ARENA_INLINE) % ARENA_CHUNK;
    if (i == 0)
        nextChunk(entityChunks, entityCurrent);
    return entityCurrent->slots[i].bytes;
}

struct alignas(64) EpochSlot {
    std::atomic<uint64_t> epoch { 0 };
    std::atomic<bool> used { true };
};

struct EpochState {
    std::mutex mutex;
    std::vector<EpochSlot*> slots;
    std::vector<std::pair<uint64_t, EntityRef*>> retired;
    std::atomic<size_t> retiredCount { 0 };
};

EpochState& epochState()
{
    static EpochState* state = new EpochState();
    return *state;
}

std::atomic<uint64_t> globalEpoch { 1 };
thread_local EpochSlot* epochSlot = nullptr;
thread_local bool epochPinned = false;

struct EpochSlotOwner {
    ~EpochSlotOwner()
    {
        if (epochSlot) {
            epochSlot->epoch.store(0, std::memory_order_release);
            epochSlot->used.store(false, std::memory_order_release);
        }
    }
};

thread_local EpochSlotOwner epochSlotOwner;

[[gnu::noinline]] void registerEpochSlot()
{
    (void)&epochSlotOwner;
    EpochState& state = epochState();
    std::lock_guard<std::mutex> lock(state.mutex);
    for (EpochSlot* slot : state.slots) {
        bool free = false;
        if (slot->used.compare_exchange_strong(free, true)) {
            epochSlot = slot;
            return;
        }
    }
    epochSlot = new EpochSlot();
    state.slots.push_back(epochSlot);
}

void reclaimEntities()
{
    EpochState& state = epochState();
    std::vector<EntityRef*> dead;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        uint64_t oldest = UINT64_MAX;
        for (EpochSlot* slot : state.slots) {
            uint64_t e = slot->epoch.load(std::memory_order_seq_cst);
            if (e)
                oldest = std::min(oldest, e);
        }
        auto keep = std::partition(state.retired.begin(), state.retired.end(),
            [&](const std::pair<uint64_t, EntityRef*>& r) { return r.first >= oldest; });
        for (auto it = keep; it != state.retired.end(); ++it)
            dead.push_back(it->second);
        state.retired.erase(keep, state.retired.end());
        state.retiredCount.store(state.retired.size(), std::memory_order_relaxed);
    }
    for (EntityRef* node : dead)
        delete node;
}

void retireEntity(EntityRef* node)
{
    if (!node)
        return;
    EpochState& state = epochState();
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        uint64_t epoch = globalEpoch.fetch_add(1, std::memory_order_seq_cst);
        state.retired.emplace_back(epoch, node);
        state.retiredCount.store(state.retired.size(), std::memory_order_relaxed);
    }
    reclaimEntities();
}

[[gnu::noinline]] void pinEpoch()
{
    if (!epochSlot)
        registerEpochSlot();
    epochSlot->epoch.exchange(globalEpoch.load(std::memory_order_acquire), std::memory_order_seq_cst);
    epochPinned = true;
    evalDirty = true;
}

void unpinEpoch()
{
    epochSlot->epoch.store(0, std::memory_order_release);
    epochPinned = false;
    if (epochState().retiredCount.load(std::memory_order_relaxed))
        reclaimEntities();
}

[[gnu::noinline]] void clearArena()
{
    size_t count = arenaEntityCount;
    arenaEntityCount = 0;
    for (size_t n = 0; n < count && n < ARENA_INLINE; n++)
        reinterpret_cast<EntityRef*>(arenaEntities[n].bytes)->~EntityRef();
    EntityChunk* chunk = entityChunks;
    for (size_t n = ARENA_INLINE; n < count; n += ARENA_CHUNK, chunk = chunk->next)
        for (size_t i = 0; i < ARENA_CHUNK && n + i < count; i++)
            reinterpret_cast<EntityRef*>(chunk->slots[i].bytes)->~EntityRef();
    entityCurrent = nullptr;
    arenaVecCount = 0;
    vecCurrent = nullptr;
}

[[gnu::noinline]] void releaseResultEntity()
{
    resultEntityHeld = false;
    resultEntity().reset();
}

[[gnu::noinline]] Value escapeResult(const Value& v)
{
    switch (v.type) {
        case FlagData::VEC3: { vec3 c = *v.v3; return Value::borrow(new (resultVec.bytes) vec3(c)); }
        case FlagData::VEC4: { vec4 c = *v.v4; return Value::borrow(new (resultVec.bytes) vec4(c)); }
        case FlagData::QUAT: { quat c = *v.q; return Value::borrow(new (resultVec.bytes) quat(c)); }
        case FlagData::ENTITY:
            if (!v.e)
                return v;
            if (v.e != &resultEntity())
                resultEntity() = *v.e;
            resultEntityHeld = true;
            return Value::borrow(&resultEntity());
        default: return v;
    }
}

inline Value leaveScope(Value v)
{
    if (FlagData::isArenaType(v.type) && evalDepth == 1) [[unlikely]]
        return escapeResult(v);
    return v;
}

const vec3 zeroVec3(0.0f);
const vec4 zeroVec4(0.0f);
const quat identityQuat(1.0f, 0.0f, 0.0f, 0.0f);

void typeError(const std::string& message)
{
    prepareErrorContext();
    vError.success = false;
    vError.errorType = ErrorInfos::ErrorType::UNSUPPORTED_OPERATION;
    vError.column_start = 0;
    vError.column_end = 0;
    vError.setMessage(message);
    vError.printError();
}

const char* typeName(FlagData::Type type)
{
    switch (type) {
        case FlagData::INT: return "int";
        case FlagData::FLOAT: return "float";
        case FlagData::STRING: return "string";
        case FlagData::BOOL: return "bool";
        case FlagData::VEC2: return "vec2";
        case FlagData::VEC3: return "vec3";
        case FlagData::VEC4: return "vec4";
        case FlagData::QUAT: return "quat";
        case FlagData::ENTITY: return "entity";
        default: return "none";
    }
}

int vectorLength(FlagData::Type type)
{
    return type == FlagData::VEC2 ? 2 : type == FlagData::VEC3 ? 3 : 4;
}

}

namespace {

struct ContextEntry {
    const std::string* key;
    const EntityRef* entity;
    uint64_t hash;
};

constexpr size_t MAX_CONTEXT_ENTRIES = 256;
thread_local ContextEntry contextEntries[MAX_CONTEXT_ENTRIES];
thread_local size_t contextCount = 0;

[[gnu::always_inline]] inline uint64_t contextHash()
{
    size_t n = contextCount;
    return n ? contextEntries[std::min(n, MAX_CONTEXT_ENTRIES) - 1].hash : 0;
}

inline const ContextEntry* findContext(const std::string* key)
{
    for (size_t i = std::min(contextCount, MAX_CONTEXT_ENTRIES); i-- > 0;)
        if (contextEntries[i].key == key)
            return &contextEntries[i];
    return nullptr;
}

uint64_t mixContext(uint64_t h, const void* key, const void* entity)
{
    h = (h ^ reinterpret_cast<uintptr_t>(key)) * 0x9E3779B97F4A7C15ull;
    h ^= h >> 31;
    h = (h ^ reinterpret_cast<uintptr_t>(entity)) * 0xBF58476D1CE4E5B9ull;
    h ^= h >> 29;
    return h | 1;
}

void pushContext(const std::string* key, const EntityRef* entity)
{
    size_t n = contextCount++;
    if (n >= MAX_CONTEXT_ENTRIES) [[unlikely]] {
        if (n == MAX_CONTEXT_ENTRIES)
            reportError(ErrorInfos::ErrorType::RECURSION_LIMIT, 0, 0, "contexts nested more than " + std::to_string(MAX_CONTEXT_ENTRIES) + " deep");
        return;
    }
    if (entity && !*entity)
        entity = nullptr;
    uint64_t parent = n ? contextEntries[n - 1].hash : 0;
    contextEntries[n] = { key, entity, mixContext(parent, key, entity ? entity->get() : nullptr) };
}

void pushContextValues(const std::string* const* keys, const std::pair<uint32_t, uint32_t>* columns, const Value* values, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        const Value& value = values[i];
        if (value.type != FlagData::ENTITY) [[unlikely]] {
            reportError(ErrorInfos::ErrorType::UNSUPPORTED_OPERATION, columns[i].first, columns[i].second,
                std::string("expected entity, got ") + typeName(value.type));
            pushContext(keys[i], nullptr);
            continue;
        }
        pushContext(keys[i], value.e);
    }
}

struct ContextNames {
    std::mutex mutex;
    std::unordered_set<std::string> names;
};

ContextNames& contextNames()
{
    static ContextNames names;
    return names;
}

}

LogicBlock::ContextKey LogicBlock::contextKey(std::string_view name)
{
    ContextNames& names = contextNames();
    std::lock_guard<std::mutex> lock(names.mutex);
    return { &*names.names.emplace(name).first };
}

LogicBlock::ContextKey LogicBlock::ectxKey()
{
    static const ContextKey key = contextKey("ectx");
    return key;
}

EntityRef* LogicBlock::ContextScope::reserve(size_t n)
{
    if (n <= INLINE_REFS)
        return inlineRefs;
    heapRefs = std::make_unique<EntityRef[]>(n);
    return heapRefs.get();
}

void LogicBlock::ContextScope::push(ContextKey key, EntityRef* ref)
{
    pushContext(key.name, ref);
    count++;
}

LogicBlock::ContextScope::ContextScope(EntityRef ectx)
{
    inlineRefs[0] = std::move(ectx);
    push(ectxKey(), inlineRefs);
}

LogicBlock::ContextScope::ContextScope(std::initializer_list<std::pair<ContextKey, Entry>> entries)
{
    EntityRef* refs = reserve(entries.size());
    for (const auto& [key, entry] : entries) {
        refs[count] = entry.ref;
        push(key, refs + count);
    }
}

LogicBlock::ContextScope::ContextScope(std::initializer_list<std::pair<std::string_view, Entry>> entries)
{
    EntityRef* refs = reserve(entries.size());
    for (const auto& [name, entry] : entries) {
        refs[count] = entry.ref;
        push(contextKey(name), refs + count);
    }
}

LogicBlock::ContextScope::ContextScope(const std::unordered_map<std::string, EntityRef>& entries)
{
    EntityRef* refs = reserve(entries.size());
    for (const auto& [name, ref] : entries) {
        refs[count] = ref;
        push(contextKey(name), refs + count);
    }
}

LogicBlock::ContextScope::~ContextScope()
{
    contextCount -= count;
}

namespace {

[[gnu::cold, gnu::noinline]] void conditionError(FlagData::Type type)
{
    typeError(std::string("can't use a ") + typeName(type) + " as a condition");
}

[[gnu::always_inline]] inline bool truth(const Value& v)
{
    bool result = v.asBool();
    if (!result && FlagData::isVectorType(v.type)) [[unlikely]]
        conditionError(v.type);
    return result;
}

}

std::string floatToString(float f)
{
    char buffer[32];
    auto result = std::to_chars(buffer, buffer + sizeof(buffer), f, std::chars_format::general, 6);
    return std::string(buffer, result.ptr);
}

std::string floatToSaveString(float f)
{
    char buffer[32];
    auto result = std::to_chars(buffer, buffer + sizeof(buffer), f);
    return std::string(buffer, result.ptr);
}

std::string formatVector(const float* components, int count)
{
    std::string out = "(";
    char buffer[32];
    for (int i = 0; i < count; i++) {
        if (i)
            out += ", ";
        snprintf(buffer, sizeof(buffer), "%.6g", components[i]);
        if (std::strtof(buffer, nullptr) != components[i])
            snprintf(buffer, sizeof(buffer), "%.9g", components[i]);
        out += buffer;
    }
    out += ")";
    return out;
}

bool parseVector(std::string_view text, float* components, int count)
{
    size_t i = 0;
    while (i < text.size() && (std::isalpha((unsigned char)text[i]) || (i > 0 && std::isdigit((unsigned char)text[i]))))
        i++;
    if (i > 0 && text.substr(0, i) != "vec2" && text.substr(0, i) != "vec3" && text.substr(0, i) != "vec4" && text.substr(0, i) != "quat")
        return false;
    std::string buffer(text.substr(i));
    for (char& c : buffer)
        if (c == '(' || c == ')' || c == ',')
            c = ' ';
    const char* p = buffer.c_str();
    float values[4];
    int found = 0;
    while (true) {
        while (std::isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;
        if (found == 4)
            return false;
        char* end;
        values[found] = std::strtof(p, &end);
        if (end == p)
            return false;
        found++;
        p = end;
    }
    if (found == count) {
        std::copy(values, values + count, components);
        return true;
    }
    if (found == 1 && count > 1) {
        std::fill(components, components + count, values[0]);
        return true;
    }
    return false;
}

Value::Value(const vec3& v) : type(FlagData::VEC3), raw(0) { v3 = new (arenaVecSlot()) vec3(v); }
Value::Value(const vec4& v) : type(FlagData::VEC4), raw(0) { v4 = new (arenaVecSlot()) vec4(v); }
Value::Value(const quat& v) : type(FlagData::QUAT), raw(0) { q = new (arenaVecSlot()) quat(v); }
Value::Value(EntityRef v) : type(FlagData::ENTITY), raw(0)
{
    if (v)
        e = new (arenaEntitySlot()) EntityRef(std::move(v));
}

vec4 LogicBlock::Value::toVector(FlagData::Type target) const
{
    switch (type) {
        case FlagData::INT:
        case FlagData::FLOAT:
            return vec4(asFloat());
        case FlagData::STRING: {
            float c[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            if (parseVector(text(), c, vectorLength(target)))
                return vec4(c[0], c[1], c[2], c[3]);
            break;
        }
        case FlagData::VEC2:
            if (target == FlagData::VEC2)
                return vec4(v2, 0.0f, 0.0f);
            break;
        case FlagData::VEC3:
            if (target == FlagData::VEC3)
                return vec4(*v3, 0.0f);
            break;
        case FlagData::VEC4:
            if (target == FlagData::VEC4)
                return *v4;
            break;
        default:
            break;
    }
    typeError(std::string("can't convert ") + typeName(type) + " to " + typeName(target));
    return vec4(0.0f);
}

quat LogicBlock::Value::asQuat() const
{
    if (type == FlagData::QUAT)
        return *q;
    if (type == FlagData::STRING) {
        float c[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
        if (parseVector(text(), c, 4))
            return quat(c[0], c[1], c[2], c[3]);
    }
    typeError(std::string("can't convert ") + typeName(type) + " to quat");
    return identityQuat;
}

EntityRef LogicBlock::Value::asEntity() const
{
    if (type == FlagData::ENTITY)
        return e ? *e : EntityRef();
    typeError(std::string("can't convert ") + typeName(type) + " to entity");
    return EntityRef();
}

void LogicBlock::Value::releaseString()
{
    if (str->refs.fetch_sub(1, std::memory_order_acq_rel) == 1)
        delete str;
}

int LogicBlock::Value::stringToInt() const
{
    if (type != FlagData::STRING) {
        if (type != FlagData::NONE)
            typeError(std::string("can't convert ") + typeName(type) + " to a number");
        return 0;
    }
    try {
        return std::stoi(text());
    } catch (...) {
        WARNING_MESSAGE("Failed to convert string to int: " + text());
        return 0;
    }
}

float LogicBlock::Value::stringToFloat() const
{
    if (type != FlagData::STRING) {
        if (type != FlagData::NONE)
            typeError(std::string("can't convert ") + typeName(type) + " to a number");
        return 0.0f;
    }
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
        case FlagData::FLOAT: return floatToString(f);
        case FlagData::BOOL: return b ? "true" : "false";
        case FlagData::STRING: return text();
        case FlagData::VEC2: return formatVector(&v2[0], 2);
        case FlagData::VEC3: return formatVector(&(*v3)[0], 3);
        case FlagData::VEC4: return formatVector(&(*v4)[0], 4);
        case FlagData::QUAT: {
            float c[4] = { q->w, q->x, q->y, q->z };
            return formatVector(c, 4);
        }
        case FlagData::ENTITY: return e ? getEntityName(*e) : "null";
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
        case FlagData::BOOL: return Value(truth(*this));
        case FlagData::STRING: return Value(asString());
        case FlagData::VEC2: return Value(asVec2());
        case FlagData::VEC3: return Value(asVec3());
        case FlagData::VEC4: return Value(asVec4());
        case FlagData::QUAT: return Value(asQuat());
        case FlagData::ENTITY: return Value(asEntity());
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
        case FlagData::VEC2: return FlagData::MakeFlag(v2);
        case FlagData::VEC3: return FlagData::MakeFlag(*v3);
        case FlagData::VEC4: return FlagData::MakeFlag(*v4);
        case FlagData::QUAT: return FlagData::MakeFlag(*q);
        case FlagData::ENTITY: return FlagData::MakeFlag(e ? *e : EntityRef());
        default: return FlagData::MakeFlag("");
    }
}

OwnedValue::OwnedValue(const Value& value) : type(value.type), v4(0.0f)
{
    switch (type) {
        case FlagData::INT: i = value.i; break;
        case FlagData::FLOAT: f = value.f; break;
        case FlagData::BOOL: b = value.b; break;
        case FlagData::STRING: text = value.text(); break;
        case FlagData::VEC2: v2 = value.v2; break;
        case FlagData::VEC3: v3 = *value.v3; break;
        case FlagData::VEC4: v4 = *value.v4; break;
        case FlagData::QUAT: q = *value.q; break;
        case FlagData::ENTITY: if (value.e) entity = *value.e; break;
        default: break;
    }
}

Value OwnedValue::view() const
{
    switch (type) {
        case FlagData::INT: return Value(i);
        case FlagData::FLOAT: return Value(f);
        case FlagData::BOOL: return Value(b);
        case FlagData::STRING: return Value(text);
        case FlagData::VEC2: return Value(v2);
        case FlagData::VEC3: return Value::borrow(&v3);
        case FlagData::VEC4: return Value::borrow(&v4);
        case FlagData::QUAT: return Value::borrow(&q);
        case FlagData::ENTITY: return Value::borrow(&entity);
        default: return Value();
    }
}

FlagDataPtr OwnedValue::toFlag() const
{
    return view().toFlag();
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
    uint64_t contexts[HOOK_CACHE_SIZE];
    Value values[HOOK_CACHE_SIZE];
};

thread_local size_t hookCacheCount = 0;
thread_local HookCacheEntries hookCache;

void clearHookCache()
{
    HookCacheEntries& cache = hookCache;
    for (size_t i = 0; i < hookCacheCount; i++)
        cache.values[i] = Value();
    hookCacheCount = 0;
}

[[gnu::noinline]] void finishEvaluation()
{
    evalDirty = false;
    if (hookCacheCount)
        clearHookCache();
    if (arenaVecCount | arenaEntityCount)
        clearArena();
    if (epochPinned)
        unpinEpoch();
}

struct EvaluationScope {
    [[gnu::always_inline]] EvaluationScope()
    {
        if (evalDepth++ == 0 && resultEntityHeld) [[unlikely]]
            releaseResultEntity();
    }
    [[gnu::always_inline]] ~EvaluationScope()
    {
        if (--evalDepth == 0 && evalDirty) [[unlikely]]
            finishEvaluation();
    }
    EvaluationScope(const EvaluationScope&) = delete;
    EvaluationScope& operator=(const EvaluationScope&) = delete;
};

}

EntityFlag::EntityFlag(EntityRef v)
    : FlagData(ENTITY)
{
    if (v)
        node.store(new EntityRef(std::move(v)), std::memory_order_release);
}

EntityFlag::~EntityFlag()
{
    retireEntity(node.exchange(nullptr));
}

const EntityRef* EntityFlag::borrow()
{
    if (!epochPinned)
        pinEpoch();
    return node.load(std::memory_order_seq_cst);
}

EntityRef EntityFlag::get()
{
    EvaluationScope scope;
    const EntityRef* ref = borrow();
    return ref ? *ref : EntityRef();
}

void EntityFlag::set(EntityRef v)
{
    retireEntity(node.exchange(v ? new EntityRef(std::move(v)) : nullptr, std::memory_order_seq_cst));
}

namespace {

struct HookFrameMask {
    HookFrame* saved = currentHookFrame;
    HookFrameMask() { currentHookFrame = nullptr; }
    ~HookFrameMask() { currentHookFrame = saved; }
};

Value storedValue(FlagData& flag)
{
    switch (flag.type) {
        case FlagData::VEC2: return Value(static_cast<Vec2Flag&>(flag).value);
        case FlagData::VEC3: return Value(static_cast<Vec3Flag&>(flag).value);
        case FlagData::VEC4: return Value(static_cast<Vec4Flag&>(flag).value);
        case FlagData::QUAT: return Value(static_cast<QuatFlag&>(flag).value);
        case FlagData::ENTITY: return Value::borrow(static_cast<EntityFlag&>(flag).borrow());
        default: return Value();
    }
}

Value scriptedVector(FlagData& flag)
{
    switch (flag.type) {
        case FlagData::VEC2: return Value(static_cast<Vec2ScriptFlag&>(flag).get());
        case FlagData::VEC3: return Value(static_cast<Vec3ScriptFlag&>(flag).get());
        case FlagData::VEC4: return Value(static_cast<Vec4ScriptFlag&>(flag).get());
        default: return Value(static_cast<QuatScriptFlag&>(flag).get());
    }
}

Value rawValue(FlagData& flag)
{
    if (flag.isLogicBlock)
        return static_cast<LogicFlag&>(flag).evaluateValue();
    if (flag.isScripted && FlagData::isVectorType(flag.type))
        return scriptedVector(flag);
    switch (flag.type) {
        case FlagData::INT: return Value(flag.raw_int());
        case FlagData::FLOAT: return Value(flag.raw_float());
        case FlagData::BOOL: return Value(flag.raw_bool());
        case FlagData::STRING: return Value(flag.raw_string());
        default: return storedValue(flag);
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

[[gnu::always_inline]] inline Value hookedChain(FlagData& flag);

[[gnu::noinline]] Value hookedArenaValue(FlagData& flag)
{
    EvaluationScope scope;
    return leaveScope(hookedChain(flag));
}

Value hookedValue(FlagData& flag)
{
    if (FlagData::isArenaType(flag.type)) [[unlikely]]
        return hookedArenaValue(flag);
    return hookedChain(flag);
}

[[gnu::always_inline]] inline Value hookedChain(FlagData& flag)
{
    size_t active = flagsInHooksCount;
    for (size_t i = 0; i < active; i++)
        if (flagsInHooks[i] == &flag)
            return rawValue(flag);
    if (active == MAX_ACTIVE_HOOKED_FLAGS)
        return rawValue(flag);

    bool cacheable = evalDepth > 0 && active == 0;
    uint64_t context = 0;
    if (cacheable) {
        context = contextHash();
        HookCacheEntries& cache = hookCache;
        for (size_t i = 0; i < hookCacheCount; i++)
            if (cache.flags[i] == &flag && cache.contexts[i] == context)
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
        cache.contexts[hookCacheCount] = context;
        cache.values[hookCacheCount] = result;
        hookCacheCount++;
        evalDirty = true;
    }
    return result;
}

[[gnu::noinline]] Value tildeContext(size_t column)
{
    if (const ContextEntry* entry = findContext(LogicBlock::ectxKey().name))
        return Value::borrow(entry->entity);
    reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column, "'~' outside a hook or context");
    return Value::nullEntity();
}

Value evaluateTilde(size_t column)
{
    HookFrame* frame = currentHookFrame;
    if (!frame)
        return tildeContext(column);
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
    if (Flag* slot = existingSlot(target))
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
    {
        HookRegistry& registry = hookRegistry();
        std::lock_guard<std::mutex> lock(registry.mutex);
        auto it = registry.byTarget.find(name);
        if (it != registry.byTarget.end())
            attachHookList(slot, it->second.get());
    }
    Flag* runtime = nullptr;
    {
        RuntimeFlags& flags = runtimeFlags();
        std::lock_guard<std::mutex> lock(flags.mutex);
        auto it = flags.slots.find(name);
        if (it != flags.slots.end() && &it->second != &slot)
            runtime = &it->second;
    }
    if (runtime && slot.flag) {
        runtime->setData(slot.flag);
        LogicBlock::invalidateFlagReferences();
    }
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
        if (!Loader<Flag>::loadingInfos.count(hook->target) && !(existingSlot(hook->target) && existingSlot(hook->target)->flag))
            WARNING_MESSAGE("Hook '" + name + "': unknown flag '" + hook->target + "'");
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
            default: return storedValue(flag);
        }
    }
    switch (flag.type) {
        case FlagData::INT: return Value(flag.raw_int());
        case FlagData::FLOAT: return Value(flag.raw_float());
        case FlagData::BOOL: return Value(flag.raw_bool());
        case FlagData::STRING: return Value(flag.raw_string());
        case FlagData::VEC2:
        case FlagData::VEC3:
        case FlagData::VEC4:
        case FlagData::QUAT: return flag.isScripted ? scriptedVector(flag) : Value();
        default: return Value();
    }
}

LogicBlock::Value LogicBlock::Value::defaultFor(FlagData::Type type)
{
    switch (type) {
        case FlagData::FLOAT: return Value(0.0f);
        case FlagData::STRING: return Value(std::string());
        case FlagData::BOOL: return Value(false);
        case FlagData::VEC2: return Value(vec2(0.0f));
        case FlagData::VEC3: return Value::borrow(&zeroVec3);
        case FlagData::VEC4: return Value::borrow(&zeroVec4);
        case FlagData::QUAT: return Value::borrow(&identityQuat);
        case FlagData::ENTITY: return Value::nullEntity();
        default: return Value(0);
    }
}

namespace {

template <typename T>
T readFlagAs(FlagData& flag)
{
    EvaluationScope scope;
    Value value = flag.isHooked() ? hookedChain(flag) : Value::fromFlag(flag);
    if constexpr (std::is_same_v<T, vec2>) return value.asVec2();
    else if constexpr (std::is_same_v<T, vec3>) return value.asVec3();
    else if constexpr (std::is_same_v<T, vec4>) return value.asVec4();
    else if constexpr (std::is_same_v<T, quat>) return value.asQuat();
    else return value.asEntity();
}

}

vec2 FlagData::as_vec2()
{
    if (type == VEC2 && !isComputed() && !isHooked())
        return static_cast<Vec2Flag*>(this)->value;
    if (type == NONE)
        return vec2(0.0f);
    return readFlagAs<vec2>(*this);
}

vec3 FlagData::as_vec3()
{
    if (type == VEC3 && !isComputed() && !isHooked())
        return static_cast<Vec3Flag*>(this)->value;
    if (type == NONE)
        return vec3(0.0f);
    return readFlagAs<vec3>(*this);
}

vec4 FlagData::as_vec4()
{
    if (type == VEC4 && !isComputed() && !isHooked())
        return static_cast<Vec4Flag*>(this)->value;
    if (type == NONE)
        return vec4(0.0f);
    return readFlagAs<vec4>(*this);
}

quat FlagData::as_quat()
{
    if (type == QUAT && !isComputed() && !isHooked())
        return static_cast<QuatFlag*>(this)->value;
    if (type == NONE)
        return quat(1.0f, 0.0f, 0.0f, 0.0f);
    return readFlagAs<quat>(*this);
}

EntityRef FlagData::as_entity()
{
    if (type == ENTITY && !isComputed() && !isHooked())
        return static_cast<EntityFlag*>(this)->get();
    if (type == NONE)
        return EntityRef();
    return readFlagAs<EntityRef>(*this);
}

void LogicBlock::invalidateFlagReferences()
{
    flagGeneration.fetch_add(1, std::memory_order_acq_rel);
    Flags::reattachHooks();
}

namespace {

bool isExtended(FlagData::Type t)
{
    return t >= FlagData::VEC2 && t <= FlagData::ENTITY;
}

bool extendedEquals(const Value& a, const Value& b)
{
    if (a.type != b.type)
        return false;
    switch (a.type) {
        case FlagData::VEC2: return a.v2 == b.v2;
        case FlagData::VEC3: return *a.v3 == *b.v3;
        case FlagData::VEC4: return *a.v4 == *b.v4;
        case FlagData::QUAT: return *a.q == *b.q;
        default: return a.entity() == b.entity();
    }
}

bool equalsSlow(const Value& a, const Value& b)
{
    if (isExtended(a.type) || isExtended(b.type))
        return extendedEquals(a, b);
    switch (a.type) {
        case FlagData::INT: return a.asInt() == b.asInt();
        case FlagData::FLOAT: return a.asFloat() == b.asFloat();
        case FlagData::STRING: return a.text() == b.asString();
        case FlagData::BOOL: return a.b == b.asBool();
        default:
            if (vError.success)
                WARNING_MESSAGE("Unsupported types for '=='");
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
    if (isExtended(a.type) || isExtended(b.type)) {
        typeError(std::string("can't compare ") + typeName(a.type) + (less ? " < " : " > ") + typeName(b.type));
        return false;
    }
    switch (a.type) {
        case FlagData::INT: return less ? a.asInt() < b.asInt() : a.asInt() > b.asInt();
        case FlagData::FLOAT: return less ? a.asFloat() < b.asFloat() : a.asFloat() > b.asFloat();
        default:
            if (vError.success)
                WARNING_MESSAGE(less ? "Unsupported types for '<'" : "Unsupported types for '>'");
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

template <typename V>
Value vectorOp(const V& x, const V& y, char op)
{
    switch (op) {
        case '+': return Value(x + y);
        case '-': return Value(x - y);
        case '*': return Value(x * y);
        default:
            for (int i = 0; i < V::length(); i++)
                if (y[i] == 0.0f) {
                    WARNING_MESSAGE("Division by zero");
                    return Value(V(0.0f));
                }
            return Value(x / y);
    }
}

Value quatOp(const quat& x, const quat& y, char op)
{
    switch (op) {
        case '+': return Value(x + y);
        case '-': return Value(x - y);
        case '*': return Value(x * y);
        default: return Value();
    }
}

Value quatScalarOp(const quat& x, float s, char op)
{
    if (op == '*')
        return Value(x * s);
    if (op == '/') {
        if (s == 0.0f) {
            WARNING_MESSAGE("Division by zero");
            return Value(identityQuat);
        }
        return Value(x / s);
    }
    return Value();
}

Value vectorArithmetic(const Value& a, const Value& b, char op)
{
    Value result;
    if (a.type == b.type) {
        switch (a.type) {
            case FlagData::VEC2: return vectorOp(a.v2, b.v2, op);
            case FlagData::VEC3: return vectorOp(*a.v3, *b.v3, op);
            case FlagData::VEC4: return vectorOp(*a.v4, *b.v4, op);
            case FlagData::QUAT: result = quatOp(*a.q, *b.q, op); break;
            default: break;
        }
    } else if (b.isNumeric()) {
        float s = b.asFloat();
        switch (a.type) {
            case FlagData::VEC2: return vectorOp(a.v2, vec2(s), op);
            case FlagData::VEC3: return vectorOp(*a.v3, vec3(s), op);
            case FlagData::VEC4: return vectorOp(*a.v4, vec4(s), op);
            case FlagData::QUAT: result = quatScalarOp(*a.q, s, op); break;
            default: break;
        }
    } else if (a.isNumeric()) {
        float s = a.asFloat();
        switch (b.type) {
            case FlagData::VEC2: return vectorOp(vec2(s), b.v2, op);
            case FlagData::VEC3: return vectorOp(vec3(s), *b.v3, op);
            case FlagData::VEC4: return vectorOp(vec4(s), *b.v4, op);
            case FlagData::QUAT: if (op == '*') result = quatScalarOp(*b.q, s, op); break;
            default: break;
        }
    } else if (a.type == FlagData::QUAT && op == '*') {
        if (b.type == FlagData::VEC3) return Value(*a.q * *b.v3);
        if (b.type == FlagData::VEC4) return Value(*a.q * *b.v4);
    }
    if (result.type != FlagData::NONE)
        return result;
    typeError(std::string("can't compute ") + typeName(a.type) + " " + op + " " + typeName(b.type));
    return Value(0);
}

Value arithmeticSlow(const Value& a, const Value& b, char op)
{
    if (op == '+' && (a.type == FlagData::STRING || b.type == FlagData::STRING))
        return Value(a.asString() + b.asString());

    if (isExtended(a.type) || isExtended(b.type))
        return vectorArithmetic(a, b, op);

    if (vError.success)
        WARNING_MESSAGE(std::string("Unsupported types for '") + op + "'");
    return Value(0);
}

Value divisionByZero(bool isFloat)
{
    if (isFloat) {
        WARNING_MESSAGE("Division by zero");
        return Value(0.0f);
    }
    WARNING_MESSAGE("Division by zero");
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

const LogicBlock::Function* LogicBlock::resolveOverload(const Function& first, const Arguments& args)
{
    auto it = functions.find(first.getName());
    if (it == functions.end())
        return &first;

    constexpr int NOT_VIABLE = -1;
    auto rank = [&](const Function& f, size_t i) {
        FlagData::Type want = f.getArgType(i), got = args[i].type;
        if (want == got) return 0;
        if (want == FlagData::NONE) return 1;
        if ((want == FlagData::FLOAT && got == FlagData::INT) || (want == FlagData::INT && got == FlagData::FLOAT)) return 2;
        return NOT_VIABLE;
    };
    auto viable = [&](const Function& f) {
        if (!f.isTypeChecked() || f.getArgCount() != args.size())
            return false;
        for (size_t i = 0; i < args.size(); i++)
            if (rank(f, i) == NOT_VIABLE)
                return false;
        return true;
    };
    auto better = [&](const Function& a, const Function& b) {
        bool strictly = false;
        for (size_t i = 0; i < args.size(); i++) {
            int ra = rank(a, i), rb = rank(b, i);
            if (ra > rb)
                return false;
            strictly |= ra < rb;
        }
        return strictly;
    };

    const Function* best = nullptr;
    for (const Function& f : it->second)
        if (viable(f) && (!best || better(f, *best)))
            best = &f;
    if (!best)
        return &first;
    for (const Function& f : it->second)
        if (&f != best && viable(f) && !better(*best, f)) {
            std::string types;
            for (size_t i = 0; i < args.size(); i++)
                types += (i ? ", " : "") + std::string(typeName(args[i].type));
            reportError(ErrorInfos::ErrorType::AMBIGUOUS_CALL, vError.column_start, vError.column_end, first.getName() + "(" + types + ")");
            return nullptr;
        }
    return best;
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

LogicBlock::Value LogicBlock::NotOperatorNode::evaluate() const
{
    return Value(!truth(children[0]->evaluate()));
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
    if (!truth(children[0]->evaluate()))
        return Value(false);
    return Value(truth(children[1]->evaluate()));
}

LogicBlock::Value LogicBlock::LogicalOrOperatorNode::evaluate() const
{
    if (truth(children[0]->evaluate()))
        return Value(true);
    return Value(truth(children[1]->evaluate()));
}

LogicBlock::Value LogicBlock::FallbackNode::evaluate() const
{
    Value result;
    if (runSilently([&] { result = children[0]->evaluate(); }))
        return result;
    return children[1]->evaluate();
}

LogicBlock::Value LogicBlock::ConditionalNode::evaluate() const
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

namespace {

[[gnu::cold, gnu::noinline]] void missingContext(const std::string* key, size_t start, size_t end)
{
    reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, start, end,
        key == LogicBlock::ectxKey().name ? std::string("'~' outside a context") : "'~" + *key + "' outside a context");
}

}

LogicBlock::Value LogicBlock::ContextRefNode::evaluate() const
{
    if (const ContextEntry* entry = findContext(key))
        return Value::borrow(entry->entity);
    if (!silent)
        missingContext(key, column, columnEnd);
    return Value::nullEntity();
}

LogicBlock::Value LogicBlock::ContextNode::evaluate() const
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

LogicBlock::AccessNode::AccessNode(const std::string & value, size_t column) : column(column)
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

LogicBlock::Value LogicBlock::AccessNode::missing(FlagData::Type base) const
{
    FlagData::Type type = accessPaths[base].back()->type->unaryType;
    return type < FlagData::NONE ? Value::defaultFor(type) : Value();
}

LogicBlock::Value LogicBlock::AccessNode::evaluate() const
{
    Value base = children[0]->evaluate();
    return apply(base);
}

LogicBlock::Value LogicBlock::AccessNode::apply(Value& base) const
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

    auto afterOperand = [&] {
        if (tokens.empty())
            return false;
        auto t = tokens.back().type;
        return t == Token::FLAG || t == Token::FUNCTION || t == Token::PARENS_CLOSE || t == Token::ACCESS_MEMBER;
    };
    bool prevBinary = false;

    while (i < n) {
        char c = str[i];
        char next = (i + 1 < n) ? str[i + 1] : '\0';

        if (std::isspace((unsigned char)c)) {
            i++;
            continue;
        }
        if (c == '#' || (c == '/' && next == '*')) {
            size_t end = skipComment(str, i);
            if (end == npos)
                return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, n, "unterminated comment");
            i = end;
            continue;
        }

        {
            bool op = std::strchr("+-*/<>", c) || (next == '=' && (c == '!' || c == '=')) || (next == c && (c == '&' || c == '|'));
            bool binary = op && (c != '-' || afterOperand());
            if (c == '-' && !binary && prevBinary && !std::isspace((unsigned char)str[i - 1]))
                return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "missing space before '-'");
            prevBinary = binary;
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
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '&'");
                push(Token::LOGICAL_AND, "&&", i, i + 1); i += 2; continue;
            case '|':
                if (next != '|')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '|'");
                push(Token::LOGICAL_OR, "||", i, i + 1); i += 2; continue;
            case '!':

                if (next == '=') { push(Token::NOT_EQUALS, "!=", i, i + 1); i += 2; }
                else { push(Token::NOT, "!", i, i); i++; }
                continue;
            case '=':
                if (next != '=')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '='");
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
                return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected ','");
            case '~': {
                size_t start = i++;
                if (i < n && (std::isalpha((unsigned char)str[i]) || str[i] == '_')) {
                    while (i < n) {
                        if (str[i] == '-' && i + 2 < n && str[i + 1] == '-' && isIdentifierChar(str[i + 2])) {
                            i += 3;
                            continue;
                        }
                        if (!isIdentifierChar(str[i]))
                            break;
                        i++;
                    }
                }
                push(Token::FLAG, str.substr(start, i - start), start, i - 1);
                continue;
            }
            case '[': {
                size_t close = findClosingBracket(str, i);
                if (close == npos)
                    return fail(ErrorInfos::ErrorType::UNMATCHED_PARENS, i, n, "missing ']'");
                push(Token::CONTEXT, str.substr(i, close + 1 - i), i, close);
                i = close + 1;
                continue;
            }
            case ']':
                return fail(ErrorInfos::ErrorType::UNMATCHED_PARENS, i, i, "unexpected ']'");
            case '"':
            case '\'': {
                size_t end = skipStringLiteral(str, i);
                if (end == npos)
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, n, "unterminated string");
                push(Token::FLAG, str.substr(i, end - i), i, end - 1);
                i = end;
                continue;
            }
            case '?':
                if (next == '?') {
                    push(Token::FALLBACK, "??", i, i + 1);
                    i += 2;
                    continue;
                }
                if (next != '.' || !afterOperand())
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '?'");
                [[fallthrough]];
            case '.':{
                if (c == '.' && std::isdigit((unsigned char)next))
                    break;

                size_t start = i;

                while (i < n) {
                    char w = str[i];
                    if (w == '?' && i + 1 < n && str[i + 1] == '.') {
                        i += 2;
                        continue;
                    }
                    if (std::isspace((unsigned char)w) || std::strchr("()[]&|!=<>+-*/,\"'~#?", w))
                        break;
                    if (w == '$' && i + 1 < n && str[i + 1] == '{')
                        break;
                    i++;
                }
                if (i == start)
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, std::string("unexpected character '") + c + "'");

                std::string_view word = str.substr(start, i - start);

                // WARNING_MESSAGE((int)tokens.back().toOperationNode(0)->evaluate().type)

                push(Token::ACCESS_MEMBER, word, start, i - 1);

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
        const bool numeric = std::isdigit((unsigned char)c) || c == '.';
        // bool containsMemberAccess = false;
        while (i < n) {
            char w = str[i];
            if (w == '-' && !numeric && i + 2 < n && str[i + 1] == '-' && isIdentifierChar(str[i + 2])) {
                i += 3;
                continue;
            }
            if (std::isspace((unsigned char)w) || std::strchr("()[]&|!=<>+-*/,\"'~#?", w))
                break;
            if (w == '.' && (!numeric || (i + 1 < n && (std::isalpha((unsigned char)str[i + 1]) || str[i + 1] == '_'))))
                break;
            if (w == '$' && i + 1 < n && str[i + 1] == '{')
                break;
            // if(w == '.')
            //     containsMemberAccess = true;
            i++;
        }
        if (i == start)
            return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, std::string("unexpected character '") + c + "'");

        std::string_view word = str.substr(start, i - start);

        // if (containsMemberAccess){ push(Token::ACCESS_MEMBER, word, start, i - 1); continue;}
        if (word == "if") { push(Token::IF, word, start, i - 1); continue; }
        if (word == "then") { push(Token::THEN, word, start, i - 1); continue; }
        if (word == "else") { push(Token::ELSE, word, start, i - 1); continue; }
        if (word == "and") { push(Token::LOGICAL_AND, word, start, i - 1); continue; }
        if (word == "or") { push(Token::LOGICAL_OR, word, start, i - 1); continue; }

        size_t j = i;
        while (j < n && std::isspace((unsigned char)str[j]))
            j++;
        if (j < n && str[j] == '(') {
            size_t close = findClosingParen(str, j);
            if (close == npos)
                return fail(ErrorInfos::ErrorType::UNMATCHED_PARENS, j, n, "missing ')'");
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
            auto contextRef = [&](std::string_view name, bool silent) -> OperationNodePtr {
                const std::string* key = name.size() == 1 ? ectxKey().name : contextKey(name.substr(1)).name;
                return std::make_shared<ContextRefNode>(key, silent, column, column + value.size() - 1);
            };
            if (value.length() >= 4 && value.compare(0, 3, "$!{") == 0 && value.back() == '}') {
                std::string_view inner = std::string_view(value).substr(3, value.length() - 4);
                if (!inner.empty() && inner[0] == '~')
                    return contextRef(inner, true);
                return std::make_shared<FlagRefNode>(std::string(inner), true, column, column + value.size() - 1);
            }
            if (value.length() >= 3 && value[0] == '$' && value[1] == '{' && value.back() == '}') {
                std::string_view inner = std::string_view(value).substr(2, value.length() - 3);
                if (!inner.empty() && inner[0] == '~')
                    return contextRef(inner, false);
                return std::make_shared<FlagRefNode>(std::string(inner), false, column, column + value.size() - 1);
            }
            if (value == "~")
                return std::make_shared<TildeNode>(column);
            if (value[0] == '~')
                return contextRef(value, false);
            if (std::isalpha((unsigned char)value[0]) || value[0] == '_')
                return std::make_shared<FlagRefNode>(value, false, column, column + value.size() - 1);
            reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column + value.size() - 1,
                "unrecognized value '" + value + "'");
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
                if (c == '(' || c == '[') depth++;
                else if (c == ')' || c == ']') depth--;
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
        case FALLBACK:
            return std::make_shared<FallbackNode>();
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
        case ACCESS_MEMBER:
        {
            auto node = std::make_shared<AccessNode>(value, column);
            return node->resolved ? node : nullptr;
        }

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
            case Token::FALLBACK: return 1;
            case Token::LOGICAL_OR: return 2;
            case Token::LOGICAL_AND: return 3;
            case Token::EQUALS:
            case Token::NOT_EQUALS: return 4;
            case Token::LESS_THAN:
            case Token::GREATER_THAN:
            case Token::LESS_THAN_OR_EQUAL:
            case Token::GREATER_THAN_OR_EQUAL: return 5;
            case Token::ADD:
            case Token::SUBTRACT: return 6;
            case Token::MULTIPLY:
            case Token::DIVIDE: return 7;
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
            OperationNodePtr rhs = parseExpression(tokens[opIdx].type == Token::FALLBACK ? p : p + 1);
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

        // if (is(Token::ACCESS_MEMBER)){

        //     i++;
        //     OperationNodePtr operand = parseUnary();
        //     if (!operand)
        //         return nullptr;
        //     OperationNodePtr node = std::make_shared<AccessNode>();
        //     node->addChild(operand);
        //     return node;
        // }

        OperationNodePtr node = parsePrimary();
        while (node && is(Token::ACCESS_MEMBER)) {
            OperationNodePtr access = makeNode(i++);
            if (!access)
                return nullptr;
            access->addChild(node);
            node = access;
        }
        return node;
    }

    OperationNodePtr parseContext(size_t idx)
    {
        std::string_view all(tokens[idx].value);
        size_t column = columnOf(idx);
        auto fail = [&](size_t start, size_t end, std::string message) -> OperationNodePtr {
            failed = true;
            reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column + start, column + end, std::move(message));
            return nullptr;
        };
        auto trim = [&](size_t& s, size_t& e) {
            while (s < e && std::isspace((unsigned char)all[s])) s++;
            while (e > s && std::isspace((unsigned char)all[e - 1])) e--;
        };

        struct Piece { size_t start, end, colon; };
        std::vector<Piece> pieces;
        size_t pieceStart = 1, colon = npos;
        int depth = 0;
        for (size_t k = 1; k + 1 < all.size();) {
            size_t skipped = skipOpaque(all, k);
            if (skipped == npos)
                break;
            if (skipped != k) {
                k = skipped;
                continue;
            }
            char c = all[k];
            if (c == '(' || c == '[') depth++;
            else if (c == ')' || c == ']') depth--;
            else if (depth == 0 && c == ':' && colon == npos) colon = k;
            else if (depth == 0 && c == ',') {
                pieces.push_back({ pieceStart, k, colon });
                pieceStart = k + 1;
                colon = npos;
            }
            k++;
        }
        pieces.push_back({ pieceStart, all.size() - 1, colon });

        auto node = std::make_shared<ContextNode>();
        node->expectedChildren = (int)pieces.size() + 1;
        for (const Piece& piece : pieces) {
            size_t s = piece.start, e = piece.end;
            trim(s, e);
            if (s == e)
                return fail(0, all.size() - 1, pieces.size() == 1 ? "empty context" : "empty entry");
            const std::string* key = ectxKey().name;
            size_t vs = s, ve = e;
            if (piece.colon != npos) {
                size_t ns = s, ne = piece.colon;
                trim(ns, ne);
                std::string_view name = all.substr(ns, ne - ns);
                if (!name.empty() && name[0] == '~') {
                    name.remove_prefix(1);
                    ns++;
                }
                bool valid = !name.empty() && (std::isalpha((unsigned char)name[0]) || name[0] == '_');
                for (size_t k = 0; valid && k < name.size(); k++) {
                    if (name[k] == '-' && k + 2 < name.size() && name[k + 1] == '-' && isIdentifierChar(name[k + 2])) {
                        k++;
                        continue;
                    }
                    valid = isIdentifierChar(name[k]);
                }
                if (name.empty())
                    return fail(piece.colon, piece.colon, "missing name");
                if (!valid)
                    return fail(ns, ne - 1, "invalid name '" + std::string(name) + "'");
                key = contextKey(name).name;
                vs = piece.colon + 1;
                trim(vs, ve);
                if (vs == ve)
                    return fail(piece.colon, piece.colon, "missing value");
            } else if (pieces.size() > 1)
                return fail(s, e - 1, "expected 'name : value'");
            for (const std::string* other : node->keys)
                if (other == key)
                    return fail(s, e - 1, "duplicate '" + *key + "'");

            size_t savedStart = vError.column_start;
            size_t savedEnd = vError.column_end;
            vError.column_start = column + vs;
            vError.column_end = vError.column_start;
            OperationNodePtr value = compileTree(all.substr(vs, ve - vs));
            vError.column_start = savedStart;
            vError.column_end = savedEnd;
            if (!value) {
                failed = true;
                return nullptr;
            }
            node->keys.push_back(key);
            node->columns.push_back({ (uint32_t)(column + vs), (uint32_t)(column + ve - 1) });
            node->addChild(value);
        }
        return node;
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
                    error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, ifIdx, "missing condition");
                    return nullptr;
                }
                OperationNodePtr condition = parseExpression();
                if (!condition)
                    return nullptr;
                if (!is(Token::THEN)) {
                    error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, atEnd() ? ifIdx : i,
                        "missing 'then'");
                    return nullptr;
                }
                i++;
                OperationNodePtr thenBranch = parseExpression();
                if (!thenBranch)
                    return nullptr;
                OperationNodePtr node = std::make_shared<ConditionalNode>();
                node->addChild(condition);
                node->addChild(thenBranch);
                if (is(Token::ELSE)) {
                    i++;
                    OperationNodePtr elseBranch = parseExpression();
                    if (!elseBranch)
                        return nullptr;
                    node->addChild(elseBranch);
                }
                return node;
            }
            case Token::THEN:
            case Token::ELSE:
                error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, i, "'" + token.value + "' without 'if'");
                return nullptr;
            case Token::PARENS_CLOSE:
                error(ErrorInfos::ErrorType::UNMATCHED_PARENS, i, "unexpected ')'");
                return nullptr;
            case Token::FLAG:
            case Token::FUNCTION: {
                size_t idx = i++;
                return makeNode(idx);
            }
            case Token::CONTEXT: {
                size_t idx = i++;
                OperationNodePtr node = parseContext(idx);
                if (!node)
                    return nullptr;
                if (!is(Token::PARENS_OPEN)) {
                    error(ErrorInfos::ErrorType::SYNTAX_ERROR, atEnd() ? idx : i, "expected '(' after context");
                    return nullptr;
                }
                OperationNodePtr body = parsePrimary();
                if (!body)
                    return nullptr;
                node->addChild(body);
                return node;
            }
            default:
                error(ErrorInfos::ErrorType::SYNTAX_ERROR, i, "missing operand before '" + token.value + "'");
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
    if (node->nodeType == OperationNode::FALLBACK) {
        OperationNodePtr& left = node->children[0];
        OperationNodePtr right = foldConstants(node->children[1]);
        if (!runSilently([&] { left = foldConstants(left); }))
            return right;
        if (dynamic_cast<const FlagValueNode*>(left.get()))
            return left;
        left->parent = node;
        node->children[1] = right;
        right->parent = node;
        return node;
    }

    for (OperationNodePtr& child : node->children) {
        child = foldConstants(child);
        child->parent = node;
    }

    auto isConstant = [](const OperationNodePtr& n) { return dynamic_cast<const FlagValueNode*>(n.get()) != nullptr; };
    auto constant = [](Value v) -> OperationNodePtr { return std::make_shared<FlagValueNode>(std::move(v)); };

    switch (node->nodeType) {
        case OperationNode::VALUE:
        case OperationNode::CONTEXT:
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
    EvaluationScope scope;
    Value folded = node->evaluate();
    if (FlagData::isArenaType(folded.type))
        return node;
    return constant(std::move(folded));
}

FlagDataPtr LogicBlock::evaluate(std::string_view expression)
{
    OperationNodePtr root = compileTree(expression);
    if (!root)
        return FlagData::MakeFlag("");

    EvaluationScope scope;
    return root->evaluate().toFlag();
}

std::shared_ptr<const LogicBlock::Expression> LogicBlock::Expression::compile(std::string source, std::string* fileName)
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

LogicBlock::Value LogicBlock::Expression::evaluateValue(bool* success, std::string* fileName) const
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

OwnedValue LogicBlock::Expression::evaluateOwned(bool* success, std::string* fileName) const
{
    EvaluationScope scope;
    return OwnedValue(evaluateValue(success, fileName));
}

FlagDataPtr LogicBlock::Expression::evaluate(bool* success, std::string* fileName) const
{
    EvaluationScope scope;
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
        LogicOriginScope scope(origin);
        compiled.push_back(LogicBlock::Expression::compile(logicBlock));
        e = compiled.back().get();
        expression.store(e, std::memory_order_release);
    }
    return e;
}

LogicBlock::Value LogicFlag::evaluateValue()
{
    if (!FlagData::isArenaType(type)) [[likely]]
        return evaluateChecked();
    EvaluationScope scope;
    return leaveScope(evaluateChecked());
}

LogicBlock::Value LogicFlag::evaluateChecked()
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
        }, origin.get());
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

std::string LogicBlock::expandTemplate(const std::string& text, const LogicOrigin* origin)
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
        ErrorContextScope scope(text.c_str(), nullptr, origin);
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

bool LogicBlock::Assignment::execute(std::string* fileName) const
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

namespace {

using Arguments = LogicBlock::Arguments;
using Function = LogicBlock::Function;
constexpr FlagData::Type ANY = FlagData::NONE;

Value argumentError(const char* function, const char* expected, const Value& got)
{
    typeError(std::string(function) + ": expected " + expected + ", got " + typeName(got.type));
    return Value();
}

template <typename F>
Value withVector(const char* function, const Value& v, F&& f)
{
    switch (v.type) {
        case FlagData::VEC2: return f(v.v2);
        case FlagData::VEC3: return f(*v.v3);
        case FlagData::VEC4: return f(*v.v4);
        default: return argumentError(function, "a vector", v);
    }
}

template <typename F>
Value withVectors(const char* function, const Value& a, const Value& b, F&& f)
{
    if (a.type != b.type)
        return argumentError(function, typeName(a.type), b);
    switch (a.type) {
        case FlagData::VEC2: return f(a.v2, b.v2);
        case FlagData::VEC3: return f(*a.v3, *b.v3);
        case FlagData::VEC4: return f(*a.v4, *b.v4);
        default: return argumentError(function, "a vector", a);
    }
}

template <typename V>
V broadcast(const Value& v, FlagData::Type type)
{
    if (v.isNumeric())
        return V(v.asFloat());
    if (v.type != type)
        return V(0.0f);
    if constexpr (V::length() == 2) return v.v2;
    else if constexpr (V::length() == 3) return *v.v3;
    else return *v.v4;
}

bool broadcastable(const Value& v, FlagData::Type type)
{
    return v.isNumeric() || v.type == type;
}

template <typename F>
Value componentwise(const char* function, const Value* args, size_t count, F&& f)
{
    FlagData::Type type = FlagData::NONE;
    bool allInt = true;
    for (size_t i = 0; i < count; i++) {
        if (FlagData::isVectorType(args[i].type) && args[i].type != FlagData::QUAT) {
            if (type == FlagData::NONE)
                type = args[i].type;
        } else if (!args[i].isNumeric())
            return argumentError(function, "numbers or vectors", args[i]);
        allInt = allInt && args[i].type == FlagData::INT;
    }
    for (size_t i = 0; i < count; i++)
        if (type != FlagData::NONE && !broadcastable(args[i], type))
            return argumentError(function, typeName(type), args[i]);
    auto apply = [&](auto zero) -> Value {
        using V = decltype(zero);
        V v[3];
        for (size_t i = 0; i < count; i++)
            v[i] = broadcast<V>(args[i], type);
        return Value(f(v[0], v[1], v[2]));
    };
    switch (type) {
        case FlagData::VEC2: return apply(vec2());
        case FlagData::VEC3: return apply(vec3());
        case FlagData::VEC4: return apply(vec4());
        default: break;
    }
    if (allInt) {
        int v[3] = { 0, 0, 0 };
        for (size_t i = 0; i < count; i++)
            v[i] = args[i].i;
        return Value(f(v[0], v[1], v[2]));
    }
    float v[3] = { 0.0f, 0.0f, 0.0f };
    for (size_t i = 0; i < count; i++)
        v[i] = args[i].asFloat();
    return Value(f(v[0], v[1], v[2]));
}

const quat* quatArgument(const char* function, const Value& v)
{
    if (v.type == FlagData::QUAT)
        return v.q;
    argumentError(function, "a quat", v);
    return nullptr;
}

void registerVectorFunctions()
{
    const FlagData::Type F = FlagData::FLOAT;
    auto reg = [](const char* name, FlagData::Type ret, std::vector<FlagData::Type> types, Function::FuncType f) {
        LogicBlock::registerFunction(Function(name, ret, types, std::move(f)));
    };

    reg("vec2", FlagData::VEC2, { F, F }, [](const Arguments& a) { return Value(vec2(a[0].asFloat(), a[1].asFloat())); });
    reg("vec2", FlagData::VEC2, { ANY }, [](const Arguments& a) -> Value {
        switch (a[0].type) {
            case FlagData::VEC3: return Value(vec2(*a[0].v3));
            case FlagData::VEC4: return Value(vec2(*a[0].v4));
            case FlagData::VEC2: return a[0];
            default: return a[0].isNumeric() ? Value(vec2(a[0].asFloat())) : argumentError("vec2", "a number or a vector", a[0]);
        }
    });
    reg("vec3", FlagData::VEC3, { F, F, F }, [](const Arguments& a) { return Value(vec3(a[0].asFloat(), a[1].asFloat(), a[2].asFloat())); });
    reg("vec3", FlagData::VEC3, { ANY, F }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC2)
            return argumentError("vec3", "a vec2", a[0]);
        return Value(vec3(a[0].v2, a[1].asFloat()));
    });
    reg("vec3", FlagData::VEC3, { ANY }, [](const Arguments& a) -> Value {
        switch (a[0].type) {
            case FlagData::VEC4: return Value(vec3(*a[0].v4));
            case FlagData::VEC3: return a[0];
            default: return a[0].isNumeric() ? Value(vec3(a[0].asFloat())) : argumentError("vec3", "a number, a vec3 or a vec4", a[0]);
        }
    });
    reg("vec4", FlagData::VEC4, { F, F, F, F }, [](const Arguments& a) { return Value(vec4(a[0].asFloat(), a[1].asFloat(), a[2].asFloat(), a[3].asFloat())); });
    reg("vec4", FlagData::VEC4, { ANY, F, F }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC2)
            return argumentError("vec4", "a vec2", a[0]);
        return Value(vec4(a[0].v2, a[1].asFloat(), a[2].asFloat()));
    });
    reg("vec4", FlagData::VEC4, { ANY, F }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC3)
            return argumentError("vec4", "a vec3", a[0]);
        return Value(vec4(*a[0].v3, a[1].asFloat()));
    });
    reg("vec4", FlagData::VEC4, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::VEC4)
            return a[0];
        return a[0].isNumeric() ? Value(vec4(a[0].asFloat())) : argumentError("vec4", "a number or a vec4", a[0]);
    });
    reg("quat", FlagData::QUAT, { F, F, F, F }, [](const Arguments& a) { return Value(quat(a[0].asFloat(), a[1].asFloat(), a[2].asFloat(), a[3].asFloat())); });
    reg("quat", FlagData::QUAT, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT)
            return a[0];
        if (a[0].type == FlagData::VEC3)
            return Value(quat(*a[0].v3));
        return argumentError("quat", "a quat or a vec3 of euler angles", a[0]);
    });
    reg("angle_axis", FlagData::QUAT, { F, ANY }, [](const Arguments& a) -> Value {
        if (a[1].type != FlagData::VEC3)
            return argumentError("angle_axis", "a vec3 axis", a[1]);
        float axisLength = length(*a[1].v3);
        if (axisLength == 0.0f)
            return Value(identityQuat);
        return Value(angleAxis(a[0].asFloat(), *a[1].v3 / axisLength));
    });
    reg("euler", FlagData::VEC3, { ANY }, [](const Arguments& a) -> Value {
        const quat* q = quatArgument("euler", a[0]);
        return q ? Value(eulerAngles(*q)) : Value();
    });
    reg("inverse", FlagData::QUAT, { ANY }, [](const Arguments& a) -> Value {
        const quat* q = quatArgument("inverse", a[0]);
        return q ? Value(inverse(*q)) : Value();
    });
    reg("slerp", FlagData::QUAT, { ANY, ANY, F }, [](const Arguments& a) -> Value {
        const quat* x = quatArgument("slerp", a[0]);
        const quat* y = x ? quatArgument("slerp", a[1]) : nullptr;
        return y ? Value(slerp(*x, *y, a[2].asFloat())) : Value();
    });
    reg("radians", F, { F }, [](const Arguments& a) { return Value(radians(a[0].asFloat())); });
    reg("degrees", F, { F }, [](const Arguments& a) { return Value(degrees(a[0].asFloat())); });

    reg("length", F, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT)
            return Value(length(*a[0].q));
        return withVector("length", a[0], [](const auto& v) { return Value(length(v)); });
    });
    reg("normalize", ANY, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT)
            return Value(normalize(*a[0].q));
        return withVector("normalize", a[0], [](const auto& v) {
            float size = length(v);
            return Value(size == 0.0f ? v : v / size);
        });
    });
    reg("distance", F, { ANY, ANY }, [](const Arguments& a) {
        return withVectors("distance", a[0], a[1], [](const auto& x, const auto& y) { return Value(distance(x, y)); });
    });
    reg("dot", F, { ANY, ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT && a[1].type == FlagData::QUAT)
            return Value(dot(*a[0].q, *a[1].q));
        return withVectors("dot", a[0], a[1], [](const auto& x, const auto& y) { return Value(dot(x, y)); });
    });
    reg("cross", FlagData::VEC3, { ANY, ANY }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC3)
            return argumentError("cross", "a vec3", a[0]);
        if (a[1].type != FlagData::VEC3)
            return argumentError("cross", "a vec3", a[1]);
        return Value(cross(*a[0].v3, *a[1].v3));
    });
    reg("mix", ANY, { ANY, ANY, F }, [](const Arguments& a) -> Value {
        float t = a[2].asFloat();
        if (a[0].type == FlagData::QUAT && a[1].type == FlagData::QUAT)
            return Value(slerp(*a[0].q, *a[1].q, t));
        if (a[0].isNumeric() && a[1].isNumeric())
            return Value(mix(a[0].asFloat(), a[1].asFloat(), t));
        return withVectors("mix", a[0], a[1], [t](const auto& x, const auto& y) { return Value(mix(x, y, t)); });
    });
    reg("abs", ANY, { ANY }, [](const Arguments& a) {
        return componentwise("abs", a.begin(), 1, [](const auto& x, const auto&, const auto&) { return abs(x); });
    });
    reg("min", ANY, { ANY, ANY }, [](const Arguments& a) {
        return componentwise("min", a.begin(), 2, [](const auto& x, const auto& y, const auto&) { return min(x, y); });
    });
    reg("max", ANY, { ANY, ANY }, [](const Arguments& a) {
        return componentwise("max", a.begin(), 2, [](const auto& x, const auto& y, const auto&) { return max(x, y); });
    });
    reg("clamp", ANY, { ANY, ANY, ANY }, [](const Arguments& a) {
        return componentwise("clamp", a.begin(), 3, [](const auto& x, const auto& lo, const auto& hi) { return clamp(x, lo, hi); });
    });
}

}

namespace {

using T_ = FlagData::Type;

constexpr bool isScalar(T_ t) { return t == FlagData::INT || t == FlagData::FLOAT || t == FlagData::BOOL || t == FlagData::STRING; }

template <T_ From, T_ To>
Value castValue(const Value&) = delete;

template <T_ From, T_ To> requires (From == To)
Value castValue(const Value& v) { return v; }

template <T_ From, T_ To> requires (From != To && To == FlagData::STRING)
Value castValue(const Value& v) { return Value(v.asString()); }

template <T_ From, T_ To> requires (From != To && isScalar(From) && To == FlagData::INT)
Value castValue(const Value& v) { return Value(v.asInt()); }

template <T_ From, T_ To> requires (From != To && isScalar(From) && To == FlagData::FLOAT)
Value castValue(const Value& v) { return Value(v.asFloat()); }

template <T_ From, T_ To> requires (From != To && (isScalar(From) || From == FlagData::ENTITY) && To == FlagData::BOOL)
Value castValue(const Value& v) { return Value(v.asBool()); }

using CastFn = Value (*)(const Value&);

template <T_ From, T_ To>
constexpr CastFn castFn()
{
    if constexpr (requires(const Value& v) { castValue<From, To>(v); })
        return &castValue<From, To>;
    else
        return nullptr;
}

template <size_t... I>
constexpr std::array<CastFn, sizeof...(I)> castTable(std::index_sequence<I...>)
{
    return { castFn<T_(I / FlagData::NONE), T_(I % FlagData::NONE)>()... };
}

constexpr auto castFns = castTable(std::make_index_sequence<FlagData::NONE * FlagData::NONE>());

template <size_t... I>
constexpr bool castsMatchTable(std::index_sequence<I...>)
{
    return ((LogicBlock::Casts::allowed(T_(I / FlagData::NONE), T_(I % FlagData::NONE)) == (castFns[I] != nullptr)) && ...);
}

static_assert(castsMatchTable(std::make_index_sequence<FlagData::NONE * FlagData::NONE>()), "every allowed cast needs a castValue, and only those");

}

void LogicBlock::registerTypecast(const char* name, FlagData::Type to)
{
    for (size_t from = 0; from < FlagData::NONE; from++)
        if (CastFn fn = castFns[from * FlagData::NONE + to])
            registerFunction(Function(name, to, { FlagData::Type(from) }, [fn](const Arguments& args) { return fn(args[0]); }));
}

void LogicBlock::registerAllFunctions()
{
    registerVectorFunctions();

    registerTypecast("int",    FlagData::INT);
    registerTypecast("float",  FlagData::FLOAT);
    registerTypecast("bool",   FlagData::BOOL);
    registerTypecast("string", FlagData::STRING);
    registerTypecast("entity", FlagData::ENTITY);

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

        LogicBlock::registerFunction(
        LogicBlock::Function(
            "notif",
            FlagData::Type::VEC3,
            {
                FlagData::Type::VEC3
            },
            [](const Arguments& args) -> Value
            {
                // std::cout << args[0].asString() << std::endl;
                NOTIF_MESSAGE(args[0].asString())
                return Value(args[0]);
            }
        )
    );


    LogicBlock::registerFunction(
        LogicBlock::Function(
            "smoothstep",
            FlagData::Type::FLOAT, {FlagData::Type::FLOAT, FlagData::Type::FLOAT, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asFloat(), args[1].asFloat(), args[2].asFloat()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "smoothstep",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::VEC2},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asVec2(), args[1].asVec2(), args[2].asVec2()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "smoothstep",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::VEC3},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asVec3(), args[1].asVec3(), args[2].asVec3()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "smoothstep",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::VEC4},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asVec4(), args[1].asVec4(), args[2].asVec4()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "linearstep",
            FlagData::Type::FLOAT, {FlagData::Type::FLOAT, FlagData::Type::FLOAT, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asFloat(), args[1].asFloat(), args[2].asFloat()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "linearstep",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::VEC2},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asVec2(), args[1].asVec2(), args[2].asVec2()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "linearstep",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::VEC3},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asVec3(), args[1].asVec3(), args[2].asVec3()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "linearstep",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::VEC4},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asVec4(), args[1].asVec4(), args[2].asVec4()));
            }
        )
    );


    LogicBlock::registerFunction(
        LogicBlock::Function(
            "mix",
            FlagData::Type::FLOAT, {FlagData::Type::FLOAT, FlagData::Type::FLOAT, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asFloat(), args[1].asFloat(), args[2].asFloat()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "mix",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::VEC2},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec2(), args[1].asVec2(), args[2].asVec2()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "mix",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::VEC3},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec3(), args[1].asVec3(), args[2].asVec3()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "mix",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::VEC4},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec4(), args[1].asVec4(), args[2].asVec4()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "mix",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec2(), args[1].asVec2(), args[2].asFloat()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "mix",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec3(), args[1].asVec3(), args[2].asFloat()));
            }
        )
    );

    LogicBlock::registerFunction(
        LogicBlock::Function(
            "mix",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec4(), args[1].asVec4(), args[2].asFloat()));
            }
        )
    );
}

void ErrorInfos::clear()
{
    success = true;
    errorType = ErrorType::NONE;
    fileName = nullptr;
    origin = nullptr;
    LineContent = nullptr;
    messageExtra = nullptr;
    lineNumber = -1;
    column_start = 0;
    column_end = 0;
}

namespace {

std::string callerLocation()
{
#ifndef _WIN32
    const auto module = std::filesystem::path(__FILE__).parent_path().filename();
    for (const auto& frame : std::stacktrace::current(1)) {
        std::string file = frame.source_file();
        if (file.empty() || file.starts_with("/usr/") || file.starts_with("../"))
            continue;
        if (std::filesystem::path(file).parent_path().filename() == module)
            continue;
        return file + ":" + std::to_string(frame.source_line());
    }
#endif
    return {};
}

}

std::string ErrorInfos::location(int line) const
{
    if (origin)
        return origin->file + ":" + std::to_string(origin->line + line);
    if (fileName)
        return *fileName + ":" + std::to_string(line + 1);
    return callerLocation();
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
            errorMsg += withExtra("Malformed if");
            break;
        case ErrorType::FUNCTION_CALL_ERROR_COUNT:
            errorMsg += withExtra("Wrong argument count");
            break;
        case ErrorType::FUNCTION_CALL_ERROR_TYPE:
            errorMsg += withExtra("Wrong argument type");
            break;
        case ErrorType::INVALID_ASSIGNMENT:
            errorMsg += withExtra("Invalid assignment");
            break;
        case ErrorType::RECURSION_LIMIT:
            errorMsg += withExtra("Recursion too deep");
            break;
        case ErrorType::UNKNOWN_ACCESS : 
            errorMsg += withExtra("Unknown member");
            break;
        case ErrorType::AMBIGUOUS_CALL:
            errorMsg += withExtra("Ambiguous call");
            break;
        default:
            errorMsg += "Unknown error";
            break;
    }

    if (vError.column_start > 0 && LineContent != nullptr)
    {
        int lineIndex = lineNumber > 0 ? lineNumber : 0;
        const char* lineStart = LineContent;
        for (int l = 0; l < lineIndex && *lineStart; lineStart++)
            if (*lineStart == '\n')
                l++;
        const char* lineEnd = std::strchr(lineStart, '\n');
        while (lineEnd && vError.column_start - 1 > size_t(lineEnd - lineStart)) {
            size_t skipped = size_t(lineEnd - lineStart) + 1;
            vError.column_start -= skipped;
            vError.column_end = vError.column_end > skipped ? vError.column_end - skipped : vError.column_start;
            lineStart = lineEnd + 1;
            lineEnd = std::strchr(lineStart, '\n');
            lineIndex++;
        }
        std::string line = lineEnd ? std::string(lineStart, lineEnd) : std::string(lineStart);
        const std::string where = location(lineIndex);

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
        if (!where.empty())
            std::cerr << TERMINAL_RESET << " at " << TERMINAL_FILENAME << where;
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
        const std::string where = location(lineNumber > 0 ? lineNumber : 0);
        if (!where.empty())
            std::cerr << " at " << TERMINAL_FILENAME << where << TERMINAL_RESET;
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

        if (auto tilde = dynamic_cast<const TildeNode*>(n)) {
            uint32_t column = static_cast<uint32_t>(tilde->column);
            emit(LOAD_TILDE, 0, 0, { column, column });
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

bool LogicBytecode::build(const OperationNodePtr& root)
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
    lone = program.size() == 2 && (first <= LOAD_FLAG_SILENT || first == LOAD_TILDE || first == LOAD_CONTEXT);
    return true;
}

namespace {

[[gnu::noinline]] void beginFallback(LogicBlock::Value& marker)
{
    marker = LogicBlock::Value(vError.success);
    vError.success = true;
    ErrorInfos::silenced++;
}

[[gnu::noinline]] bool endFallback(LogicBlock::Value& marker, LogicBlock::Value& result)
{
    ErrorInfos::silenced--;
    bool ok = vError.success;
    vError.success = marker.b;
    if (ok)
        marker = std::move(result);
    return ok;
}

}

inline FlagData* LogicBytecode::cachedFlag(const FlagEntry& entry) const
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

LogicBlock::Value LogicBytecode::evaluate() const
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

    static_assert(RETURN == 0x01 && TO_BOOL == 0x16 && ADD_CONST == 0x17 && GE_CONST == 0x20 && LOAD_TILDE == 0x21 && LOAD_CONTEXT == 0x22 && ACCESS == 0x25 && CATCH == 0x27, "dispatch table must match the opcode values");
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
    VM_OP(LOAD_TILDE) v[top++] = evaluateTilde(columns[ip - begin].first); VM_NEXT();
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

[[gnu::always_inline]] inline LogicBlock::Value LogicBytecode::loadFlag(size_t pc, size_t index) const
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

LogicBlock::Value LogicBytecode::single() const
{
    const Instruction& first = program[0];
    switch (first.op) {
        case LOAD_CONST: return constants[first.arg];
        case LOAD_FLAG: return loadFlag(0, first.arg);
        case LOAD_FLAG_SILENT: return readFlag(0, true);
        case LOAD_CONTEXT: return loadContext(0);
        default: return evaluateTilde(columns[0].first);
    }
}

LogicBlock::Value LogicBytecode::loadContext(size_t pc) const
{
    const Instruction& instruction = program[pc];
    const std::string* key = contextKeys[instruction.arg];
    if (const ContextEntry* entry = findContext(key))
        return Value::borrow(entry->entity);
    if (!instruction.count)
        missingContext(key, columns[pc].first, columns[pc].second);
    return Value::nullEntity();
}

LogicBlock::Value LogicBytecode::readFlag(size_t pc, bool silent, size_t index) const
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

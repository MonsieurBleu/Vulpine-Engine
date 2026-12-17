#include "Flags/FlagsRegistry.hpp"
#include "Flags/Internal.hpp"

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

}

namespace flags_internal {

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

}

namespace {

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
                else if (pair.second->isScript)
                {
                    s = pair.second->typeToString() + " \"" + pair.first + "\" \"$(" + static_cast<ScriptFlag*>(pair.second.flag.get())->getSource() + ")\"";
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
            std::vector<std::pair<std::string, Flag>> luaFlags = data.getAllFlags();
            out->Entry();
            out->write("LuaFlags", sizeof("LuaFlags") - 1);
            out->Tabulate();
                for (const auto& pair : luaFlags) {
                    if (pair.second->isLua) {
                        out->Entry();
                        std::string s = "\"" + pair.second->typeToString() + "\" \"" + pair.first + "\" \"" + ((LuaFlagBase*)(pair.second.flag.get()))->luaScriptName + "\"";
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
    auto originOf = [&](const char* token) -> ScriptOriginPtr {
        if (!buff->data || token < buff->data || token > buff->data + buff->getSize())
            return nullptr;
        size_t offset = size_t(token - buff->data);
        for (; scanned < offset; scanned++)
            if (buff->originalData[scanned] == '\n')
                line++;
        return std::make_shared<ScriptOrigin>(ScriptOrigin { source, line });
    };

    // buff->read();

    const char* name = buff->read();
    if (strcmp(name, "Flags") != 0) {
        ERROR_MESSAGE("Expected 'Flags', got '" + std::string(name) + "'");
        return data;
    }

    auto readHook = [&]() {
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
        ScriptOriginScope origin(originOf(expressionToken));
        if (expression.size() >= 3 && expression[0] == '$' && expression[1] == '(' && expression.back() == ')')
            expression = expandFileSymbol(std::string_view(expression).substr(2, expression.size() - 3), stem);
        if (!Flags::addHook(hookName, target, expression, priority))
            WARNING_MESSAGE("Invalid expression in hook '" + hookName + "'");
    };

    while (NEW_VALUE)
    {
        const char* member = buff->read();
        // std::cout << "Reading Flags member: " << member << std::endl;
        if (strcmp(member, "ValueFlags") == 0) {
            while (NEW_VALUE) {
                const char* typeStr = buff->read();
                str2upper((char*)typeStr);

                if (strcmp(typeStr, "HOOK") == 0) {
                    readHook();
                    continue;
                }

                if (strcmp(typeStr, "TEMPLATE") == 0) {
                    std::string templateName = expandFileSymbolInName(buff->read(), stem);
                    const char* templateText = buff->read();
                    ScriptOriginScope origin(originOf(templateText));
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
                bool isScript = false;
                std::string expressionStr;
                ScriptOriginScope origin(nullptr);
                if (valueStr[0] == '$' && valueStr[1] == '(')
                {
                    loadingOrigin() = originOf(valueStr);
                    isScript = true;
                    expressionStr = std::string(valueStr);

                    // remove $() from expressionStr
                    expressionStr = expandFileSymbol(std::string_view(expressionStr).substr(2, expressionStr.length() - 3), stem);
                }

                switch (type) {
                    case FlagData::INT:
                    {
                        if (isScript)
                        {
                            data.setFlagFromScript<int>(name, expressionStr);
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
                        if (isScript)
                        {
                            data.setFlagFromScript<float>(name, expressionStr);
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
                        if (isScript)
                        {
                            data.setFlagFromScript<std::string>(name, expressionStr);
                            break;
                        }

                        data.setFlag<std::string>(name, std::string(valueStr));
                        break;
                    case FlagData::BOOL:
                        if (isScript)
                        {
                            data.setFlagFromScript<bool>(name, expressionStr);
                            break;
                        }
                        data.setFlag<bool>(name, FastTextParser::read<bool>(valueStr));
                        break;
                    case FlagData::VEC2:
                    case FlagData::VEC3:
                    case FlagData::VEC4:
                    case FlagData::QUAT:
                    {
                        if (isScript)
                        {
                            data.setFlag(name, FlagData::MakeScriptFlag(type, expressionStr));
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
                        if (isScript)
                        {
                            data.setFlag(name, FlagData::MakeScriptFlag(type, expressionStr));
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
                readHook();
            }
        } else if (strcmp(member, "LuaFlags") == 0 || strcmp(member, "ScriptFlags") == 0) {
            while (NEW_VALUE) {
                const char* typeStr = buff->read();
                str2upper((char*)typeStr);
                if (strcmp(typeStr, "HOOK") == 0) {
                    readHook();
                    continue;
                }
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
                        data.setFlagFromLua<int>(name, std::string(scriptName));
                        break;
                    case FlagData::FLOAT:
                        data.setFlagFromLua<float>(name, std::string(scriptName));
                        break;
                    case FlagData::STRING:
                        data.setFlagFromLua<std::string>(name, std::string(scriptName));
                        break;
                    case FlagData::BOOL:
                        data.setFlagFromLua<bool>(name, std::string(scriptName));
                        break;
                    case FlagData::VEC2:
                        data.setFlagFromLua<vec2>(name, std::string(scriptName));
                        break;
                    case FlagData::VEC3:
                        data.setFlagFromLua<vec3>(name, std::string(scriptName));
                        break;
                    case FlagData::VEC4:
                        data.setFlagFromLua<vec4>(name, std::string(scriptName));
                        break;
                    case FlagData::QUAT:
                        data.setFlagFromLua<quat>(name, std::string(scriptName));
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

#include "Flags/FlagData.hpp"
#include "Flags/Internal.hpp"

template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLua<int>(const std::string& scriptName);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLua<float>(const std::string& scriptName);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLua<std::string>(const std::string& scriptName);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromLua<bool>(const std::string& scriptName);

template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<int>(const std::string& source);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<float>(const std::string& source);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<std::string>(const std::string& source);
template <>
std::shared_ptr<FlagData> FlagData::MakeFlagFromScript<bool>(const std::string& source);

template <>
FlagData& FlagData::operator= <int>(const LuaNameWrapper& v);
template <>
FlagData& FlagData::operator= <float>(const LuaNameWrapper& v);
template <>
FlagData& FlagData::operator= <std::string>(const LuaNameWrapper& v);
template <>
FlagData& FlagData::operator= <bool>(const LuaNameWrapper& v);

template <>
Flag& Flag::operator= <int>(const LuaNameWrapper& v)
{
    setData(FlagData::MakeFlagFromLua<int>(v.scriptName));

    return *this;
}

template <>
Flag& Flag::operator= <float>(const LuaNameWrapper& v)
{
    setData(FlagData::MakeFlagFromLua<float>(v.scriptName));
    return *this;
}

template <>
Flag& Flag::operator= <std::string>(const LuaNameWrapper& v)
{
    setData(FlagData::MakeFlagFromLua<std::string>(v.scriptName));
    return *this;
}

template <>
Flag& Flag::operator= <bool>(const LuaNameWrapper& v)
{
    setData(FlagData::MakeFlagFromLua<bool>(v.scriptName));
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

FlagDataPtr FlagData::MakeScriptFlag(Type type, const std::string& source) {
    return std::make_shared<ScriptFlag>(type, source);
}

FlagDataPtr FlagData::MakeTemplateFlag(const std::string& text) {
    return std::make_shared<StrTemplateFlag>(text);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<int>(const std::string& scriptName) {
    return std::make_shared<IntLuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<float>(const std::string& scriptName) {
    return std::make_shared<FloatLuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<std::string>(const std::string& scriptName) {
    return std::make_shared<StrLuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<bool>(const std::string& scriptName) {
    return std::make_shared<BoolLuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<vec2>(const std::string& scriptName) {
    return std::make_shared<Vec2LuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<vec3>(const std::string& scriptName) {
    return std::make_shared<Vec3LuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<vec4>(const std::string& scriptName) {
    return std::make_shared<Vec4LuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromLua<quat>(const std::string& scriptName) {
    return std::make_shared<QuatLuaFlag>(scriptName);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<int>(const std::string& source) {
    return std::make_shared<IntScriptFlag>(source);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<float>(const std::string& source) {
    return std::make_shared<FloatScriptFlag>(source);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<std::string>(const std::string& source) {
    return std::make_shared<StrScriptFlag>(source);
}

template <>
FlagDataPtr FlagData::MakeFlagFromScript<bool>(const std::string& source) {
    return std::make_shared<BoolScriptFlag>(source);
}

std::string StrTemplateFlag::raw_string()
{
    return VulpineScript::expandTemplate(value, origin.get());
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

FlagData& FlagData::operator=(int v)
{
    invalidateHookCache();
    if(type != INT) {
        WARNING_MESSAGE("Can't assign int to non-int Flag");
        return *this;
    }

    if(isLua) {
        WARNING_MESSAGE("Can't assign int to Lua Flag");
        return *this;
    }

    if(isScript) {
        WARNING_MESSAGE("Can't assign int to script Flag");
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

    if(isLua) {
        WARNING_MESSAGE("Can't assign float to Lua Flag");
        return *this;
    }

    if(isScript) {
        WARNING_MESSAGE("Can't assign float to script Flag");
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

    if(isLua) {
        WARNING_MESSAGE("Can't assign string to Lua Flag");
        return *this;
    }

    if(isScript) {
        WARNING_MESSAGE("Can't assign string to script Flag");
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

    if(isLua) {
        WARNING_MESSAGE("Can't assign bool to Lua Flag");
        return *this;
    }

    if(isScript) {
        WARNING_MESSAGE("Can't assign bool to script Flag");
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
FlagData& FlagData::operator=<int>(const LuaNameWrapper& v)
{
    if(type != INT) {
        WARNING_MESSAGE("Can't assign Lua int to non-int Flag");
        return *this;
    }

    if(!isLua) {
        WARNING_MESSAGE("Can't assign Lua int to non-Lua Flag");
        return *this;
    }

    static_cast<IntLuaFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<float>(const LuaNameWrapper& v)
{
    if(type != FLOAT) {
        WARNING_MESSAGE("Can't assign Lua float to non-float Flag");
        return *this;
    }

    if(!isLua) {
        WARNING_MESSAGE("Can't assign Lua float to non-Lua Flag");
        return *this;
    }

    static_cast<FloatLuaFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<std::string>(const LuaNameWrapper& v)
{
    if(type != STRING) {
        WARNING_MESSAGE("Can't assign Lua string to non-string Flag");
        return *this;
    }

    if(!isLua) {
        WARNING_MESSAGE("Can't assign Lua string to non-Lua Flag");
        return *this;
    }

    static_cast<StrLuaFlag*>(this)->luaScriptName = v.scriptName;
    return *this;
}

template <>
FlagData& FlagData::operator=<bool>(const LuaNameWrapper& v)
{
    if(type != BOOL) {
        WARNING_MESSAGE("Can't assign Lua bool to non-bool Flag");
        return *this;
    }

    if(!isLua) {
        WARNING_MESSAGE("Can't assign Lua bool to non-Lua Flag");
        return *this;
    }

    static_cast<BoolLuaFlag*>(this)->luaScriptName = v.scriptName;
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
    if (isLua)
    {
        switch (type) {
            case INT:
                return FlagData::MakeFlagFromLua<int>(((LuaFlagBase*)this)->luaScriptName);
            case FLOAT:
                return FlagData::MakeFlagFromLua<float>(((LuaFlagBase*)this)->luaScriptName);
            case STRING:
                return FlagData::MakeFlagFromLua<std::string>(((LuaFlagBase*)this)->luaScriptName);
            case BOOL:
                return FlagData::MakeFlagFromLua<bool>(((LuaFlagBase*)this)->luaScriptName);
            case VEC2:
                return FlagData::MakeFlagFromLua<vec2>(((LuaFlagBase*)this)->luaScriptName);
            case VEC3:
                return FlagData::MakeFlagFromLua<vec3>(((LuaFlagBase*)this)->luaScriptName);
            case VEC4:
                return FlagData::MakeFlagFromLua<vec4>(((LuaFlagBase*)this)->luaScriptName);
            case QUAT:
                return FlagData::MakeFlagFromLua<quat>(((LuaFlagBase*)this)->luaScriptName);
            default:
                WARNING_MESSAGE("Unsupported flag type for cloning");
                return nullptr;
        }
    }
    else if (isScript)
    {
        ScriptOriginScope scope(static_cast<ScriptFlag*>(this)->origin);
        switch (type) {
            case INT:
                return FlagData::MakeFlagFromScript<int>(static_cast<ScriptFlag*>(this)->getSource());
            case FLOAT:
                return FlagData::MakeFlagFromScript<float>(static_cast<ScriptFlag*>(this)->getSource());
            case STRING:
                return FlagData::MakeFlagFromScript<std::string>(static_cast<ScriptFlag*>(this)->getSource());
            case BOOL:
                return FlagData::MakeFlagFromScript<bool>(static_cast<ScriptFlag*>(this)->getSource());
            default:
                return FlagData::MakeScriptFlag(type, static_cast<ScriptFlag*>(this)->getSource());
        }
    }
    else if (isTemplate)
    {
        ScriptOriginScope scope(static_cast<StrTemplateFlag*>(this)->origin);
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

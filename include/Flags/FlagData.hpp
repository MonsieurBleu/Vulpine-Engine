#pragma once

#include "Errors.hpp"

class Entity;
typedef std::shared_ptr<Entity> EntityRef;
const char* getEntityName(EntityRef ent);
EntityRef entityRef(Entity& ent);

struct LuaNameWrapper {
    std::string scriptName;
};

struct FlagHookList;

std::string floatToString(float f);
std::string floatToSaveString(float f);

struct FlagData : std::enable_shared_from_this<FlagData> {
    GENERATE_ENUM_FAST_REVERSE(Type,
        INT,
        FLOAT,
        STRING,
        BOOL,
        VEC2,
        VEC3,
        VEC4,
        QUAT,
        ENTITY,
        NONE);
    Type type;
    bool isLua = false;
    bool isScript = false;

    bool isTemplate = false;

    FlagData(Type t, bool lua = false, bool script = false, bool templateFlag = false)
        : type(t)
        , isLua(lua)
        , isScript(script)
        , isTemplate(templateFlag)
    {
    }
    FlagData()
        : type(NONE)
        , isLua(false)
        , isScript(false)
        , isTemplate(false) { };

    virtual ~FlagData() = default;

    static std::shared_ptr<FlagData> MakeFlag(int value);
    static std::shared_ptr<FlagData> MakeFlag(float value);
    static std::shared_ptr<FlagData> MakeFlag(const std::string& value);
    static std::shared_ptr<FlagData> MakeFlag(const char* value);
    static std::shared_ptr<FlagData> MakeFlag(bool value);
    static std::shared_ptr<FlagData> MakeFlag(const vec2& value);
    static std::shared_ptr<FlagData> MakeFlag(const vec3& value);
    static std::shared_ptr<FlagData> MakeFlag(const vec4& value);
    static std::shared_ptr<FlagData> MakeFlag(const quat& value);
    static std::shared_ptr<FlagData> MakeFlag(const EntityRef& value);
    static std::shared_ptr<FlagData> MakeFlag(Entity& value) { return MakeFlag(entityRef(value)); }
    static std::shared_ptr<FlagData> MakeScriptFlag(Type type, const std::string& source);

    static std::shared_ptr<FlagData> MakeTemplateFlag(const std::string& text);

    template <typename T>
    static std::shared_ptr<FlagData> MakeFlagFromLua(const std::string& scriptName);

    template <typename T>
    static std::shared_ptr<FlagData> MakeFlagFromScript(const std::string& source);

    FlagData& operator=(int v);
    FlagData& operator=(float v);
    FlagData& operator=(const std::string& v);
    FlagData& operator=(bool v);
    FlagData& operator=(const vec2& v);
    FlagData& operator=(const vec3& v);
    FlagData& operator=(const vec4& v);
    FlagData& operator=(const quat& v);
    FlagData& operator=(EntityRef v);
    FlagData& operator=(Entity& v) { return *this = entityRef(v); }
    template <typename T>
    FlagData& operator=(const LuaNameWrapper& v);

    bool isComputed() const { return isLua || isScript || isTemplate; }

    static void invalidateHookCache();

    std::atomic<FlagHookList*> hooks { nullptr };

    bool isHooked() const { return hooks.load(std::memory_order_relaxed) != nullptr; }

    int as_int() { return isHooked() ? hookedInt() : raw_int(); }
    float as_float() { return isHooked() ? hookedFloat() : raw_float(); }
    std::string as_string() { return isHooked() ? hookedString() : raw_string(); }
    bool as_bool() { return isHooked() ? hookedBool() : raw_bool(); }

    vec2 as_vec2();
    vec3 as_vec3();
    vec4 as_vec4();
    quat as_quat();
    EntityRef as_entity();

    static bool isVectorType(Type t) { return t >= VEC2 && t <= QUAT; }
    static bool isArenaType(Type t) { return t >= VEC3 && t <= ENTITY; }

    virtual int raw_int() = 0;
    virtual float raw_float() = 0;
    virtual std::string raw_string() = 0;
    virtual bool raw_bool() = 0;

    int hookedInt();
    float hookedFloat();
    std::string hookedString();
    bool hookedBool();

    std::string typeToString();
    typedef std::shared_ptr<FlagData> FlagDataPtr;

    static bool equals(const FlagDataPtr a, const FlagDataPtr b);
    static bool notEquals(const FlagDataPtr a, const FlagDataPtr b);
    static bool lessThan(const FlagDataPtr a, const FlagDataPtr b);
    static bool greaterThan(const FlagDataPtr a, const FlagDataPtr b);
    static bool lessThanOrEqual(const FlagDataPtr a, const FlagDataPtr b);
    static bool greaterThanOrEqual(const FlagDataPtr a, const FlagDataPtr b);
    static bool logicalAnd(const FlagDataPtr a, const FlagDataPtr b);
    static bool logicalOr(const FlagDataPtr a, const FlagDataPtr b);
    static bool logicalNot(const FlagDataPtr a);
    static FlagDataPtr add(const FlagDataPtr a, const FlagDataPtr b);
    static FlagDataPtr subtract(const FlagDataPtr a, const FlagDataPtr b);
    static FlagDataPtr multiply(const FlagDataPtr a, const FlagDataPtr b);
    static FlagDataPtr divide(const FlagDataPtr a, const FlagDataPtr b);

    FlagDataPtr clone();

    operator struct Flag();
};
typedef std::shared_ptr<FlagData> FlagDataPtr;

struct LuaFlagBase : FlagData {
    std::string luaScriptName;
    // uint64_t lastUpdate = (uint64_t)(-1); // Force update on first get
    LuaFlagBase(Type t, const std::string& scriptName)
        : FlagData(t, true, false)
        , luaScriptName(scriptName)
    {
    }
};

template <typename T>
struct LuaFlag : LuaFlagBase {
    // T lastValue;

    LuaFlag(Type t, const std::string& scriptName)
        : LuaFlagBase(t, scriptName)
    {
    }
    // T get(T defaultValue)
    T get()
    {
        // if (lastUpdate == globals.appTime.getUpdateCounter())
        //     return lastValue;

        // lastUpdate = globals.appTime.getUpdateCounter();

        if (Loader<ScriptInstance>::loadingInfos.find(luaScriptName) != Loader<ScriptInstance>::loadingInfos.end()) {
            std::optional<T> r = Loader<ScriptInstance>::get(luaScriptName).template runAndReturn<T>();
            if (r.has_value()) {
                // lastValue = r.value();
                // return lastValue;
                return r.value();
            }
        }
        // lastValue = defaultValue;
        // return lastValue;
        return T();
    }
};

template <typename T>
class FlagValue {
    T v;

public:
    FlagValue(const T& value) : v(value) {}
    FlagValue(const FlagValue&) = delete;
    FlagValue& operator=(const FlagValue& other) { return *this = other.v; }
    FlagValue& operator=(const T& value)
    {
        v = value;
        FlagData::invalidateHookCache();
        return *this;
    }
    void set(const T& value) { *this = value; }
    const T& get() const { return v; }
    operator const T&() const { return v; }
    const T* operator->() const { return &v; }
};

struct IntFlag : FlagData {
    FlagValue<int> value;

    IntFlag(int v)
        : FlagData(INT)
        , value(v)
    {
    }

    int raw_int() override { return value; }

    float raw_float() override { return static_cast<float>(value); }

    std::string raw_string() override { return std::to_string(value); }

    bool raw_bool() override { return value != 0; }
};

struct IntLuaFlag : LuaFlag<int> {
    IntLuaFlag(const std::string& scriptName)
        : LuaFlag(INT, scriptName)
    {
    }

    int raw_int() override { return get(); }
    float raw_float() override { return static_cast<float>(raw_int()); }
    std::string raw_string() override { return std::to_string(raw_int()); }
    bool raw_bool() override { return raw_int() != 0; }
};

struct FloatFlag : FlagData {
    FlagValue<float> value;

    FloatFlag(float v)
        : FlagData(FLOAT)
        , value(v)
    {
    }

    int raw_int() override { return static_cast<int>(value); }
    float raw_float() override { return value; }
    std::string raw_string() override { return floatToString(value); }
    bool raw_bool() override { return value != 0.0f; }
};

struct FloatLuaFlag : LuaFlag<float> {
    FloatLuaFlag(const std::string& scriptName)
        : LuaFlag(FLOAT, scriptName)
    {
    }

    float raw_float() override { return get(); }
    int raw_int() override { return static_cast<int>(raw_float()); }
    std::string raw_string() override { return floatToString(raw_float()); }
    bool raw_bool() override { return raw_float() != 0.0f; }
};

struct StrFlag : FlagData {
    FlagValue<std::string> value;

    StrFlag(const std::string& v)
        : FlagData(STRING)
        , value(v)
    {
    }

    int raw_int() override
    {
        try {
            return std::stoi(value);
        } catch (...) {
            WARNING_MESSAGE("Failed to convert string to int: ", value.get());
            return 0;
        }
    }

    float raw_float() override
    {
        try {
            return std::stof(value);
        } catch (...) {
            WARNING_MESSAGE("Failed to convert string to float: ", value.get());
            return 0.0f;
        }
    }

    std::string raw_string() override { return value; }

    bool raw_bool() override
    {
        WARNING_MESSAGE("Converting string to bool, this is probably not what you want, returning true if not empty");
        return !value->empty();
    }
};

struct StrTemplateFlag : StrFlag {
    StrTemplateFlag(const std::string& text)
        : StrFlag(text)
        , origin(loadingOrigin())
    {
        isTemplate = true;
    }

    ScriptOriginPtr origin;

    std::string raw_string() override;
    int raw_int() override;
    float raw_float() override;
    bool raw_bool() override { return !raw_string().empty(); }
};

struct StrLuaFlag : LuaFlag<std::string> {
    StrLuaFlag(const std::string& scriptName)
        : LuaFlag(STRING, scriptName)
    {
    }

    std::string raw_string() override { return get(); }

    int raw_int() override
    {
        try {
            return std::stoi(raw_string());
        } catch (...) {
            WARNING_MESSAGE("Failed to convert string to int: " + raw_string());
            return 0;
        }
    }

    float raw_float() override
    {
        try {
            return std::stof(raw_string());
        } catch (...) {
            WARNING_MESSAGE("Failed to convert string to float: " + raw_string());
            return 0.0f;
        }
    }

    bool raw_bool() override { return !raw_string().empty(); }
};

struct BoolFlag : FlagData {
    FlagValue<bool> value;

    BoolFlag(bool v)
        : FlagData(BOOL)
        , value(v)
    {
    }

    int raw_int() override { return value ? 1 : 0; }
    float raw_float() override { return value ? 1.0f : 0.0f; }
    std::string raw_string() override { return value ? "true" : "false"; }
    bool raw_bool() override { return value; }
};

struct BoolLuaFlag : LuaFlag<bool> {
    std::string luaScriptName;

    BoolLuaFlag(const std::string& scriptName)
        : LuaFlag(BOOL, scriptName)
    {
    }

    bool raw_bool() override { return get(); }
    int raw_int() override { return raw_bool() ? 1 : 0; }
    float raw_float() override { return raw_bool() ? 1.0f : 0.0f; }
    std::string raw_string() override { return raw_bool() ? "true" : "false"; }
};

std::string formatVector(const float* components, int count);
bool parseVector(std::string_view text, float* components, int count);

template <typename T, FlagData::Type TYPE>
struct VectorFlag : FlagData {
    FlagValue<T> value;

    VectorFlag(const T& v)
        : FlagData(TYPE)
        , value(v)
    {
    }

    int raw_int() override { return 0; }
    float raw_float() override { return 0.0f; }
    std::string raw_string() override
    {
        if constexpr (TYPE == QUAT) {
            float c[4] = { value->w, value->x, value->y, value->z };
            return formatVector(c, 4);
        } else
            return formatVector(&value.get()[0], (int)T::length());
    }
    bool raw_bool() override { return false; }
};

typedef VectorFlag<vec2, FlagData::VEC2> Vec2Flag;
typedef VectorFlag<vec3, FlagData::VEC3> Vec3Flag;
typedef VectorFlag<vec4, FlagData::VEC4> Vec4Flag;
typedef VectorFlag<quat, FlagData::QUAT> QuatFlag;

template <typename T, FlagData::Type TYPE>
struct VectorLuaFlag : LuaFlag<T> {
    VectorLuaFlag(const std::string& scriptName)
        : LuaFlag<T>(TYPE, scriptName)
    {
    }

    int raw_int() override { return 0; }
    float raw_float() override { return 0.0f; }
    std::string raw_string() override
    {
        T value = this->get();
        if constexpr (TYPE == FlagData::QUAT) {
            float c[4] = { value.w, value.x, value.y, value.z };
            return formatVector(c, 4);
        } else
            return formatVector(&value[0], (int)T::length());
    }
    bool raw_bool() override { return false; }
};

typedef VectorLuaFlag<vec2, FlagData::VEC2> Vec2LuaFlag;
typedef VectorLuaFlag<vec3, FlagData::VEC3> Vec3LuaFlag;
typedef VectorLuaFlag<vec4, FlagData::VEC4> Vec4LuaFlag;
typedef VectorLuaFlag<quat, FlagData::QUAT> QuatLuaFlag;

struct EntityFlag : FlagData {
    EntityFlag(EntityRef v);
    EntityFlag(Entity& v) : EntityFlag(entityRef(v)) {}
    ~EntityFlag() override;

    EntityRef get();
    const EntityRef* borrow();
    void set(EntityRef v);
    void set(Entity& v) { set(entityRef(v)); }

    int raw_int() override { return 0; }
    float raw_float() override { return 0.0f; }
    std::string raw_string() override { return get() ? "entity" : "null"; }
    bool raw_bool() override { return get() != nullptr; }

private:
    std::atomic<EntityRef*> node { nullptr };
};

struct Flag {
    FlagDataPtr flag;
    Flag()
        : flag(nullptr)
    {
    }
    Flag(FlagDataPtr f)
        : flag(f)
    {
    }

    FlagHookList* hooks = nullptr;

    Flag(const Flag& other) = default;

    Flag& operator=(const Flag& other);

    Flag& operator=(FlagDataPtr data)
    {
        setData(std::move(data));
        return *this;
    }

    void setData(FlagDataPtr data)
    {
        flag = std::move(data);
        FlagData::invalidateHookCache();
        if (flag && hooks)
            flag->hooks.store(hooks, std::memory_order_relaxed);
    }

    Flag& operator=(int v)
    {
        if (flag) {
            if (flag->type == FlagData::Type::INT) {
                *flag = v;
                return *this;
            }
        }
        setData(FlagData::MakeFlag(v));
        return *this;
    }

    Flag& operator=(float v)
    {
        if (flag) {
            if (flag->type == FlagData::Type::FLOAT) {
                *flag = v;
                return *this;
            }
        }
        setData(FlagData::MakeFlag(v));
        return *this;
    }

    Flag& operator=(const std::string& v)
    {
        if (flag) {
            if (flag->type == FlagData::Type::STRING) {
                *flag = v;
                return *this;
            }
        }
        setData(FlagData::MakeFlag(v));
        return *this;
    }

    Flag& operator=(const char* v)
    {
        if (flag) {
            if (flag->type == FlagData::Type::STRING) {
                *flag = std::string(v);
                return *this;
            }
        }
        setData(FlagData::MakeFlag(std::string(v)));
        return *this;
    }

    Flag& operator=(bool v)
    {
        if (flag) {
            if (flag->type == FlagData::Type::BOOL) {
                *flag = v;
                return *this;
            }
        }
        setData(FlagData::MakeFlag(v));
        return *this;
    }

    Flag& operator=(const vec2& v) { return assignValue(FlagData::VEC2, v); }
    Flag& operator=(const vec3& v) { return assignValue(FlagData::VEC3, v); }
    Flag& operator=(const vec4& v) { return assignValue(FlagData::VEC4, v); }
    Flag& operator=(const quat& v) { return assignValue(FlagData::QUAT, v); }
    Flag& operator=(Entity& v) { return *this = entityRef(v); }
    Flag& operator=(EntityRef v)
    {
        if (flag && flag->type == FlagData::ENTITY) {
            *flag = std::move(v);
            return *this;
        }
        setData(FlagData::MakeFlag(v));
        return *this;
    }

    template <typename T>
    Flag& operator=(const LuaNameWrapper& v);

    FlagData& operator*() const
    {
        return flag ? *flag : *missing();
    }

    FlagData* operator->() const
    {
        return flag ? flag.get() : missing();
    }

    bool exists() const { return flag != nullptr; }

    operator bool() const
    {
        return flag != nullptr && flag->as_bool();
    }

    operator int() const
    {
        return flag ? flag->as_int() : 0;
    }

    operator float() const
    {
        return flag ? flag->as_float() : 0.0f;
    }

    operator std::string() const
    {
        return flag ? flag->as_string() : "";
    }

private:
    FlagData* missing() const;

    template <typename T>
    Flag& assignValue(FlagData::Type type, const T& v)
    {
        if (flag && flag->type == type) {
            *flag = v;
            return *this;
        }
        setData(FlagData::MakeFlag(v));
        return *this;
    }
};

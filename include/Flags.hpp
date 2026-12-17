#pragma once

constexpr const char* FLAGS_LANGUAGE_VERSION = "1.0";

#include "AssetManager.hpp"
#include "Globals.hpp"
#include "MappedEnum.hpp"
#include "Scripting/ScriptInstance.hpp"
#include "Utils.hpp"
#include <functional>
#include <initializer_list>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <nlohmann/json_fwd.hpp>

#include <User/StructureBinding.hpp>

class Entity;
typedef std::shared_ptr<Entity> EntityRef;
const char* getEntityName(EntityRef ent);
EntityRef entityRef(Entity& ent);

std::string expandFileSymbol(std::string_view expression, const std::string& stem);
std::string expandFileSymbolInName(std::string_view name, const std::string& stem);
std::string expandFileSymbolInTemplate(std::string_view text, const std::string& stem);

struct LogicOrigin {
    std::string file;
    int line = 1;
};
using LogicOriginPtr = std::shared_ptr<const LogicOrigin>;

LogicOriginPtr& loadingOrigin();

struct LogicOriginScope {
    LogicOriginPtr previous;
    LogicOriginScope(LogicOriginPtr origin) : previous(std::move(loadingOrigin())) { loadingOrigin() = std::move(origin); }
    ~LogicOriginScope() { loadingOrigin() = std::move(previous); }
    LogicOriginScope(const LogicOriginScope&) = delete;
    LogicOriginScope& operator=(const LogicOriginScope&) = delete;
};

extern thread_local
    struct ErrorInfos
    // #elif defined(__GNUC__)
    // thread_local static struct ErrorInfos
    // #endif
    {
        bool success;
        enum class ErrorType {
            NONE,
            UNKNOWN_FLAG,
            UNSUPPORTED_OPERATION,
            SYNTAX_ERROR,
            UNMATCHED_PARENS,
            UNMATCHED_BRACES,
            UNKNOWN_FUNCTION,
            FUNCTION_CALL_FAILED,
            INVALID_ARGUMENTS,
            MALFORMED_IF_STATEMENT,
            FUNCTION_CALL_ERROR_COUNT,
            FUNCTION_CALL_ERROR_TYPE,
            INVALID_ASSIGNMENT,
            RECURSION_LIMIT,
            UNKNOWN_ACCESS,
            AMBIGUOUS_CALL
        } errorType;

        std::string* fileName;
        const LogicOrigin* origin;

        const char* LineContent;
        int lineNumber;
        size_t column_start;
        size_t column_end;
        std::string* messageExtra;

        std::string messageStorage;

        static inline thread_local int silenced = 0;

        ErrorInfos() : success(true), errorType(ErrorType::NONE), lineNumber(-1), column_start(0), column_end(0) {clear();}

        ErrorInfos(const ErrorInfos& other) { *this = other; }
        ErrorInfos& operator=(const ErrorInfos& other)
        {
            if (this == &other)
                return *this;
            success = other.success;
            errorType = other.errorType;
            fileName = other.fileName;
            origin = other.origin;
            LineContent = other.LineContent;
            lineNumber = other.lineNumber;
            column_start = other.column_start;
            column_end = other.column_end;
            messageStorage = other.messageStorage;

            messageExtra = (other.messageExtra == &other.messageStorage) ? &messageStorage : other.messageExtra;
            return *this;
        }

        void setMessage(std::string message)
        {
            messageStorage = std::move(message);
            messageExtra = &messageStorage;
        }

        void clear();
        void printError() const;
        std::string location(int line) const;
    }
vError
;

struct ErrorContextScope {
    bool success;
    ErrorInfos::ErrorType errorType;
    std::string* fileName;
    const LogicOrigin* origin;
    const char* lineContent;
    int lineNumber;
    size_t columnStart;
    size_t columnEnd;
    std::string* messageExtra;
    void* lazyScope;

    ErrorContextScope(const char* content, std::string* fileName = nullptr, const LogicOrigin* origin = nullptr);
    ~ErrorContextScope();
    ErrorContextScope(const ErrorContextScope&) = delete;
    ErrorContextScope& operator=(const ErrorContextScope&) = delete;
};

void prepareErrorContext();

struct ScriptNameWrapper {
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
    bool isScripted = false;
    bool isLogicBlock = false;

    bool isTemplate = false;

    FlagData(Type t, bool scripted = false, bool logicBlock = false, bool templateFlag = false)
        : type(t)
        , isScripted(scripted)
        , isLogicBlock(logicBlock)
        , isTemplate(templateFlag)
    {
    }
    FlagData()
        : type(NONE)
        , isScripted(false)
        , isLogicBlock(false)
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
    static std::shared_ptr<FlagData> MakeLogicFlag(Type type, const std::string& logicBlock);

    static std::shared_ptr<FlagData> MakeTemplateFlag(const std::string& text);

    template <typename T>
    static std::shared_ptr<FlagData> MakeFlagFromScript(const std::string& scriptName);

    template <typename T>
    static std::shared_ptr<FlagData> MakeFlagFromLogicBlock(const std::string& logicBlock);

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
    FlagData& operator=(const ScriptNameWrapper& v);

    bool isComputed() const { return isScripted || isLogicBlock || isTemplate; }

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

struct ScriptFlagBase : FlagData {
    std::string luaScriptName;
    // uint64_t lastUpdate = (uint64_t)(-1); // Force update on first get
    ScriptFlagBase(Type t, const std::string& scriptName)
        : FlagData(t, true, false)
        , luaScriptName(scriptName)
    {
    }
};

template <typename T>
struct ScriptFlag : ScriptFlagBase {
    // T lastValue;

    ScriptFlag(Type t, const std::string& scriptName)
        : ScriptFlagBase(t, scriptName)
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

struct IntScriptFlag : ScriptFlag<int> {
    IntScriptFlag(const std::string& scriptName)
        : ScriptFlag(INT, scriptName)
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

struct FloatScriptFlag : ScriptFlag<float> {
    FloatScriptFlag(const std::string& scriptName)
        : ScriptFlag(FLOAT, scriptName)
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

    LogicOriginPtr origin;

    std::string raw_string() override;
    int raw_int() override;
    float raw_float() override;
    bool raw_bool() override { return !raw_string().empty(); }
};

struct StrScriptFlag : ScriptFlag<std::string> {
    StrScriptFlag(const std::string& scriptName)
        : ScriptFlag(STRING, scriptName)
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

struct BoolScriptFlag : ScriptFlag<bool> {
    std::string luaScriptName;

    BoolScriptFlag(const std::string& scriptName)
        : ScriptFlag(BOOL, scriptName)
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
struct VectorScriptFlag : ScriptFlag<T> {
    VectorScriptFlag(const std::string& scriptName)
        : ScriptFlag<T>(TYPE, scriptName)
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

typedef VectorScriptFlag<vec2, FlagData::VEC2> Vec2ScriptFlag;
typedef VectorScriptFlag<vec3, FlagData::VEC3> Vec3ScriptFlag;
typedef VectorScriptFlag<vec4, FlagData::VEC4> Vec4ScriptFlag;
typedef VectorScriptFlag<quat, FlagData::QUAT> QuatScriptFlag;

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
    Flag& operator=(const ScriptNameWrapper& v);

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

struct HookPriority {
    static constexpr int Base = -100;
    static constexpr int VeryHigh = Base;
    static constexpr int Additive = 0;
    static constexpr int High = Additive;
    static constexpr int Multiplicative = 100;
    static constexpr int Low = Multiplicative;
    static constexpr int Override = 200;
    static constexpr int VeryLow = Override;
    static constexpr int Default = High;

    static bool parse(std::string_view text, int& out);
    static std::string name(int priority);
};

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
    void setFlagFromLogicBlock(const std::string& flag, const std::string& logicBlock)
    {
        flags[flag] = FlagData::MakeFlagFromLogicBlock<T>(logicBlock);
    }

    void setTemplateFlag(const std::string& flag, const std::string& text)
    {
        flags[flag] = FlagData::MakeTemplateFlag(text);
    }

    template <typename T>
    void setFlagFromScript(const std::string& flag, const std::string& scriptName)
    {
        flags[flag] = FlagData::MakeFlagFromScript<T>(scriptName);
    }

    template <typename T>
    void setFlag(const std::string& flag, const ScriptNameWrapper& value)
    {
        flags[flag] = FlagData::MakeFlagFromScript<T>(value.scriptName);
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
            if (!pair.second->isScripted)
                result.push_back(pair);
        }
        return result;
    }

    std::vector<std::pair<std::string, Flag>> getAllScriptedFlags() const
    {
        std::vector<std::pair<std::string, Flag>> result;
        for (const auto& pair : flags) {
            if (pair.second->isScripted)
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

struct LogicFlag;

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

class LogicBlock {
public:
    struct Value {
        struct SharedString {
            std::atomic<int> refs;
            std::string text;
            SharedString(const std::string& t) : refs(1), text(t) {}
            SharedString(std::string&& t) : refs(1), text(std::move(t)) {}
        };

        FlagData::Type type = FlagData::NONE;
        union {
            int i;
            float f;
            bool b;
            SharedString* str;
            vec2 v2;
            const vec3* v3;
            const vec4* v4;
            const quat* q;
            const EntityRef* e;
            uint64_t raw;
        };

        Value() : raw(0) {}
        Value(int v) : type(FlagData::INT), raw(0) { i = v; }
        Value(float v) : type(FlagData::FLOAT), raw(0) { f = v; }
        Value(bool v) : type(FlagData::BOOL), raw(0) { b = v; }
        Value(const std::string& v) : type(FlagData::STRING), raw(0)
        {
            if (!v.empty())
                str = new SharedString(v);
        }
        Value(std::string&& v) : type(FlagData::STRING), raw(0)
        {
            if (!v.empty())
                str = new SharedString(std::move(v));
        }
        Value(const char* v) : Value(std::string(v)) {}
        Value(const vec2& v) : type(FlagData::VEC2), raw(0) { v2 = v; }
        Value(const vec3& v);
        Value(const vec4& v);
        Value(const quat& v);
        Value(EntityRef v);
        Value(Entity& v) : Value(entityRef(v)) {}

        static Value borrow(const vec3* v) { Value r; r.type = FlagData::VEC3; r.v3 = v; return r; }
        static Value borrow(const vec4* v) { Value r; r.type = FlagData::VEC4; r.v4 = v; return r; }
        static Value borrow(const quat* v) { Value r; r.type = FlagData::QUAT; r.q = v; return r; }
        static Value borrow(const EntityRef* v) { Value r; r.type = FlagData::ENTITY; r.e = v && *v ? v : nullptr; return r; }
        static Value nullEntity() { Value r; r.type = FlagData::ENTITY; return r; }

        Value(const Value& other) : type(other.type), raw(other.raw)
        {
            if (type == FlagData::STRING && str)
                str->refs.fetch_add(1, std::memory_order_relaxed);
        }

        Value(Value&& other) noexcept : type(other.type), raw(other.raw)
        {
            other.type = FlagData::NONE;
            other.raw = 0;
        }

        Value& operator=(const Value& other)
        {
            if (other.type == FlagData::STRING && other.str)
                other.str->refs.fetch_add(1, std::memory_order_relaxed);
            release();
            type = other.type;
            raw = other.raw;
            return *this;
        }

        Value& operator=(Value&& other) noexcept
        {
            if (this != &other) {
                release();
                type = other.type;
                raw = other.raw;
                other.type = FlagData::NONE;
                other.raw = 0;
            }
            return *this;
        }

        ~Value() { release(); }

        bool isNumeric() const { return type == FlagData::INT || type == FlagData::FLOAT; }
        const std::string& text() const
        {
            static const std::string empty;
            return str ? str->text : empty;
        }

        int asInt() const
        {
            switch (type) {
                case FlagData::INT: return i;
                case FlagData::FLOAT: return static_cast<int>(f);
                case FlagData::BOOL: return b ? 1 : 0;
                default: return stringToInt();
            }
        }

        float asFloat() const
        {
            switch (type) {
                case FlagData::INT: return static_cast<float>(i);
                case FlagData::FLOAT: return f;
                case FlagData::BOOL: return b ? 1.0f : 0.0f;
                default: return stringToFloat();
            }
        }

        bool asBool() const
        {
            if (type == FlagData::BOOL) return b;
            if (type == FlagData::INT) return i != 0;
            if (type == FlagData::FLOAT) return f != 0.0f;
            if (type == FlagData::STRING) return str != nullptr;
            if (type == FlagData::ENTITY) return e != nullptr;
            return false;
        }

        bool isVector() const { return FlagData::isVectorType(type); }
        vec2 asVec2() const { return type == FlagData::VEC2 ? v2 : vec2(toVector(FlagData::VEC2)); }
        vec3 asVec3() const { return type == FlagData::VEC3 ? *v3 : vec3(toVector(FlagData::VEC3)); }
        vec4 asVec4() const { return type == FlagData::VEC4 ? *v4 : toVector(FlagData::VEC4); }
        quat asQuat() const;
        Entity* entity() const { return type == FlagData::ENTITY && e ? e->get() : nullptr; }
        EntityRef asEntity() const;

        std::string asString() const;

        Value convertTo(FlagData::Type target) const;
        FlagDataPtr toFlag() const;

        static Value fromFlag(FlagData& flag);
        static Value defaultFor(FlagData::Type type);

    private:
        void release()
        {
            if (type == FlagData::STRING && str)
                releaseString();
        }

        void releaseString();

        int stringToInt() const;
        float stringToFloat() const;
        vec4 toVector(FlagData::Type target) const;
    };

    static_assert(sizeof(Value) == 16, "LogicBlock::Value must stay 16 bytes");

    struct OwnedValue {
        FlagData::Type type = FlagData::NONE;
        union {
            int i;
            float f;
            bool b;
            vec2 v2;
            vec3 v3;
            vec4 v4;
            quat q;
        };
        std::string text;
        EntityRef entity;

        OwnedValue() : v4(0.0f) {}
        OwnedValue(const Value& value);

        Value view() const;

        int asInt() const { return view().asInt(); }
        float asFloat() const { return view().asFloat(); }
        bool asBool() const { return view().asBool(); }
        std::string asString() const { return type == FlagData::STRING ? text : view().asString(); }
        vec2 asVec2() const { return view().asVec2(); }
        vec3 asVec3() const { return view().asVec3(); }
        vec4 asVec4() const { return view().asVec4(); }
        quat asQuat() const { return view().asQuat(); }
        EntityRef asEntity() const { return type == FlagData::ENTITY ? entity : EntityRef(); }
        FlagDataPtr toFlag() const;
    };

    class Arguments {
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

    class Function {
    private:
        std::string name;
        std::vector<FlagData::Type> expectedArgTypes;
        FlagData::Type expectedReturnType = FlagData::Type::NONE;

        bool typeChecked = false;
        bool overloaded = false;

        friend class LogicBlock;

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

    static constexpr int MAX_TEMPLATE_DEPTH = 8;
    static constexpr size_t INLINE_ARGUMENTS = 4;
    static constexpr int MAX_LOGIC_FLAG_DEPTH = 64;

    struct ContextKey {
        const std::string* name = nullptr;
        bool operator==(const ContextKey&) const = default;
    };
    static ContextKey contextKey(std::string_view name);
    static ContextKey ectxKey();

    class ContextScope {
    public:
        struct Entry {
            EntityRef ref;
            Entry(EntityRef r) : ref(std::move(r)) {}
            Entry(Entity& e) : ref(entityRef(e)) {}
        };

        explicit ContextScope(EntityRef ectx);
        explicit ContextScope(Entity& ectx) : ContextScope(entityRef(ectx)) {}
        ContextScope(std::initializer_list<std::pair<ContextKey, Entry>> entries);
        ContextScope(std::initializer_list<std::pair<std::string_view, Entry>> entries);
        ContextScope(const std::unordered_map<std::string, EntityRef>& entries);
        ~ContextScope();
        ContextScope(const ContextScope&) = delete;
        ContextScope& operator=(const ContextScope&) = delete;

    private:
        static constexpr size_t INLINE_REFS = 4;
        EntityRef inlineRefs[INLINE_REFS];
        std::unique_ptr<EntityRef[]> heapRefs;
        size_t count = 0;
        EntityRef* reserve(size_t n);
        void push(ContextKey key, EntityRef* ref);
    };

    static void invalidateFlagReferences();

    class Expression;

    struct Assignment {
        std::string flagName;
        std::string expression;
        std::string condition;
        std::string source;
        std::shared_ptr<const Expression> compiledExpression;
        std::shared_ptr<const Expression> compiledCondition;

        static std::optional<Assignment> parse(std::string_view text, std::string* fileName = nullptr);

        bool execute(std::string* fileName = nullptr) const;
    };

private:

    static inline std::unordered_map<std::string, std::vector<Function>> functions;

    static inline thread_local int templateDepth = 0;
    static inline std::atomic<uint32_t> flagGeneration { 1 };
    static inline std::atomic<uint32_t> functionGeneration { 1 };

    struct OperationNode : std::enable_shared_from_this<OperationNode> {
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

    typedef std::shared_ptr<OperationNode> OperationNodePtr;

    struct FlagValueNode : OperationNode {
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

    struct FlagRefNode : OperationNode {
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

    struct TildeNode : OperationNode {
        size_t column;

        TildeNode(size_t start)
            : column(start)
        {
            nodeType = VALUE;
            expectedChildren = 0;
        }

        Value evaluate() const override;
    };

    struct ContextRefNode : OperationNode {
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

    struct ContextNode : OperationNode {
        std::vector<const std::string*> keys;
        std::vector<std::pair<uint32_t, uint32_t>> columns;

        ContextNode()
        {
            nodeType = CONTEXT;
        }

        Value evaluate() const override;
    };

    struct FunctionNode : OperationNode {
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

    struct NotOperatorNode : OperationNode {
        NotOperatorNode()
        {
            nodeType = LOGICAL_NOT;
            expectedChildren = 1;
        }

        Value evaluate() const override;
    };

    struct AdditionOperatorNode : OperationNode {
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

    struct MultiplicationOperatorNode : OperationNode {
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

    struct ComparisonOperatorNode : OperationNode {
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

    struct EqualityOperatorNode : OperationNode {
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

    struct LogicalAndOperatorNode : OperationNode {
        LogicalAndOperatorNode()
        {
            nodeType = LOGICAL_AND;
            expectedChildren = 2;
        }

        Value evaluate() const override;
    };

    struct LogicalOrOperatorNode : OperationNode {
        LogicalOrOperatorNode()
        {
            nodeType = LOGICAL_OR;
            expectedChildren = 2;
        }

        Value evaluate() const override;
    };

    struct FallbackNode : OperationNode {
        FallbackNode()
        {
            nodeType = FALLBACK;
            expectedChildren = 2;
        }

        Value evaluate() const override;
    };

    struct ConditionalNode : OperationNode {
        ConditionalNode()
        {
            nodeType = CONDITIONAL;
            expectedChildren = 3;
        }

        Value evaluate() const override;
    };

    struct AccessNode : OperationNode {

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

    class Token {
    public:
        GENERATE_ENUM_FAST_REVERSE(TokenType,
            FLAG,
            FUNCTION,
            PARENS_OPEN,
            PARENS_CLOSE,
            LOGICAL_AND,
            LOGICAL_OR,
            NOT,
            ADD,
            SUBTRACT,
            MULTIPLY,
            DIVIDE,
            EQUALS,
            NOT_EQUALS,
            LESS_THAN,
            GREATER_THAN,
            LESS_THAN_OR_EQUAL,
            GREATER_THAN_OR_EQUAL,
            IF,
            THEN,
            ELSE,
            ACCESS_MEMBER,
            CONTEXT,
            FALLBACK
        );

        TokenType type;

        std::string value;

        Token(TokenType t, const std::string& v)
            : type(t)
            , value(v)
        { }

        OperationNodePtr toOperationNode(size_t column) const;
    };

    struct Parser;

    static OperationNodePtr compileTree(std::string_view expression);
    static OperationNodePtr foldConstants(const OperationNodePtr& node);
    static OperationNodePtr buildOperationTree(const std::vector<Token>& tokens, const std::vector<std::pair<int, int>> &tokenPositions);
    static bool tokenize(std::string_view str, std::vector<Token> &tokens, std::vector<std::pair<int, int>> &tokenPositions);

    static FlagDataPtr resolveFlag(const std::string& name);

    static void expandInto(std::string_view text, std::string& out);

public:

    class LogicBytecode {
    public:
        enum Opcode : u8
        {
            RETURN             = 0x01,

            LOAD_CONST         = 0x02,
            LOAD_FLAG          = 0x03,
            LOAD_FLAG_SILENT   = 0x04,

            ADD                = 0x05,
            SUB                = 0x06,
            MUL                = 0x07,
            DIV                = 0x08,
            NEGATE             = 0x09,

            EQ                 = 0x0a,
            NE                 = 0x0b,
            LT                 = 0x0c,
            LE                 = 0x0d,
            GT                 = 0x0e,
            GE                 = 0x0f,

            NOT                = 0x10,

            JUMP               = 0x11,
            JUMP_IF_FALSE      = 0x13,
            JUMP_IF_FALSE_KEEP = 0x12,
            JUMP_IF_TRUE_KEEP  = 0x14,

            CALL               = 0x15,

            TO_BOOL            = 0x16,

            ADD_CONST          = 0x17,
            SUB_CONST          = 0x18,
            MUL_CONST          = 0x19,
            DIV_CONST          = 0x1a,
            EQ_CONST           = 0x1b,
            NE_CONST           = 0x1c,
            LT_CONST           = 0x1d,
            LE_CONST           = 0x1e,
            GT_CONST           = 0x1f,
            GE_CONST           = 0x20,

            LOAD_TILDE         = 0x21,

            LOAD_CONTEXT       = 0x22,
            CONTEXT_PUSH       = 0x23,
            CONTEXT_POP        = 0x24,
            ACCESS             = 0x25,
            TRY                = 0x26,
            CATCH              = 0x27,
        };

        bool build(const OperationNodePtr& root);
        Value evaluate() const;
        bool isBuilt() const { return !program.empty(); }

        struct NativeOperand {
            enum Kind : u8 { TILDE, CONSTANT, FLAG } kind = TILDE;
            u16 index = 0;
        };

        struct NativeHook {
            Opcode op = RETURN;
            NativeOperand lhs, rhs;
        };

        bool matchNativeHook(NativeHook& out) const;
        bool evaluateNativeHook(const NativeHook& hook, const Value& tilde, Value& out) const;

    private:
        struct FlagEntry {
            std::string name;
            mutable std::atomic<Flag*> slot { nullptr };
            mutable std::atomic<uint32_t> generation { 0 };

            FlagEntry(std::string n) : name(std::move(n)) {}
            FlagEntry(const FlagEntry& other) : name(other.name) {}
        };

        struct FunctionEntry {
            std::string name;
            size_t argumentCount;
            std::vector<std::pair<int, int>> argumentOffsets;
            mutable std::atomic<const Function*> slot { nullptr };
            mutable std::atomic<uint32_t> generation { 0 };

            FunctionEntry(std::string n, size_t count, std::vector<std::pair<int, int>> offsets)
                : name(std::move(n)), argumentCount(count), argumentOffsets(std::move(offsets)) {}
            FunctionEntry(const FunctionEntry& other)
                : name(other.name), argumentCount(other.argumentCount), argumentOffsets(other.argumentOffsets) {}
        };

        typedef u16 arg_t;
        typedef u8 count_t;

        struct Instruction {
            Opcode op;
            count_t count;
            arg_t arg;
        };

        static constexpr size_t DEFAULT_STACK_SIZE = 32;
        static constexpr size_t DEFAULT_PROGRAM_ALLOC_SIZE = 512;

        struct Stack
        {
            alignas(Value) unsigned char inlineStorage[DEFAULT_STACK_SIZE * sizeof(Value)];
            std::unique_ptr<Value[]> heap;
            size_t size = 0;
            Value* data = nullptr;

            Stack(size_t depth)
                : size(depth)
            {
                if (depth > DEFAULT_STACK_SIZE) {
                    heap = std::make_unique<Value[]>(depth);
                    data = heap.get();
                    return;
                }
                data = reinterpret_cast<Value*>(inlineStorage);
                for (size_t i = 0; i < depth; i++)
                    new (data + i) Value();
            }

            ~Stack()
            {
                if (!heap)
                    for (size_t i = 0; i < size; i++)
                        data[i].~Value();
            }

            Stack(const Stack&) = delete;
            Stack& operator=(const Stack&) = delete;
        };

        struct Builder;

        size_t maxDepth = 0;
        bool lone = false;

        std::vector<Instruction> program;
        std::vector<std::pair<uint32_t, uint32_t>> columns;
        std::vector<Value> constants;
        std::vector<FlagEntry> flagTable;
        std::vector<FunctionEntry> functionTable;
        std::vector<const std::string*> contextKeys;
        std::vector<std::pair<uint32_t, uint32_t>> contextColumns;
        std::vector<std::shared_ptr<const AccessNode>> accessTable;

        FlagData* cachedFlag(const FlagEntry& entry) const;
        Value readFlag(size_t pc, bool silent) const { return readFlag(pc, silent, program[pc].arg); }
        Value readFlag(size_t pc, bool silent, size_t index) const;
        Value loadFlag(size_t pc, size_t index) const;
        Value single() const;
        Value loadContext(size_t pc) const;
        Value call(size_t pc, Value* args) const;
    };

    class Expression {
    public:
        static std::shared_ptr<const Expression> compile(std::string source, std::string* fileName = nullptr);

        bool isValid() const { return valid; }
        const std::string& getSource() const { return source; }
        const LogicBytecode* getBytecode() const { return root ? nullptr : &bytecode; }

        FlagDataPtr evaluate(bool* success = nullptr, std::string* fileName = nullptr) const;
        Value evaluateValue(bool* success = nullptr, std::string* fileName = nullptr) const;
        OwnedValue evaluateOwned(bool* success = nullptr, std::string* fileName = nullptr) const;

    private:
        friend class LogicBlock;

        Expression() = default;

        std::string source;
        LogicOriginPtr origin;
        OperationNodePtr root;
        LogicBytecode bytecode;
        bool valid = false;
    };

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

    static std::string expandTemplate(const std::string& text, const LogicOrigin* origin = nullptr);

    static void parse_string(std::string& str, std::string* filename = nullptr);
    static FlagDataPtr parse_substring(const std::string& str, size_t idx_start, size_t idx_end);

    static void parse_string_cstr(char ** input, size_t &len, size_t allocated, std::string* filename = nullptr);
    static FlagDataPtr parse_substring_cstr(const char* input, const size_t len, const size_t idx_start, const size_t idx_end);
};

struct LogicFlag : FlagData {
    LogicFlag(Type t, const std::string& logic)
        : FlagData(t, false, true)
        , origin(loadingOrigin())
        , logicBlock(logic)
    {
    }

    LogicOriginPtr origin;

    std::string getLogicBlock() const;
    void setLogicBlock(const std::string& logic);

    LogicBlock::Value evaluateValue();

    int raw_int() override { return evaluateValue().asInt(); }
    float raw_float() override { return evaluateValue().asFloat(); }
    std::string raw_string() override { return evaluateValue().asString(); }
    bool raw_bool() override { return evaluateValue().asBool(); }

private:
    static inline std::mutex compileMutex;
    static inline thread_local int depth = 0;

    std::string logicBlock;
    std::atomic<const LogicBlock::Expression*> expression { nullptr };
    std::vector<std::shared_ptr<const LogicBlock::Expression>> compiled;

    const LogicBlock::Expression* getExpression();
    LogicBlock::Value evaluateChecked();
};

struct IntLogicFlag : LogicFlag {
    IntLogicFlag(const std::string& logic)
        : LogicFlag(INT, logic)
    {
    }
};

struct FloatLogicFlag : LogicFlag {
    FloatLogicFlag(const std::string& logic)
        : LogicFlag(FLOAT, logic)
    {
    }
};

struct StrLogicFlag : LogicFlag {
    StrLogicFlag(const std::string& logic)
        : LogicFlag(STRING, logic)
    {
    }
};

struct BoolLogicFlag : LogicFlag {
    BoolLogicFlag(const std::string& logic)
        : LogicFlag(BOOL, logic)
    {
    }
};

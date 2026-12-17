#pragma once

#include "VulpineScript.hpp"

struct VulpineScript::Value {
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

static_assert(sizeof(VulpineScript::Value) == 16, "VulpineScript::Value must stay 16 bytes");

struct VulpineScript::OwnedValue {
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

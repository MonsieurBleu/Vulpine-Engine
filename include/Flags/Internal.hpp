#pragma once

#include "../Flags.hpp"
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


struct FlagHook;

namespace flags_internal {

using Value = VulpineScript::Value;
using OwnedValue = VulpineScript::OwnedValue;
using Arguments = VulpineScript::Arguments;
using Function = VulpineScript::Function;
using Bytecode = VulpineScript::Bytecode;

struct RuntimeFlags;
struct LazyErrorScope;
struct ContextEntry;
struct HookFrame;
struct EvaluationScope;
struct HookFrameMask;

RuntimeFlags& runtimeFlags();
Flag* existingSlot(const std::string& name);
bool isIdentifierChar(char c);
std::string_view trimView(std::string_view s);
size_t findClosingParen(std::string_view s, size_t openIdx);
size_t findTopLevelKeyword(std::string_view s, std::string_view keyword);
bool failSilenced(ErrorInfos::ErrorType type);
void reportError(ErrorInfos::ErrorType type, size_t columnStart, size_t columnEnd, std::string message);
void retireEntity(EntityRef* node);
[[gnu::noinline]] void pinEpoch();
void unpinEpoch();
[[gnu::noinline]] void clearArena();
[[gnu::noinline]] void releaseResultEntity();
[[gnu::noinline]] Value escapeResult(const Value& v);
void typeError(const std::string& message);
const char* typeName(FlagData::Type type);
void pushContextValues(const std::string* const* keys, const std::pair<uint32_t, uint32_t>* columns, const Value* values, size_t count);
[[gnu::cold, gnu::noinline]] void conditionError(FlagData::Type type);
[[gnu::noinline]] void finishEvaluation();
Value rawValue(FlagData& flag);
Value evaluateAnchor(size_t column);
bool equalsSlow(const Value& a, const Value& b);
bool compareSlow(const Value& a, const Value& b, bool less);
Value arithmeticSlow(const Value& a, const Value& b, char op);
Value divisionByZero(bool isFloat);
[[gnu::cold, gnu::noinline]] void missingContext(const std::string* key, size_t start, size_t end);

struct RuntimeFlags {
    std::mutex mutex;
    std::unordered_map<std::string, Flag> slots;
};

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
    const ScriptOrigin* origin;
    const char* lineContent;
    int lineNumber;
    std::string* messageExtra;
    const ScriptOrigin* contentOrigin;

    LazyErrorScope(const char* text, std::string* fileName, const ScriptOrigin* contentOrigin);
    ~LazyErrorScope();
    LazyErrorScope(const LazyErrorScope&) = delete;
    LazyErrorScope& operator=(const LazyErrorScope&) = delete;
};

inline thread_local LazyErrorScope* lazyErrorScope = nullptr;

[[gnu::always_inline]] inline LazyErrorScope::LazyErrorScope(const char* text, std::string* name, const ScriptOrigin* textOrigin)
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

constexpr size_t npos = std::string_view::npos;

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
[[gnu::always_inline]] inline bool runInLazyContext(const char* text, std::string* fileName, const ScriptOrigin* origin, F&& f)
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
bool runInContext(const char* text, std::string* fileName, F&& f, const ScriptOrigin* origin = nullptr)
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

inline thread_local int evalDepth = 0;

inline thread_local bool evalDirty = false;

inline thread_local size_t arenaVecCount = 0;

inline thread_local size_t arenaEntityCount = 0;

inline thread_local bool resultEntityHeld = false;

inline thread_local bool epochPinned = false;

inline Value leaveScope(Value v)
{
    if (FlagData::isArenaType(v.type) && evalDepth == 1) [[unlikely]]
        return escapeResult(v);
    return v;
}

const vec3 zeroVec3(0.0f);

const vec4 zeroVec4(0.0f);

const quat identityQuat(1.0f, 0.0f, 0.0f, 0.0f);

struct ContextEntry {
    const std::string* key;
    const EntityRef* entity;
    uint64_t hash;
};

constexpr size_t MAX_CONTEXT_ENTRIES = 256;

inline thread_local ContextEntry contextEntries[MAX_CONTEXT_ENTRIES];

inline thread_local size_t contextCount = 0;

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

[[gnu::always_inline]] inline bool truth(const Value& v)
{
    bool result = v.asBool();
    if (!result && FlagData::isVectorType(v.type)) [[unlikely]]
        conditionError(v.type);
    return result;
}

struct HookFrame {
    FlagData* flag;
    const FlagHook* const* chain;
    size_t level;
    bool hasAnchor = false;
    Value anchor;
};

inline thread_local HookFrame* currentHookFrame = nullptr;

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

struct HookFrameMask {
    HookFrame* saved = currentHookFrame;
    HookFrameMask() { currentHookFrame = nullptr; }
    ~HookFrameMask() { currentHookFrame = saved; }
};

inline bool valueEquals(const Value& a, const Value& b)
{
    if (a.type == FlagData::INT && b.type == FlagData::INT)
        return a.i == b.i;
    if (a.isNumeric() && b.isNumeric())
        return a.asFloat() == b.asFloat();
    return equalsSlow(a, b);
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

using Arguments = VulpineScript::Arguments;

using Function = VulpineScript::Function;

}

using namespace flags_internal;

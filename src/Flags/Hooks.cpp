#include "Flags/Hooks.hpp"
#include "Flags/Internal.hpp"

struct FlagHook {
    std::string name;
    std::string target;
    std::string group;
    int priority = HookPriority::Default;
    std::shared_ptr<const VulpineScript::Expression> expression;
    const VulpineScript::Bytecode* nativeCode = nullptr;
    VulpineScript::Bytecode::NativeHook native;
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

}

namespace flags_internal {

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

}

namespace {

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

Value luaVector(FlagData& flag)
{
    switch (flag.type) {
        case FlagData::VEC2: return Value(static_cast<Vec2LuaFlag&>(flag).get());
        case FlagData::VEC3: return Value(static_cast<Vec3LuaFlag&>(flag).get());
        case FlagData::VEC4: return Value(static_cast<Vec4LuaFlag&>(flag).get());
        default: return Value(static_cast<QuatLuaFlag&>(flag).get());
    }
}

}

namespace flags_internal {

Value rawValue(FlagData& flag)
{
    if (flag.isScript)
        return static_cast<ScriptFlag&>(flag).evaluateValue();
    if (flag.isLua && FlagData::isVectorType(flag.type))
        return luaVector(flag);
    switch (flag.type) {
        case FlagData::INT: return Value(flag.raw_int());
        case FlagData::FLOAT: return Value(flag.raw_float());
        case FlagData::BOOL: return Value(flag.raw_bool());
        case FlagData::STRING: return Value(flag.raw_string());
        default: return storedValue(flag);
    }
}

}

namespace {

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
    if (const ContextEntry* entry = findContext(VulpineScript::ectxKey().name))
        return Value::borrow(entry->entity);
    reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column, "'~' outside a hook or context");
    return Value::nullEntity();
}

}

namespace flags_internal {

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

}

namespace {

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
    std::shared_ptr<const VulpineScript::Expression> compiled = VulpineScript::Expression::compile(expression);
    if (!compiled->isValid())
        return false;

    auto hook = std::make_shared<FlagHook>();
    hook->name = name;
    hook->target = target;
    hook->group = group;
    hook->priority = priority;
    hook->expression = std::move(compiled);
    if (const VulpineScript::Bytecode* code = hook->expression->getBytecode())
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
        VulpineScript::invalidateFlagReferences();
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

VulpineScript::Value VulpineScript::Value::fromFlag(FlagData& flag)
{
    if (flag.isHooked())
        return hookedValue(flag);
    if (flag.isScript)
        return static_cast<ScriptFlag&>(flag).evaluateValue();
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
        case FlagData::QUAT: return flag.isLua ? luaVector(flag) : Value();
        default: return Value();
    }
}

VulpineScript::Value VulpineScript::Value::defaultFor(FlagData::Type type)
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

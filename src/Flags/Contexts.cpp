#include "Flags/Contexts.hpp"
#include "Flags/Internal.hpp"

namespace {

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

}

namespace flags_internal {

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

}

namespace {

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

VulpineScript::ContextKey VulpineScript::contextKey(std::string_view name)
{
    ContextNames& names = contextNames();
    std::lock_guard<std::mutex> lock(names.mutex);
    return { &*names.names.emplace(name).first };
}

VulpineScript::ContextKey VulpineScript::ectxKey()
{
    static const ContextKey key = contextKey("ectx");
    return key;
}

EntityRef* VulpineScript::ContextScope::reserve(size_t n)
{
    if (n <= INLINE_REFS)
        return inlineRefs;
    heapRefs = std::make_unique<EntityRef[]>(n);
    return heapRefs.get();
}

void VulpineScript::ContextScope::push(ContextKey key, EntityRef* ref)
{
    pushContext(key.name, ref);
    count++;
}

VulpineScript::ContextScope::ContextScope(EntityRef ectx)
{
    inlineRefs[0] = std::move(ectx);
    push(ectxKey(), inlineRefs);
}

VulpineScript::ContextScope::ContextScope(std::initializer_list<std::pair<ContextKey, Entry>> entries)
{
    EntityRef* refs = reserve(entries.size());
    for (const auto& [key, entry] : entries) {
        refs[count] = entry.ref;
        push(key, refs + count);
    }
}

VulpineScript::ContextScope::ContextScope(std::initializer_list<std::pair<std::string_view, Entry>> entries)
{
    EntityRef* refs = reserve(entries.size());
    for (const auto& [name, entry] : entries) {
        refs[count] = entry.ref;
        push(contextKey(name), refs + count);
    }
}

VulpineScript::ContextScope::ContextScope(const std::unordered_map<std::string, EntityRef>& entries)
{
    EntityRef* refs = reserve(entries.size());
    for (const auto& [name, ref] : entries) {
        refs[count] = ref;
        push(contextKey(name), refs + count);
    }
}

VulpineScript::ContextScope::~ContextScope()
{
    contextCount -= count;
}

#pragma once

#include "Functions.hpp"

struct VulpineScript::ContextKey {
    const std::string* name = nullptr;
    bool operator==(const ContextKey&) const = default;
};

class VulpineScript::ContextScope {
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

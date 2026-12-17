#include "Flags/Value.hpp"
#include "Flags/Internal.hpp"

namespace {

constexpr size_t ARENA_INLINE = 16;
constexpr size_t ARENA_CHUNK = 32;

struct alignas(16) VecSlot { unsigned char bytes[16]; };
struct alignas(EntityRef) EntitySlot { unsigned char bytes[sizeof(EntityRef)]; };
struct VecChunk { VecSlot slots[ARENA_CHUNK]; VecChunk* next = nullptr; };
struct EntityChunk { EntitySlot slots[ARENA_CHUNK]; EntityChunk* next = nullptr; };

thread_local VecSlot arenaVecs[ARENA_INLINE];
thread_local EntitySlot arenaEntities[ARENA_INLINE];
thread_local VecChunk* vecChunks = nullptr;
thread_local VecChunk* vecCurrent = nullptr;
thread_local EntityChunk* entityChunks = nullptr;
thread_local EntityChunk* entityCurrent = nullptr;

thread_local VecSlot resultVec;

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

}

namespace flags_internal {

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

}

namespace {

int vectorLength(FlagData::Type type)
{
    return type == FlagData::VEC2 ? 2 : type == FlagData::VEC3 ? 3 : 4;
}

}

namespace flags_internal {

[[gnu::cold, gnu::noinline]] void conditionError(FlagData::Type type)
{
    typeError(std::string("can't use a ") + typeName(type) + " as a condition");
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

vec4 VulpineScript::Value::toVector(FlagData::Type target) const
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

quat VulpineScript::Value::asQuat() const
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

EntityRef VulpineScript::Value::asEntity() const
{
    if (type == FlagData::ENTITY)
        return e ? *e : EntityRef();
    typeError(std::string("can't convert ") + typeName(type) + " to entity");
    return EntityRef();
}

void VulpineScript::Value::releaseString()
{
    if (str->refs.fetch_sub(1, std::memory_order_acq_rel) == 1)
        delete str;
}

int VulpineScript::Value::stringToInt() const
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

float VulpineScript::Value::stringToFloat() const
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

std::string VulpineScript::Value::asString() const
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

VulpineScript::Value VulpineScript::Value::convertTo(FlagData::Type target) const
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

FlagDataPtr VulpineScript::Value::toFlag() const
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

}

namespace flags_internal {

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

}

namespace {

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

}

namespace flags_internal {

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

}

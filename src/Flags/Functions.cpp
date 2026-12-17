#include "Flags/Functions.hpp"
#include "Flags/Internal.hpp"

VulpineScript::Function::FuncType VulpineScript::Function::adaptLegacy(LegacyFuncType legacy)
{
    return [legacy = std::move(legacy)](const Arguments& args) -> Value {
        std::vector<FlagDataPtr> flags;
        flags.reserve(args.size());
        for (const Value& arg : args)
            flags.push_back(arg.toFlag());
        FlagDataPtr result = legacy(flags);
        return result ? Value::fromFlag(*result) : Value();
    };
}

std::optional<VulpineScript::Value> VulpineScript::Function::call(const Arguments& args, const std::vector<std::pair<int, int>>& argumentStringOffsets) const
{
    if (!typeChecked)
        return func(args);

    if (expectedArgTypes.size() != args.size()) {
        prepareErrorContext();
        vError.success = false;
        vError.errorType = ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_COUNT;
        vError.setMessage(name + " expects " +
            std::to_string(expectedArgTypes.size()) + ", got " + std::to_string(args.size()));
        vError.printError();
        return std::nullopt;
    }

    for (size_t i = 0; i < expectedArgTypes.size(); i++) {
        if (expectedArgTypes[i] != args[i].type) {

            if ((expectedArgTypes[i] == FlagData::INT && args[i].type == FlagData::FLOAT) ||
                (expectedArgTypes[i] == FlagData::FLOAT && args[i].type == FlagData::INT) ||
                expectedArgTypes[i] == FlagData::NONE) {
                continue;
            }

            prepareErrorContext();
            vError.success = false;
            vError.errorType = ErrorInfos::ErrorType::FUNCTION_CALL_ERROR_TYPE;
            vError.setMessage(name + " argument " +
                std::to_string(i) + ": expected " +
                FlagData::TypeReverseMap[expectedArgTypes[i]] + ", got " +
                FlagData::TypeReverseMap[args[i].type]);
            if (i < argumentStringOffsets.size()) {
                size_t base = vError.column_start;
                vError.column_start = base + argumentStringOffsets[i].first;
                vError.column_end = base + argumentStringOffsets[i].second;
            }
            vError.printError();
            return std::nullopt;
        }
    }

    return func(args);
}

void VulpineScript::registerFunction(const Function& function)
{
    functionGeneration.fetch_add(1, std::memory_order_acq_rel);
    std::vector<Function>& overloads = functions[function.getName()];
    bool replaced = false;
    for (Function& existing : overloads) {
        bool sameSignature = existing.isTypeChecked() == function.isTypeChecked() &&
            (!function.isTypeChecked() || existing.expectedArgTypes == function.expectedArgTypes);
        if (sameSignature) {
            existing = function;
            replaced = true;
            break;
        }
    }
    if (!replaced)
        overloads.push_back(function);
    for (Function& f : overloads) {
        f.overloaded = false;
        if (f.isTypeChecked())
            for (const Function& other : overloads)
                if (&other != &f && other.isTypeChecked() && other.getArgCount() == f.getArgCount())
                    f.overloaded = true;
    }
}

const VulpineScript::Function* VulpineScript::findFunction(const std::string& name, size_t argCount)
{
    auto it = functions.find(name);
    if (it == functions.end())
        return nullptr;

    const Function* untyped = nullptr;
    for (const Function& f : it->second) {
        if (f.isTypeChecked() && f.getArgCount() == argCount)
            return &f;
        if (!f.isTypeChecked())
            untyped = &f;
    }
    return untyped;
}

const VulpineScript::Function* VulpineScript::resolveOverload(const Function& first, const Arguments& args)
{
    auto it = functions.find(first.getName());
    if (it == functions.end())
        return &first;

    constexpr int NOT_VIABLE = -1;
    auto rank = [&](const Function& f, size_t i) {
        FlagData::Type want = f.getArgType(i), got = args[i].type;
        if (want == got) return 0;
        if (want == FlagData::NONE) return 1;
        if ((want == FlagData::FLOAT && got == FlagData::INT) || (want == FlagData::INT && got == FlagData::FLOAT)) return 2;
        return NOT_VIABLE;
    };
    auto viable = [&](const Function& f) {
        if (!f.isTypeChecked() || f.getArgCount() != args.size())
            return false;
        for (size_t i = 0; i < args.size(); i++)
            if (rank(f, i) == NOT_VIABLE)
                return false;
        return true;
    };
    auto better = [&](const Function& a, const Function& b) {
        bool strictly = false;
        for (size_t i = 0; i < args.size(); i++) {
            int ra = rank(a, i), rb = rank(b, i);
            if (ra > rb)
                return false;
            strictly |= ra < rb;
        }
        return strictly;
    };

    const Function* best = nullptr;
    for (const Function& f : it->second)
        if (viable(f) && (!best || better(f, *best)))
            best = &f;
    if (!best)
        return &first;
    for (const Function& f : it->second)
        if (&f != best && viable(f) && !better(*best, f)) {
            std::string types;
            for (size_t i = 0; i < args.size(); i++)
                types += (i ? ", " : "") + std::string(typeName(args[i].type));
            reportError(ErrorInfos::ErrorType::AMBIGUOUS_CALL, vError.column_start, vError.column_end, first.getName() + "(" + types + ")");
            return nullptr;
        }
    return best;
}

namespace {

constexpr FlagData::Type ANY = FlagData::NONE;

Value argumentError(const char* function, const char* expected, const Value& got)
{
    typeError(std::string(function) + ": expected " + expected + ", got " + typeName(got.type));
    return Value();
}

template <typename F>
Value withVector(const char* function, const Value& v, F&& f)
{
    switch (v.type) {
        case FlagData::VEC2: return f(v.v2);
        case FlagData::VEC3: return f(*v.v3);
        case FlagData::VEC4: return f(*v.v4);
        default: return argumentError(function, "a vector", v);
    }
}

template <typename F>
Value withVectors(const char* function, const Value& a, const Value& b, F&& f)
{
    if (a.type != b.type)
        return argumentError(function, typeName(a.type), b);
    switch (a.type) {
        case FlagData::VEC2: return f(a.v2, b.v2);
        case FlagData::VEC3: return f(*a.v3, *b.v3);
        case FlagData::VEC4: return f(*a.v4, *b.v4);
        default: return argumentError(function, "a vector", a);
    }
}

template <typename V>
V broadcast(const Value& v, FlagData::Type type)
{
    if (v.isNumeric())
        return V(v.asFloat());
    if (v.type != type)
        return V(0.0f);
    if constexpr (V::length() == 2) return v.v2;
    else if constexpr (V::length() == 3) return *v.v3;
    else return *v.v4;
}

bool broadcastable(const Value& v, FlagData::Type type)
{
    return v.isNumeric() || v.type == type;
}

template <typename F>
Value componentwise(const char* function, const Value* args, size_t count, F&& f)
{
    FlagData::Type type = FlagData::NONE;
    bool allInt = true;
    for (size_t i = 0; i < count; i++) {
        if (FlagData::isVectorType(args[i].type) && args[i].type != FlagData::QUAT) {
            if (type == FlagData::NONE)
                type = args[i].type;
        } else if (!args[i].isNumeric())
            return argumentError(function, "numbers or vectors", args[i]);
        allInt = allInt && args[i].type == FlagData::INT;
    }
    for (size_t i = 0; i < count; i++)
        if (type != FlagData::NONE && !broadcastable(args[i], type))
            return argumentError(function, typeName(type), args[i]);
    auto apply = [&](auto zero) -> Value {
        using V = decltype(zero);
        V v[3];
        for (size_t i = 0; i < count; i++)
            v[i] = broadcast<V>(args[i], type);
        return Value(f(v[0], v[1], v[2]));
    };
    switch (type) {
        case FlagData::VEC2: return apply(vec2());
        case FlagData::VEC3: return apply(vec3());
        case FlagData::VEC4: return apply(vec4());
        default: break;
    }
    if (allInt) {
        int v[3] = { 0, 0, 0 };
        for (size_t i = 0; i < count; i++)
            v[i] = args[i].i;
        return Value(f(v[0], v[1], v[2]));
    }
    float v[3] = { 0.0f, 0.0f, 0.0f };
    for (size_t i = 0; i < count; i++)
        v[i] = args[i].asFloat();
    return Value(f(v[0], v[1], v[2]));
}

const quat* quatArgument(const char* function, const Value& v)
{
    if (v.type == FlagData::QUAT)
        return v.q;
    argumentError(function, "a quat", v);
    return nullptr;
}

void registerVectorFunctions()
{
    const FlagData::Type F = FlagData::FLOAT;
    auto reg = [](const char* name, FlagData::Type ret, std::vector<FlagData::Type> types, Function::FuncType f) {
        VulpineScript::registerFunction(Function(name, ret, types, std::move(f)));
    };

    reg("vec2", FlagData::VEC2, { F, F }, [](const Arguments& a) { return Value(vec2(a[0].asFloat(), a[1].asFloat())); });
    reg("vec2", FlagData::VEC2, { ANY }, [](const Arguments& a) -> Value {
        switch (a[0].type) {
            case FlagData::VEC3: return Value(vec2(*a[0].v3));
            case FlagData::VEC4: return Value(vec2(*a[0].v4));
            case FlagData::VEC2: return a[0];
            default: return a[0].isNumeric() ? Value(vec2(a[0].asFloat())) : argumentError("vec2", "a number or a vector", a[0]);
        }
    });
    reg("vec3", FlagData::VEC3, { F, F, F }, [](const Arguments& a) { return Value(vec3(a[0].asFloat(), a[1].asFloat(), a[2].asFloat())); });
    reg("vec3", FlagData::VEC3, { ANY, F }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC2)
            return argumentError("vec3", "a vec2", a[0]);
        return Value(vec3(a[0].v2, a[1].asFloat()));
    });
    reg("vec3", FlagData::VEC3, { ANY }, [](const Arguments& a) -> Value {
        switch (a[0].type) {
            case FlagData::VEC4: return Value(vec3(*a[0].v4));
            case FlagData::VEC3: return a[0];
            default: return a[0].isNumeric() ? Value(vec3(a[0].asFloat())) : argumentError("vec3", "a number, a vec3 or a vec4", a[0]);
        }
    });
    reg("vec4", FlagData::VEC4, { F, F, F, F }, [](const Arguments& a) { return Value(vec4(a[0].asFloat(), a[1].asFloat(), a[2].asFloat(), a[3].asFloat())); });
    reg("vec4", FlagData::VEC4, { ANY, F, F }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC2)
            return argumentError("vec4", "a vec2", a[0]);
        return Value(vec4(a[0].v2, a[1].asFloat(), a[2].asFloat()));
    });
    reg("vec4", FlagData::VEC4, { ANY, F }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC3)
            return argumentError("vec4", "a vec3", a[0]);
        return Value(vec4(*a[0].v3, a[1].asFloat()));
    });
    reg("vec4", FlagData::VEC4, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::VEC4)
            return a[0];
        return a[0].isNumeric() ? Value(vec4(a[0].asFloat())) : argumentError("vec4", "a number or a vec4", a[0]);
    });
    reg("quat", FlagData::QUAT, { F, F, F, F }, [](const Arguments& a) { return Value(quat(a[0].asFloat(), a[1].asFloat(), a[2].asFloat(), a[3].asFloat())); });
    reg("quat", FlagData::QUAT, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT)
            return a[0];
        if (a[0].type == FlagData::VEC3)
            return Value(quat(*a[0].v3));
        return argumentError("quat", "a quat or a vec3 of euler angles", a[0]);
    });
    reg("angle_axis", FlagData::QUAT, { F, ANY }, [](const Arguments& a) -> Value {
        if (a[1].type != FlagData::VEC3)
            return argumentError("angle_axis", "a vec3 axis", a[1]);
        float axisLength = length(*a[1].v3);
        if (axisLength == 0.0f)
            return Value(identityQuat);
        return Value(angleAxis(a[0].asFloat(), *a[1].v3 / axisLength));
    });
    reg("euler", FlagData::VEC3, { ANY }, [](const Arguments& a) -> Value {
        const quat* q = quatArgument("euler", a[0]);
        return q ? Value(eulerAngles(*q)) : Value();
    });
    reg("inverse", FlagData::QUAT, { ANY }, [](const Arguments& a) -> Value {
        const quat* q = quatArgument("inverse", a[0]);
        return q ? Value(inverse(*q)) : Value();
    });
    reg("slerp", FlagData::QUAT, { ANY, ANY, F }, [](const Arguments& a) -> Value {
        const quat* x = quatArgument("slerp", a[0]);
        const quat* y = x ? quatArgument("slerp", a[1]) : nullptr;
        return y ? Value(slerp(*x, *y, a[2].asFloat())) : Value();
    });
    reg("radians", F, { F }, [](const Arguments& a) { return Value(radians(a[0].asFloat())); });
    reg("degrees", F, { F }, [](const Arguments& a) { return Value(degrees(a[0].asFloat())); });

    reg("length", F, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT)
            return Value(length(*a[0].q));
        return withVector("length", a[0], [](const auto& v) { return Value(length(v)); });
    });
    reg("normalize", ANY, { ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT)
            return Value(normalize(*a[0].q));
        return withVector("normalize", a[0], [](const auto& v) {
            float size = length(v);
            return Value(size == 0.0f ? v : v / size);
        });
    });
    reg("distance", F, { ANY, ANY }, [](const Arguments& a) {
        return withVectors("distance", a[0], a[1], [](const auto& x, const auto& y) { return Value(distance(x, y)); });
    });
    reg("dot", F, { ANY, ANY }, [](const Arguments& a) -> Value {
        if (a[0].type == FlagData::QUAT && a[1].type == FlagData::QUAT)
            return Value(dot(*a[0].q, *a[1].q));
        return withVectors("dot", a[0], a[1], [](const auto& x, const auto& y) { return Value(dot(x, y)); });
    });
    reg("cross", FlagData::VEC3, { ANY, ANY }, [](const Arguments& a) -> Value {
        if (a[0].type != FlagData::VEC3)
            return argumentError("cross", "a vec3", a[0]);
        if (a[1].type != FlagData::VEC3)
            return argumentError("cross", "a vec3", a[1]);
        return Value(cross(*a[0].v3, *a[1].v3));
    });
    reg("mix", ANY, { ANY, ANY, F }, [](const Arguments& a) -> Value {
        float t = a[2].asFloat();
        if (a[0].type == FlagData::QUAT && a[1].type == FlagData::QUAT)
            return Value(slerp(*a[0].q, *a[1].q, t));
        if (a[0].isNumeric() && a[1].isNumeric())
            return Value(mix(a[0].asFloat(), a[1].asFloat(), t));
        return withVectors("mix", a[0], a[1], [t](const auto& x, const auto& y) { return Value(mix(x, y, t)); });
    });
    reg("abs", ANY, { ANY }, [](const Arguments& a) {
        return componentwise("abs", a.begin(), 1, [](const auto& x, const auto&, const auto&) { return abs(x); });
    });
    reg("min", ANY, { ANY, ANY }, [](const Arguments& a) {
        return componentwise("min", a.begin(), 2, [](const auto& x, const auto& y, const auto&) { return min(x, y); });
    });
    reg("max", ANY, { ANY, ANY }, [](const Arguments& a) {
        return componentwise("max", a.begin(), 2, [](const auto& x, const auto& y, const auto&) { return max(x, y); });
    });
    reg("clamp", ANY, { ANY, ANY, ANY }, [](const Arguments& a) {
        return componentwise("clamp", a.begin(), 3, [](const auto& x, const auto& lo, const auto& hi) { return clamp(x, lo, hi); });
    });
}

}

namespace {

using T_ = FlagData::Type;

constexpr bool isScalar(T_ t) { return t == FlagData::INT || t == FlagData::FLOAT || t == FlagData::BOOL || t == FlagData::STRING; }

template <T_ From, T_ To>
Value castValue(const Value&) = delete;

template <T_ From, T_ To> requires (From == To)
Value castValue(const Value& v) { return v; }

template <T_ From, T_ To> requires (From != To && To == FlagData::STRING)
Value castValue(const Value& v) { return Value(v.asString()); }

template <T_ From, T_ To> requires (From != To && isScalar(From) && To == FlagData::INT)
Value castValue(const Value& v) { return Value(v.asInt()); }

template <T_ From, T_ To> requires (From != To && isScalar(From) && To == FlagData::FLOAT)
Value castValue(const Value& v) { return Value(v.asFloat()); }

template <T_ From, T_ To> requires (From != To && (isScalar(From) || From == FlagData::ENTITY) && To == FlagData::BOOL)
Value castValue(const Value& v) { return Value(v.asBool()); }

using CastFn = Value (*)(const Value&);

template <T_ From, T_ To>
constexpr CastFn castFn()
{
    if constexpr (requires(const Value& v) { castValue<From, To>(v); })
        return &castValue<From, To>;
    else
        return nullptr;
}

template <size_t... I>
constexpr std::array<CastFn, sizeof...(I)> castTable(std::index_sequence<I...>)
{
    return { castFn<T_(I / FlagData::NONE), T_(I % FlagData::NONE)>()... };
}

constexpr auto castFns = castTable(std::make_index_sequence<FlagData::NONE * FlagData::NONE>());

template <size_t... I>
constexpr bool castsMatchTable(std::index_sequence<I...>)
{
    return ((VulpineScript::Casts::allowed(T_(I / FlagData::NONE), T_(I % FlagData::NONE)) == (castFns[I] != nullptr)) && ...);
}

static_assert(castsMatchTable(std::make_index_sequence<FlagData::NONE * FlagData::NONE>()), "every allowed cast needs a castValue, and only those");

}

void VulpineScript::registerTypecast(const char* name, FlagData::Type to)
{
    for (size_t from = 0; from < FlagData::NONE; from++)
        if (CastFn fn = castFns[from * FlagData::NONE + to])
            registerFunction(Function(name, to, { FlagData::Type(from) }, [fn](const Arguments& args) { return fn(args[0]); }));
}

void VulpineScript::registerAllFunctions()
{
    registerVectorFunctions();

    registerTypecast("int",    FlagData::INT);
    registerTypecast("float",  FlagData::FLOAT);
    registerTypecast("bool",   FlagData::BOOL);
    registerTypecast("string", FlagData::STRING);
    registerTypecast("entity", FlagData::ENTITY);

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "base",
            FlagData::Type::STRING,
            {
                FlagData::Type::STRING
            },
            [](const Arguments& args) -> Value
            {
                Flag& slot = Flags::getFlag(args[0].asString());
                if (!slot.flag)
                    return Value();
                return rawValue(*slot.flag);
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "pow",
            FlagData::Type::FLOAT,
            {
                FlagData::Type::FLOAT,
                FlagData::Type::FLOAT
            },
            [](const Arguments& args) -> Value
            {
                return Value((float)std::pow((double)args[0].asFloat(), (double)args[1].asFloat()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "print",
            FlagData::Type::STRING,
            {
                FlagData::Type::STRING
            },
            [](const Arguments& args) -> Value
            {
                std::cout << args[0].asString() << std::endl;
                return Value(std::string());
            }
        )
    );

        VulpineScript::registerFunction(
        VulpineScript::Function(
            "notif",
            FlagData::Type::VEC3,
            {
                FlagData::Type::VEC3
            },
            [](const Arguments& args) -> Value
            {
                // std::cout << args[0].asString() << std::endl;
                NOTIF_MESSAGE(args[0].asString())
                return Value(args[0]);
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "smoothstep",
            FlagData::Type::FLOAT, {FlagData::Type::FLOAT, FlagData::Type::FLOAT, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asFloat(), args[1].asFloat(), args[2].asFloat()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "smoothstep",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::VEC2},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asVec2(), args[1].asVec2(), args[2].asVec2()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "smoothstep",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::VEC3},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asVec3(), args[1].asVec3(), args[2].asVec3()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "smoothstep",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::VEC4},
            [](const Arguments& args) -> Value
            {
                return Value(smoothstep(args[0].asVec4(), args[1].asVec4(), args[2].asVec4()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "linearstep",
            FlagData::Type::FLOAT, {FlagData::Type::FLOAT, FlagData::Type::FLOAT, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asFloat(), args[1].asFloat(), args[2].asFloat()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "linearstep",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::VEC2},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asVec2(), args[1].asVec2(), args[2].asVec2()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "linearstep",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::VEC3},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asVec3(), args[1].asVec3(), args[2].asVec3()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "linearstep",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::VEC4},
            [](const Arguments& args) -> Value
            {
                return Value(linearstep(args[0].asVec4(), args[1].asVec4(), args[2].asVec4()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "mix",
            FlagData::Type::FLOAT, {FlagData::Type::FLOAT, FlagData::Type::FLOAT, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asFloat(), args[1].asFloat(), args[2].asFloat()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "mix",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::VEC2},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec2(), args[1].asVec2(), args[2].asVec2()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "mix",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::VEC3},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec3(), args[1].asVec3(), args[2].asVec3()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "mix",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::VEC4},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec4(), args[1].asVec4(), args[2].asVec4()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "mix",
            FlagData::Type::VEC2, {FlagData::Type::VEC2, FlagData::Type::VEC2, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec2(), args[1].asVec2(), args[2].asFloat()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "mix",
            FlagData::Type::VEC3, {FlagData::Type::VEC3, FlagData::Type::VEC3, FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec3(), args[1].asVec3(), args[2].asFloat()));
            }
        )
    );

    VulpineScript::registerFunction(
        VulpineScript::Function(
            "mix",
            FlagData::Type::VEC4, {FlagData::Type::VEC4,FlagData::Type::VEC4,FlagData::Type::FLOAT},
            [](const Arguments& args) -> Value
            {
                return Value(mix(args[0].asVec4(), args[1].asVec4(), args[2].asFloat()));
            }
        )
    );
}

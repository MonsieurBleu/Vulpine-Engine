#include "Flags.hpp"

#include <nlohmann/json.hpp>

static const char* declarationTypeName(FlagData::Type type)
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
        default: return "any";
    }
}

static std::string bindingTypeName(const VulpineBind<FlagOperator>::Node& node)
{
    if (node.unaryType != FlagData::NONE)
        return declarationTypeName(node.unaryType);
    if (!node.name.empty())
        return std::string(node.name);
    for (const auto& [key, other] : VulpineBind<FlagOperator>::structures)
        if (&other == &node && !key.empty())
            return std::string(key);
    return "any";
}

static const char* memberKindName(VulpineBind<FlagOperator>::Branching::Kind kind)
{
    switch (kind) {
        case VulpineBind<FlagOperator>::Branching::POINTER: return "pointer";
        case VulpineBind<FlagOperator>::Branching::VIRTUAL: return "virtual";
        default: return "direct";
    }
}

void VulpineScript::dumpDeclarations(nlohmann::json& out)
{
    out["languageVersion"] = FLAGS_LANGUAGE_VERSION;
    nlohmann::json functionList = nlohmann::json::array();
    for (const auto& [name, overloads] : functions) {
        for (const Function& f : overloads) {
            nlohmann::json entry = { { "name", name }, { "returns", declarationTypeName(f.getReturnType()) } };
            if (f.isTypeChecked()) {
                nlohmann::json args = nlohmann::json::array();
                for (size_t i = 0; i < f.getArgCount(); i++)
                    args.push_back(declarationTypeName(f.getArgType(i)));
                entry["args"] = std::move(args);
            }
            functionList.push_back(std::move(entry));
        }
    }
    out["functions"] = std::move(functionList);

    nlohmann::json types = nlohmann::json::object();
    for (const auto& [key, node] : VulpineBind<FlagOperator>::structures) {
        if (node.branches.empty() && (node.unaryType != FlagData::NONE || bindingTypeName(node) == "any"))
            continue;
        nlohmann::json members = nlohmann::json::object();
        for (const auto& [member, branch] : node.branches)
            members[std::string(member)] = { { "type", bindingTypeName(*branch.type) }, { "kind", memberKindName(branch.kind) } };
        types[bindingTypeName(node)]["members"] = std::move(members);
    }
    out["types"] = std::move(types);
}

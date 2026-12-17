#pragma once

#include "Contexts.hpp"

class VulpineScript::Token {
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

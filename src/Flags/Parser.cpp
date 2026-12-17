#include "Flags/Parser.hpp"
#include "Flags/Internal.hpp"

namespace flags_internal {

bool isIdentifierChar(char c)
{
    return std::isalnum((unsigned char)c) || c == '_';
}

std::string_view trimView(std::string_view s)
{
    size_t b = 0;
    while (b < s.size() && std::isspace((unsigned char)s[b])) b++;
    size_t e = s.size();
    while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

}

namespace {

size_t skipStringLiteral(std::string_view s, size_t i)
{
    char quote = s[i];
    i++;
    while (i < s.size()) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            i += 2;
            continue;
        }
        if (s[i] == quote)
            return i + 1;
        i++;
    }
    return npos;
}

size_t skipComment(std::string_view s, size_t i)
{
    if (s[i] == '#') {
        size_t end = s.find('\n', i);
        return end == npos ? s.size() : end;
    }
    if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '*') {
        size_t end = s.find("*/", i + 2);
        return end == npos ? npos : end + 2;
    }
    return i;
}

size_t skipOpaque(std::string_view s, size_t i)
{
    if (s[i] == '#' || s[i] == '/')
        return skipComment(s, i);
    if (s[i] == '"' || s[i] == '\'')
        return skipStringLiteral(s, i);
    if (s[i] == '$' && i + 1 < s.size() && s[i + 1] == '{') {
        size_t close = s.find('}', i + 2);
        return close == npos ? npos : close + 1;
    }
    return i;
}

size_t findClosingBracket(std::string_view s, size_t openIdx)
{
    int depth = 0;
    size_t i = openIdx;
    while (i < s.size()) {
        size_t skipped = skipOpaque(s, i);
        if (skipped == npos)
            return npos;
        if (skipped != i) {
            i = skipped;
            continue;
        }
        if (s[i] == '[')
            depth++;
        else if (s[i] == ']' && --depth == 0)
            return i;
        i++;
    }
    return npos;
}

}

namespace flags_internal {

size_t findClosingParen(std::string_view s, size_t openIdx)
{
    int depth = 0;
    size_t i = openIdx;
    while (i < s.size()) {
        size_t skipped = skipOpaque(s, i);
        if (skipped == npos)
            return npos;
        if (skipped != i) {
            i = skipped;
            continue;
        }
        if (s[i] == '(') {
            depth++;
        } else if (s[i] == ')') {
            depth--;
            if (depth == 0)
                return i;
        }
        i++;
    }
    return npos;
}

size_t findTopLevelKeyword(std::string_view s, std::string_view keyword)
{
    int depth = 0;
    size_t i = 0;
    while (i < s.size()) {
        size_t skipped = skipOpaque(s, i);
        if (skipped == npos)
            return npos;
        if (skipped != i) {
            i = skipped;
            continue;
        }
        char c = s[i];
        if (c == '(') {
            depth++;
        } else if (c == ')') {
            depth--;
        } else if (depth == 0 && s.compare(i, keyword.size(), keyword) == 0) {
            bool startOk = (i == 0) || !isIdentifierChar(s[i - 1]);
            size_t after = i + keyword.size();
            bool endOk = (after >= s.size()) || !isIdentifierChar(s[after]);
            if (startOk && endOk)
                return i;
        }
        i++;
    }
    return npos;
}

}

namespace {

std::string unescapeStringLiteral(std::string_view inner)
{
    std::string out;
    out.reserve(inner.size());
    for (size_t i = 0; i < inner.size(); i++) {
        if (inner[i] == '\\' && i + 1 < inner.size()) {
            char next = inner[i + 1];
            if (next == '"' || next == '\'' || next == '\\') {
                out += next;
                i++;
                continue;
            }
        }
        out += inner[i];
    }
    return out;
}

}

bool VulpineScript::tokenize(std::string_view str, std::vector<Token> &tokens, std::vector<std::pair<int, int>> &tokenPositions)
{
    const size_t base = vError.column_start;
    const size_t n = str.size();
    size_t i = 0;

    auto push = [&](Token::TokenType type, std::string_view value, size_t start, size_t end) {
        tokens.emplace_back(type, std::string(value));
        tokenPositions.push_back(std::make_pair((int)start, (int)end));
    };
    auto fail = [&](ErrorInfos::ErrorType type, size_t start, size_t end, std::string message) {
        reportError(type, base + start, base + end, std::move(message));
        return false;
    };

    auto afterOperand = [&] {
        if (tokens.empty())
            return false;
        auto t = tokens.back().type;
        return t == Token::FLAG || t == Token::FUNCTION || t == Token::PARENS_CLOSE || t == Token::ACCESS_MEMBER;
    };
    bool prevBinary = false;

    while (i < n) {
        char c = str[i];
        char next = (i + 1 < n) ? str[i + 1] : '\0';

        if (std::isspace((unsigned char)c)) {
            i++;
            continue;
        }
        if (c == '#' || (c == '/' && next == '*')) {
            size_t end = skipComment(str, i);
            if (end == npos)
                return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, n, "unterminated comment");
            i = end;
            continue;
        }

        {
            bool op = std::strchr("+-*/<>", c) || (next == '=' && (c == '!' || c == '=')) || (next == c && (c == '&' || c == '|'));
            bool binary = op && (c != '-' || afterOperand());
            if (c == '-' && !binary && prevBinary && !std::isspace((unsigned char)str[i - 1]))
                return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "missing space before '-'");
            prevBinary = binary;
        }

        switch (c) {
            case '(': push(Token::PARENS_OPEN, "(", i, i); i++; continue;
            case ')': push(Token::PARENS_CLOSE, ")", i, i); i++; continue;
            case '+': push(Token::ADD, "+", i, i); i++; continue;
            case '-': push(Token::SUBTRACT, "-", i, i); i++; continue;
            case '*': push(Token::MULTIPLY, "*", i, i); i++; continue;
            case '/': push(Token::DIVIDE, "/", i, i); i++; continue;
            case '&':
                if (next != '&')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '&'");
                push(Token::LOGICAL_AND, "&&", i, i + 1); i += 2; continue;
            case '|':
                if (next != '|')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '|'");
                push(Token::LOGICAL_OR, "||", i, i + 1); i += 2; continue;
            case '!':

                if (next == '=') { push(Token::NOT_EQUALS, "!=", i, i + 1); i += 2; }
                else { push(Token::NOT, "!", i, i); i++; }
                continue;
            case '=':
                if (next != '=')
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '='");
                push(Token::EQUALS, "==", i, i + 1); i += 2; continue;
            case '<':
                if (next == '=') { push(Token::LESS_THAN_OR_EQUAL, "<=", i, i + 1); i += 2; }
                else { push(Token::LESS_THAN, "<", i, i); i++; }
                continue;
            case '>':
                if (next == '=') { push(Token::GREATER_THAN_OR_EQUAL, ">=", i, i + 1); i += 2; }
                else { push(Token::GREATER_THAN, ">", i, i); i++; }
                continue;
            case ',':
                return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected ','");
            case '~': {
                size_t start = i++;
                if (i < n && (std::isalpha((unsigned char)str[i]) || str[i] == '_')) {
                    while (i < n) {
                        if (str[i] == '-' && i + 2 < n && str[i + 1] == '-' && isIdentifierChar(str[i + 2])) {
                            i += 3;
                            continue;
                        }
                        if (!isIdentifierChar(str[i]))
                            break;
                        i++;
                    }
                }
                push(Token::FLAG, str.substr(start, i - start), start, i - 1);
                continue;
            }
            case '[': {
                size_t close = findClosingBracket(str, i);
                if (close == npos)
                    return fail(ErrorInfos::ErrorType::UNMATCHED_PARENS, i, n, "missing ']'");
                push(Token::CONTEXT, str.substr(i, close + 1 - i), i, close);
                i = close + 1;
                continue;
            }
            case ']':
                return fail(ErrorInfos::ErrorType::UNMATCHED_PARENS, i, i, "unexpected ']'");
            case '"':
            case '\'': {
                size_t end = skipStringLiteral(str, i);
                if (end == npos)
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, n, "unterminated string");
                push(Token::FLAG, str.substr(i, end - i), i, end - 1);
                i = end;
                continue;
            }
            case '?':
                if (next == '?') {
                    push(Token::FALLBACK, "??", i, i + 1);
                    i += 2;
                    continue;
                }
                if (next != '.' || !afterOperand())
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, "unexpected '?'");
                [[fallthrough]];
            case '.':{
                if (c == '.' && std::isdigit((unsigned char)next))
                    break;

                size_t start = i;

                while (i < n) {
                    char w = str[i];
                    if (w == '?' && i + 1 < n && str[i + 1] == '.') {
                        i += 2;
                        continue;
                    }
                    if (std::isspace((unsigned char)w) || std::strchr("()[]&|!=<>+-*/,\"'~#?", w))
                        break;
                    if (w == '$' && i + 1 < n && str[i + 1] == '{')
                        break;
                    i++;
                }
                if (i == start)
                    return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, std::string("unexpected character '") + c + "'");

                std::string_view word = str.substr(start, i - start);

                // WARNING_MESSAGE((int)tokens.back().toOperationNode(0)->evaluate().type)

                push(Token::ACCESS_MEMBER, word, start, i - 1);

                continue;
            }
            default:
                break;
        }

        bool silentRef = c == '$' && next == '!' && i + 2 < n && str[i + 2] == '{';
        if ((c == '$' && next == '{') || silentRef) {
            size_t close = str.find('}', i + 2);
            if (close == npos)
                return fail(ErrorInfos::ErrorType::UNMATCHED_BRACES, i, n, silentRef ? "missing '}' for '$!{'" : "missing '}' for '${'");
            push(Token::FLAG, str.substr(i, close + 1 - i), i, close);
            i = close + 1;
            continue;
        }

        size_t start = i;
        const bool numeric = std::isdigit((unsigned char)c) || c == '.';
        // bool containsMemberAccess = false;
        while (i < n) {
            char w = str[i];
            if (w == '-' && !numeric && i + 2 < n && str[i + 1] == '-' && isIdentifierChar(str[i + 2])) {
                i += 3;
                continue;
            }
            if (std::isspace((unsigned char)w) || std::strchr("()[]&|!=<>+-*/,\"'~#?", w))
                break;
            if (w == '.' && (!numeric || (i + 1 < n && (std::isalpha((unsigned char)str[i + 1]) || str[i + 1] == '_'))))
                break;
            if (w == '$' && i + 1 < n && str[i + 1] == '{')
                break;
            // if(w == '.')
            //     containsMemberAccess = true;
            i++;
        }
        if (i == start)
            return fail(ErrorInfos::ErrorType::SYNTAX_ERROR, i, i, std::string("unexpected character '") + c + "'");

        std::string_view word = str.substr(start, i - start);

        // if (containsMemberAccess){ push(Token::ACCESS_MEMBER, word, start, i - 1); continue;}
        if (word == "if") { push(Token::IF, word, start, i - 1); continue; }
        if (word == "then") { push(Token::THEN, word, start, i - 1); continue; }
        if (word == "else") { push(Token::ELSE, word, start, i - 1); continue; }
        if (word == "and") { push(Token::LOGICAL_AND, word, start, i - 1); continue; }
        if (word == "or") { push(Token::LOGICAL_OR, word, start, i - 1); continue; }

        size_t j = i;
        while (j < n && std::isspace((unsigned char)str[j]))
            j++;
        if (j < n && str[j] == '(') {
            size_t close = findClosingParen(str, j);
            if (close == npos)
                return fail(ErrorInfos::ErrorType::UNMATCHED_PARENS, j, n, "missing ')'");
            push(Token::FUNCTION, str.substr(start, close + 1 - start), start, close);
            i = close + 1;
            continue;
        }

        push(Token::FLAG, word, start, i - 1);
    }
    return true;
}

VulpineScript::OperationNodePtr VulpineScript::Token::toOperationNode(size_t column) const
{
    switch (type) {
        case FLAG: {

            if (value == "true" || value == "false") {
                return std::make_shared<FlagValueNode>(Value(value == "true"));
            }
            int intValue;
            if (isInteger(value, intValue)) {
                return std::make_shared<FlagValueNode>(Value(intValue));
            }
            float floatValue;
            if (isFloat(value, floatValue)) {
                return std::make_shared<FlagValueNode>(Value(floatValue));
            }
            if (
                value.length() >= 2 &&
                ((value.front() == '\"' && value.back() == '\"') || (value.front() == '\'' && value.back() == '\''))
            ) {
                std::string_view inner = std::string_view(value).substr(1, value.length() - 2);
                return std::make_shared<FlagValueNode>(Value(unescapeStringLiteral(inner)));
            }
            auto contextRef = [&](std::string_view name, bool silent) -> OperationNodePtr {
                const std::string* key = name.size() == 1 ? ectxKey().name : contextKey(name.substr(1)).name;
                return std::make_shared<ContextRefNode>(key, silent, column, column + value.size() - 1);
            };
            if (value.length() >= 4 && value.compare(0, 3, "$!{") == 0 && value.back() == '}') {
                std::string_view inner = std::string_view(value).substr(3, value.length() - 4);
                if (!inner.empty() && inner[0] == '~')
                    return contextRef(inner, true);
                return std::make_shared<FlagRefNode>(std::string(inner), true, column, column + value.size() - 1);
            }
            if (value.length() >= 3 && value[0] == '$' && value[1] == '{' && value.back() == '}') {
                std::string_view inner = std::string_view(value).substr(2, value.length() - 3);
                if (!inner.empty() && inner[0] == '~')
                    return contextRef(inner, false);
                return std::make_shared<FlagRefNode>(std::string(inner), false, column, column + value.size() - 1);
            }
            if (value == "_")
                return std::make_shared<AnchorNode>(column);
            if (value[0] == '~')
                return contextRef(value, false);
            if (std::isalpha((unsigned char)value[0]) || value[0] == '_')
                return std::make_shared<FlagRefNode>(value, false, column, column + value.size() - 1);
            reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column + value.size() - 1,
                "unrecognized value '" + value + "'");
            return nullptr;
        }
        case FUNCTION:
        {

            size_t parenOpenPos = value.find('(');
            if (parenOpenPos == std::string::npos || value.back() != ')') {
                reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column, column + value.size() - 1, "malformed function call");
                return nullptr;
            }
            std::string functionName = std::string(trimView(std::string_view(value).substr(0, parenOpenPos)));
            size_t parenClosePos = value.size() - 1;
            std::string_view all(value);

            std::vector<std::pair<int, int>> argumentStringOffsets;
            std::vector<OperationNodePtr> argumentNodes;
            std::vector<std::pair<size_t, size_t>> pieces;
            size_t pieceStart = parenOpenPos + 1;
            int depth = 0;
            size_t i = parenOpenPos + 1;
            while (i < parenClosePos) {
                size_t skipped = skipOpaque(all, i);
                if (skipped == npos)
                    break;
                if (skipped != i) {
                    i = skipped;
                    continue;
                }
                char c = all[i];
                if (c == '(' || c == '[') depth++;
                else if (c == ')' || c == ']') depth--;
                else if (c == ',' && depth == 0) {
                    pieces.emplace_back(pieceStart, i);
                    pieceStart = i + 1;
                }
                i++;
            }
            pieces.emplace_back(pieceStart, parenClosePos);

            bool noArguments = pieces.size() == 1 && trimView(all.substr(pieces[0].first, pieces[0].second - pieces[0].first)).empty();
            if (!noArguments) {
                for (const auto& piece : pieces) {
                    size_t s = piece.first;
                    size_t e = piece.second;
                    while (s < e && std::isspace((unsigned char)all[s])) s++;
                    while (e > s && std::isspace((unsigned char)all[e - 1])) e--;
                    if (s == e) {
                        reportError(ErrorInfos::ErrorType::INVALID_ARGUMENTS, column + piece.first, column + piece.first,
                            "empty argument in call to " + functionName);
                        return nullptr;
                    }
                    argumentStringOffsets.emplace_back((int)s, (int)(e - 1));

                    size_t savedStart = vError.column_start;
                    size_t savedEnd = vError.column_end;
                    vError.column_start = column + s;
                    vError.column_end = vError.column_start;
                    OperationNodePtr argument = compileTree(all.substr(s, e - s));
                    vError.column_start = savedStart;
                    vError.column_end = savedEnd;
                    if (!argument)
                        return nullptr;
                    argumentNodes.push_back(argument);
                }
            }

            std::shared_ptr<FunctionNode> node = std::make_shared<FunctionNode>(functionName, argumentStringOffsets, column);
            for (const OperationNodePtr& argument : argumentNodes)
                node->addChild(argument);
            return node;
        }
        case LOGICAL_AND:
            return std::make_shared<LogicalAndOperatorNode>();
        case LOGICAL_OR:
            return std::make_shared<LogicalOrOperatorNode>();
        case FALLBACK:
            return std::make_shared<FallbackNode>();
        case NOT:
            return std::make_shared<NotOperatorNode>();
        case EQUALS:
            return std::make_shared<EqualityOperatorNode>(EqualityOperatorNode::EqualityType::EQUALS);
        case NOT_EQUALS:
            return std::make_shared<EqualityOperatorNode>(EqualityOperatorNode::EqualityType::NOT_EQUALS);
        case LESS_THAN:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::LESS_THAN);
        case GREATER_THAN:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::GREATER_THAN);
        case LESS_THAN_OR_EQUAL:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::LESS_THAN_OR_EQUAL);
        case GREATER_THAN_OR_EQUAL:
            return std::make_shared<ComparisonOperatorNode>(ComparisonOperatorNode::ComparisonType::GREATER_THAN_OR_EQUAL);
        case ADD:
            return std::make_shared<AdditionOperatorNode>(AdditionOperatorNode::AdditionType::ADD);
        case SUBTRACT:
            return std::make_shared<AdditionOperatorNode>(AdditionOperatorNode::AdditionType::SUBTRACT);
        case MULTIPLY:
            return std::make_shared<MultiplicationOperatorNode>(MultiplicationOperatorNode::MultiplicationType::MULTIPLY);
        case DIVIDE:
            return std::make_shared<MultiplicationOperatorNode>(MultiplicationOperatorNode::MultiplicationType::DIVIDE);
        case ACCESS_MEMBER:
        {
            auto node = std::make_shared<AccessNode>(value, column);
            return node->resolved ? node : nullptr;
        }

        default:
            WARNING_MESSAGE("Unsupported token type for operation node conversion");
            return nullptr;
    }
}

struct VulpineScript::Parser {
    const std::vector<Token>& tokens;
    const std::vector<std::pair<int, int>>& positions;
    size_t base;
    size_t i = 0;
    bool failed = false;

    Parser(const std::vector<Token>& t, const std::vector<std::pair<int, int>>& p, size_t b)
        : tokens(t), positions(p), base(b) { }

    bool atEnd() const { return i >= tokens.size(); }
    bool is(Token::TokenType type) const { return !atEnd() && tokens[i].type == type; }
    size_t columnOf(size_t idx) const { return base + positions[idx].first; }

    void error(ErrorInfos::ErrorType type, size_t idx, std::string message)
    {
        if (failed)
            return;
        failed = true;
        size_t start, end;
        if (idx < tokens.size()) {
            start = base + positions[idx].first;
            end = base + positions[idx].second;
        } else {
            start = end = tokens.empty() ? base : base + positions.back().second + 1;
        }
        reportError(type, start, end, std::move(message));
    }

    static int precedence(Token::TokenType type)
    {
        switch (type) {
            case Token::FALLBACK: return 1;
            case Token::LOGICAL_OR: return 2;
            case Token::LOGICAL_AND: return 3;
            case Token::EQUALS:
            case Token::NOT_EQUALS: return 4;
            case Token::LESS_THAN:
            case Token::GREATER_THAN:
            case Token::LESS_THAN_OR_EQUAL:
            case Token::GREATER_THAN_OR_EQUAL: return 5;
            case Token::ADD:
            case Token::SUBTRACT: return 6;
            case Token::MULTIPLY:
            case Token::DIVIDE: return 7;
            default: return -1;
        }
    }

    OperationNodePtr makeNode(size_t idx)
    {
        OperationNodePtr node = tokens[idx].toOperationNode(columnOf(idx));
        if (!node)
            failed = true;
        return node;
    }

    OperationNodePtr parseExpression(int minPrecedence = 1)
    {
        OperationNodePtr lhs = parseUnary();
        if (!lhs)
            return nullptr;

        while (!atEnd()) {
            int p = precedence(tokens[i].type);
            if (p < minPrecedence)
                break;

            size_t opIdx = i++;
            OperationNodePtr rhs = parseExpression(tokens[opIdx].type == Token::FALLBACK ? p : p + 1);
            if (!rhs)
                return nullptr;
            OperationNodePtr node = makeNode(opIdx);
            if (!node)
                return nullptr;
            node->addChild(lhs);
            node->addChild(rhs);
            lhs = node;
        }
        return lhs;
    }

    OperationNodePtr parseUnary()
    {
        if (atEnd()) {
            error(ErrorInfos::ErrorType::SYNTAX_ERROR, i, "expected a value");
            return nullptr;
        }

        if (is(Token::NOT)) {
            i++;
            OperationNodePtr operand = parseUnary();
            if (!operand)
                return nullptr;
            OperationNodePtr node = std::make_shared<NotOperatorNode>();
            node->addChild(operand);
            return node;
        }

        if (is(Token::SUBTRACT)) {

            i++;
            OperationNodePtr operand = parseUnary();
            if (!operand)
                return nullptr;
            OperationNodePtr node = std::make_shared<MultiplicationOperatorNode>(MultiplicationOperatorNode::MULTIPLY);
            node->addChild(operand);
            node->addChild(std::make_shared<FlagValueNode>(Value(-1)));
            return node;
        }

        // if (is(Token::ACCESS_MEMBER)){

        //     i++;
        //     OperationNodePtr operand = parseUnary();
        //     if (!operand)
        //         return nullptr;
        //     OperationNodePtr node = std::make_shared<AccessNode>();
        //     node->addChild(operand);
        //     return node;
        // }

        OperationNodePtr node = parsePrimary();
        while (node && is(Token::ACCESS_MEMBER)) {
            OperationNodePtr access = makeNode(i++);
            if (!access)
                return nullptr;
            access->addChild(node);
            node = access;
        }
        return node;
    }

    OperationNodePtr parseContext(size_t idx)
    {
        std::string_view all(tokens[idx].value);
        size_t column = columnOf(idx);
        auto fail = [&](size_t start, size_t end, std::string message) -> OperationNodePtr {
            failed = true;
            reportError(ErrorInfos::ErrorType::SYNTAX_ERROR, column + start, column + end, std::move(message));
            return nullptr;
        };
        auto trim = [&](size_t& s, size_t& e) {
            while (s < e && std::isspace((unsigned char)all[s])) s++;
            while (e > s && std::isspace((unsigned char)all[e - 1])) e--;
        };

        struct Piece { size_t start, end, colon; };
        std::vector<Piece> pieces;
        size_t pieceStart = 1, colon = npos;
        int depth = 0;
        for (size_t k = 1; k + 1 < all.size();) {
            size_t skipped = skipOpaque(all, k);
            if (skipped == npos)
                break;
            if (skipped != k) {
                k = skipped;
                continue;
            }
            char c = all[k];
            if (c == '(' || c == '[') depth++;
            else if (c == ')' || c == ']') depth--;
            else if (depth == 0 && c == ':' && colon == npos) colon = k;
            else if (depth == 0 && c == ',') {
                pieces.push_back({ pieceStart, k, colon });
                pieceStart = k + 1;
                colon = npos;
            }
            k++;
        }
        pieces.push_back({ pieceStart, all.size() - 1, colon });

        auto node = std::make_shared<ContextNode>();
        node->expectedChildren = (int)pieces.size() + 1;
        for (const Piece& piece : pieces) {
            size_t s = piece.start, e = piece.end;
            trim(s, e);
            if (s == e)
                return fail(0, all.size() - 1, pieces.size() == 1 ? "empty context" : "empty entry");
            const std::string* key = ectxKey().name;
            size_t vs = s, ve = e;
            if (piece.colon != npos) {
                size_t ns = s, ne = piece.colon;
                trim(ns, ne);
                std::string_view name = all.substr(ns, ne - ns);
                if (!name.empty() && name[0] == '~') {
                    name.remove_prefix(1);
                    ns++;
                }
                bool valid = !name.empty() && (std::isalpha((unsigned char)name[0]) || name[0] == '_');
                for (size_t k = 0; valid && k < name.size(); k++) {
                    if (name[k] == '-' && k + 2 < name.size() && name[k + 1] == '-' && isIdentifierChar(name[k + 2])) {
                        k++;
                        continue;
                    }
                    valid = isIdentifierChar(name[k]);
                }
                if (name.empty())
                    return fail(piece.colon, piece.colon, "missing name");
                if (!valid)
                    return fail(ns, ne - 1, "invalid name '" + std::string(name) + "'");
                key = contextKey(name).name;
                vs = piece.colon + 1;
                trim(vs, ve);
                if (vs == ve)
                    return fail(piece.colon, piece.colon, "missing value");
            } else if (pieces.size() > 1)
                return fail(s, e - 1, "expected 'name : value'");
            for (const std::string* other : node->keys)
                if (other == key)
                    return fail(s, e - 1, "duplicate '" + *key + "'");

            size_t savedStart = vError.column_start;
            size_t savedEnd = vError.column_end;
            vError.column_start = column + vs;
            vError.column_end = vError.column_start;
            OperationNodePtr value = compileTree(all.substr(vs, ve - vs));
            vError.column_start = savedStart;
            vError.column_end = savedEnd;
            if (!value) {
                failed = true;
                return nullptr;
            }
            node->keys.push_back(key);
            node->columns.push_back({ (uint32_t)(column + vs), (uint32_t)(column + ve - 1) });
            node->addChild(value);
        }
        return node;
    }

    OperationNodePtr parsePrimary()
    {
        const Token& token = tokens[i];
        switch (token.type) {
            case Token::PARENS_OPEN: {
                size_t openIdx = i++;
                if (is(Token::PARENS_CLOSE)) {
                    error(ErrorInfos::ErrorType::SYNTAX_ERROR, openIdx, "empty parentheses");
                    return nullptr;
                }
                OperationNodePtr inner = parseExpression();
                if (!inner)
                    return nullptr;
                if (!is(Token::PARENS_CLOSE)) {
                    error(ErrorInfos::ErrorType::UNMATCHED_PARENS, atEnd() ? openIdx : i,
                        atEnd() ? "missing ')'" : "expected ')' here");
                    return nullptr;
                }
                i++;
                return inner;
            }
            case Token::IF: {
                size_t ifIdx = i++;
                if (atEnd()) {
                    error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, ifIdx, "missing condition");
                    return nullptr;
                }
                OperationNodePtr condition = parseExpression();
                if (!condition)
                    return nullptr;
                if (!is(Token::THEN)) {
                    error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, atEnd() ? ifIdx : i,
                        "missing 'then'");
                    return nullptr;
                }
                i++;
                OperationNodePtr thenBranch = parseExpression();
                if (!thenBranch)
                    return nullptr;
                OperationNodePtr node = std::make_shared<ConditionalNode>();
                node->addChild(condition);
                node->addChild(thenBranch);
                if (is(Token::ELSE)) {
                    i++;
                    OperationNodePtr elseBranch = parseExpression();
                    if (!elseBranch)
                        return nullptr;
                    node->addChild(elseBranch);
                }
                return node;
            }
            case Token::THEN:
            case Token::ELSE:
                error(ErrorInfos::ErrorType::MALFORMED_IF_STATEMENT, i, "'" + token.value + "' without 'if'");
                return nullptr;
            case Token::PARENS_CLOSE:
                error(ErrorInfos::ErrorType::UNMATCHED_PARENS, i, "unexpected ')'");
                return nullptr;
            case Token::FLAG:
            case Token::FUNCTION: {
                size_t idx = i++;
                return makeNode(idx);
            }
            case Token::CONTEXT: {
                size_t idx = i++;
                OperationNodePtr node = parseContext(idx);
                if (!node)
                    return nullptr;
                if (!is(Token::PARENS_OPEN)) {
                    error(ErrorInfos::ErrorType::SYNTAX_ERROR, atEnd() ? idx : i, "expected '(' after context");
                    return nullptr;
                }
                OperationNodePtr body = parsePrimary();
                if (!body)
                    return nullptr;
                node->addChild(body);
                return node;
            }
            default:
                error(ErrorInfos::ErrorType::SYNTAX_ERROR, i, "missing operand before '" + token.value + "'");
                return nullptr;
        }
    }
};

VulpineScript::OperationNodePtr VulpineScript::buildOperationTree(const std::vector<Token>& tokens, const std::vector<std::pair<int, int>> &tokenPositions)
{
    if (tokens.empty())
        return nullptr;

    Parser parser(tokens, tokenPositions, vError.column_start);
    OperationNodePtr root = parser.parseExpression();
    if (!root || parser.failed)
        return nullptr;

    if (!parser.atEnd()) {
        parser.error(ErrorInfos::ErrorType::SYNTAX_ERROR, parser.i, "unexpected '" + tokens[parser.i].value + "'");
        return nullptr;
    }
    return root;
}

VulpineScript::OperationNodePtr VulpineScript::compileTree(std::string_view expression)
{
    std::vector<Token> tokens;
    std::vector<std::pair<int, int>> tokenPositions;
    if (!tokenize(expression, tokens, tokenPositions) || tokens.empty())
        return nullptr;
    OperationNodePtr root = buildOperationTree(tokens, tokenPositions);
    return root ? foldConstants(root) : nullptr;
}

VulpineScript::OperationNodePtr VulpineScript::foldConstants(const OperationNodePtr& node)
{
    if (node->nodeType == OperationNode::FALLBACK) {
        OperationNodePtr& left = node->children[0];
        OperationNodePtr right = foldConstants(node->children[1]);
        if (!runSilently([&] { left = foldConstants(left); }))
            return right;
        if (dynamic_cast<const FlagValueNode*>(left.get()))
            return left;
        left->parent = node;
        node->children[1] = right;
        right->parent = node;
        return node;
    }

    for (OperationNodePtr& child : node->children) {
        child = foldConstants(child);
        child->parent = node;
    }

    auto isConstant = [](const OperationNodePtr& n) { return dynamic_cast<const FlagValueNode*>(n.get()) != nullptr; };
    auto constant = [](Value v) -> OperationNodePtr { return std::make_shared<FlagValueNode>(std::move(v)); };

    switch (node->nodeType) {
        case OperationNode::VALUE:
        case OperationNode::CONTEXT:
            return node;
        case OperationNode::CONDITIONAL:
            if (!isConstant(node->children[0]))
                return node;
            if (node->children[0]->evaluate().asBool())
                return node->children[1];
            return node->children.size() > 2 ? node->children[2] : constant(Value(std::string()));
        case OperationNode::LOGICAL_AND:
        case OperationNode::LOGICAL_OR:
            if (isConstant(node->children[0])) {
                bool left = node->children[0]->evaluate().asBool();
                bool isAnd = node->nodeType == OperationNode::LOGICAL_AND;
                if (isAnd != left)
                    return constant(Value(left));
            }
            break;
        default:
            break;
    }

    for (const OperationNodePtr& child : node->children)
        if (!isConstant(child))
            return node;
    EvaluationScope scope;
    Value folded = node->evaluate();
    if (FlagData::isArenaType(folded.type))
        return node;
    return constant(std::move(folded));
}

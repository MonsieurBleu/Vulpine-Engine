#include "Flags/Internal.hpp"

void VulpineScript::expandInto(std::string_view text, std::string& out)
{
    const size_t n = text.size();
    size_t lineNumber = 0;
    size_t lineStart = 0;
    size_t lineScan = 0;
    auto updateLine = [&](size_t upTo) {
        for (; lineScan < upTo; lineScan++) {
            if (text[lineScan] == '\n') {
                lineNumber++;
                lineStart = lineScan + 1;
            }
        }
        vError.lineNumber = (int)lineNumber;
    };

    size_t i = 0;
    while (i < n) {
        char c = text[i];

        if (c == '\\' && i + 1 < n) {
            out.append(text.substr(i, 2));
            i += 2;
            continue;
        }

        bool silent = c == '$' && i + 2 < n && text[i + 1] == '!' && (text[i + 2] == '(' || text[i + 2] == '{');
        if (silent || (c == '$' && i + 1 < n && (text[i + 1] == '(' || text[i + 1] == '{'))) {
            updateLine(i);
            size_t column = i - lineStart + 1;
            size_t open = i + (silent ? 2 : 1);
            const char* prefix = silent ? (text[open] == '(' ? "$!(" : "$!{") : (text[open] == '(' ? "$(" : "${");

            size_t close = text[open] == '(' ? findClosingParen(text, open) : text.find('}', open + 1);
            if (close == npos) {
                if (text[open] == '(')
                    reportError(ErrorInfos::ErrorType::UNMATCHED_PARENS, column, open - i + column, std::string("missing ')' for '") + prefix + "'");
                else
                    reportError(ErrorInfos::ErrorType::UNMATCHED_BRACES, column, open - i + column, std::string("missing '}' for '") + prefix + "'");
                out.append(text.substr(i));
                return;
            }

            std::string_view inner = text.substr(open + 1, close - (open + 1));
            std::string value;
            auto produce = [&] {
                if (text[open] == '(') {
                    vError.column_start = column + (open - i) + 1;
                    vError.column_end = vError.column_start;
                    value = evaluate(inner)->as_string();
                } else {
                    std::string name(inner);
                    FlagDataPtr flag = resolveFlag(name);
                    if (flag)
                        value = flag->as_string();
                    else
                        reportError(ErrorInfos::ErrorType::UNKNOWN_FLAG, column, column + (close - i), name);
                }
            };

            if (silent) {
                if (runSilently(produce))
                    out += value;
            } else {
                produce();
                out += value;
            }
            i = close + 1;
            continue;
        }

        out += c;
        i++;
    }
}

std::string VulpineScript::expand(const std::string& text, std::string* filename)
{
    vError.clear();
    vError.fileName = filename;
    vError.lineNumber = 0;
    vError.LineContent = text.c_str();

    std::string out;
    out.reserve(text.size());
    expandInto(text, out);

    vError.LineContent = nullptr;
    vError.fileName = nullptr;
    return out;
}

std::string VulpineScript::expandTemplate(const std::string& text, const ScriptOrigin* origin)
{
    if (templateDepth >= MAX_TEMPLATE_DEPTH) {
        {
            ErrorContextScope scope(text.c_str());
            reportError(ErrorInfos::ErrorType::RECURSION_LIMIT, 0, 0,
                "template flags nested more than " + std::to_string(MAX_TEMPLATE_DEPTH) +
                " levels deep, check for templates that reference each other");
        }
        vError.success = false;
        return "";
    }

    struct DepthGuard {
        DepthGuard() { templateDepth++; }
        ~DepthGuard() { templateDepth--; }
    } guard;
    HookFrameMask mask;

    std::string out;
    bool ok;
    {
        ErrorContextScope scope(text.c_str(), nullptr, origin);
        out.reserve(text.size());
        expandInto(text, out);
        ok = vError.success;
    }
    if (!ok)
        vError.success = false;
    return out;
}

void VulpineScript::parse_string(std::string& str, std::string* filename)
{

    str = expand(str, filename);
}

FlagDataPtr VulpineScript::parse_substring(const std::string& str, size_t idx_start, size_t idx_end)
{
    return evaluate(std::string_view(str).substr(idx_start, idx_end - idx_start));
}

void writeInBuffer(
    char **buffer,
    char **writeHead,
    const char *readHead,
    size_t size,
    size_t & allocated
)
{
    size_t wanted = ((*writeHead)-(*buffer)+size);
    if(wanted > allocated)
    {
        if (allocated == 0)
            allocated = 1;
        while(wanted > allocated) allocated *= 2;

        char *newBuffer = new char[allocated];

        size_t writeHeadPos = (*writeHead)-(*buffer);
        memcpy(newBuffer, *buffer, writeHeadPos);

        delete [] *buffer;
        *writeHead = newBuffer+writeHeadPos;
        *buffer = newBuffer;
    }

    memcpy(*writeHead, readHead, size);
    *writeHead += size;
};

void VulpineScript::parse_string_cstr(char ** input, size_t &len, size_t allocated, std::string* filename)
{
    std::string out = expand(std::string(*input, len), filename);

    char* writeHead = *input;
    writeInBuffer(input, &writeHead, out.c_str(), out.size() + 1, allocated);
    len = out.size();
}

FlagDataPtr VulpineScript::parse_substring_cstr(const char* input, const size_t len, const size_t idx_start, const size_t idx_end)
{
    (void)len;
    return evaluate(std::string_view(input + idx_start, idx_end - idx_start));
}

#include "Flags/Errors.hpp"
#include "Flags/Internal.hpp"

constinit thread_local ErrorInfos vError;

std::string& errorMessageStorage()
{
    thread_local std::string storage;
    return storage;
}

void prepareErrorContext()
{
    LazyErrorScope* scope = lazyErrorScope;
    if (!scope || scope->prepared)
        return;
    scope->prepared = true;
    scope->errorType = vError.errorType;
    scope->fileName = vError.fileName;
    scope->origin = vError.origin;
    scope->lineContent = vError.LineContent;
    scope->lineNumber = vError.lineNumber;
    scope->messageExtra = vError.messageExtra;
    vError.errorType = ErrorInfos::ErrorType::NONE;
    vError.fileName = scope->file;
    vError.origin = scope->contentOrigin;
    vError.LineContent = scope->content;
    vError.lineNumber = 0;
    vError.messageExtra = nullptr;
}

ErrorContextScope::ErrorContextScope(const char* content, std::string* file, const ScriptOrigin* contentOrigin)
    : success(vError.success)
    , errorType(vError.errorType)
    , fileName(vError.fileName)
    , origin(vError.origin)
    , lineContent(vError.LineContent)
    , lineNumber(vError.lineNumber)
    , columnStart(vError.column_start)
    , columnEnd(vError.column_end)
    , messageExtra(vError.messageExtra)
    , lazyScope(lazyErrorScope)
{
    lazyErrorScope = nullptr;
    vError.success = true;
    vError.errorType = ErrorInfos::ErrorType::NONE;
    vError.fileName = file;
    vError.origin = contentOrigin;
    vError.lineNumber = 0;
    vError.LineContent = content;
    vError.column_start = 1;
    vError.column_end = 1;
    vError.messageExtra = nullptr;
}

ErrorContextScope::~ErrorContextScope()
{
    lazyErrorScope = static_cast<LazyErrorScope*>(lazyScope);
    vError.success = success;
    vError.errorType = errorType;
    vError.fileName = fileName;
    vError.origin = origin;
    vError.LineContent = lineContent;
    vError.lineNumber = lineNumber;
    vError.column_start = columnStart;
    vError.column_end = columnEnd;
    vError.messageExtra = messageExtra;
}

namespace flags_internal {

bool failSilenced(ErrorInfos::ErrorType type)
{
    if (ErrorInfos::silenced == 0) [[likely]]
        return false;
    vError.success = false;
    vError.errorType = type;
    return true;
}

void reportError(ErrorInfos::ErrorType type, size_t columnStart, size_t columnEnd, std::string message)
{
    if (failSilenced(type))
        return;
    prepareErrorContext();
    vError.success = false;
    vError.errorType = type;
    vError.column_start = columnStart;
    vError.column_end = columnEnd;
    if (message.empty())
        vError.messageExtra = nullptr;
    else
        vError.setMessage(std::move(message));
    vError.printError();
}

}

void ErrorInfos::clear()
{
    success = true;
    errorType = ErrorType::NONE;
    fileName = nullptr;
    origin = nullptr;
    LineContent = nullptr;
    messageExtra = nullptr;
    lineNumber = -1;
    column_start = 0;
    column_end = 0;
}

namespace {

std::string callerLocation()
{
#ifndef _WIN32
    const auto module = std::filesystem::path(__FILE__).parent_path().filename();
    for (const auto& frame : std::stacktrace::current(1)) {
        std::string file = frame.source_file();
        if (file.empty() || file.starts_with("/usr/") || file.starts_with("../"))
            continue;
        if (std::filesystem::path(file).parent_path().filename() == module)
            continue;
        return file + ":" + std::to_string(frame.source_line());
    }
#endif
    return {};
}

}

std::string ErrorInfos::location(int line) const
{
    if (origin)
        return origin->file + ":" + std::to_string(origin->line + line);
    if (fileName)
        return *fileName + ":" + std::to_string(line + 1);
    return callerLocation();
}

void ErrorInfos::printError() const
{
    if (success || silenced > 0)
        return;

    const std::string extra = messageExtra ? *messageExtra : std::string();
    auto withExtra = [&](const std::string& label) {
        return extra.empty() ? label : label + ": " + extra;
    };

    std::string errorMsg = "Error: ";
    switch (errorType) {
        case ErrorType::UNKNOWN_FLAG:
            errorMsg += "Unknown flag: " + extra;
            break;
        case ErrorType::UNSUPPORTED_OPERATION:
            errorMsg += withExtra("Unsupported operation");
            break;
        case ErrorType::SYNTAX_ERROR:
            errorMsg += withExtra("Syntax error");
            break;
        case ErrorType::UNMATCHED_PARENS:
            errorMsg += withExtra("Unmatched parentheses");
            break;
        case ErrorType::UNMATCHED_BRACES:
            errorMsg += withExtra("Unmatched braces");
            break;
        case ErrorType::UNKNOWN_FUNCTION:
            errorMsg += "Unknown function: " + extra;
            break;
        case ErrorType::FUNCTION_CALL_FAILED:
            errorMsg += withExtra("Function call failed");
            break;
        case ErrorType::INVALID_ARGUMENTS:
            errorMsg += "Invalid argument: " + extra;
            break;
        case ErrorType::MALFORMED_IF_STATEMENT:
            errorMsg += withExtra("Malformed if");
            break;
        case ErrorType::FUNCTION_CALL_ERROR_COUNT:
            errorMsg += withExtra("Wrong argument count");
            break;
        case ErrorType::FUNCTION_CALL_ERROR_TYPE:
            errorMsg += withExtra("Wrong argument type");
            break;
        case ErrorType::INVALID_ASSIGNMENT:
            errorMsg += withExtra("Invalid assignment");
            break;
        case ErrorType::RECURSION_LIMIT:
            errorMsg += withExtra("Recursion too deep");
            break;
        case ErrorType::UNKNOWN_ACCESS : 
            errorMsg += withExtra("Unknown member");
            break;
        case ErrorType::AMBIGUOUS_CALL:
            errorMsg += withExtra("Ambiguous call");
            break;
        default:
            errorMsg += "Unknown error";
            break;
    }

    if (vError.column_start > 0 && LineContent != nullptr)
    {
        int lineIndex = lineNumber > 0 ? lineNumber : 0;
        const char* lineStart = LineContent;
        for (int l = 0; l < lineIndex && *lineStart; lineStart++)
            if (*lineStart == '\n')
                l++;
        const char* lineEnd = std::strchr(lineStart, '\n');
        while (lineEnd && vError.column_start - 1 > size_t(lineEnd - lineStart)) {
            size_t skipped = size_t(lineEnd - lineStart) + 1;
            vError.column_start -= skipped;
            vError.column_end = vError.column_end > skipped ? vError.column_end - skipped : vError.column_start;
            lineStart = lineEnd + 1;
            lineEnd = std::strchr(lineStart, '\n');
            lineIndex++;
        }
        std::string line = lineEnd ? std::string(lineStart, lineEnd) : std::string(lineStart);
        const std::string where = location(lineIndex);

        size_t tabCount = 0;
        for (size_t i = 0; i < vError.column_start - 1 && i < line.length(); i++) {
            if (line[i] == '\t') {
                tabCount++;
            }
        }

        std::string adjustedLine;
        for (char c : line) {
            if (c == '\t') {
                adjustedLine += "    ";
            } else {
                adjustedLine += c;
            }
        }
        line = adjustedLine;
        size_t adjustedColumnStart = vError.column_start + tabCount * 3; // each tab is replaced by 4 spaces, so we add 3 extra spaces
        vError.column_start = adjustedColumnStart;
        size_t adjustedColumnEnd = vError.column_end + tabCount * 3;
        vError.column_end = adjustedColumnEnd;

        std::cerr << TERMINAL_ERROR << "ERROR   |" << TERMINAL_RESET << " While Parsing VulpineScript: " << TERMINAL_INFO << TERMINAL_BOLD << "\"" << line << "\"";
        if (!where.empty())
            std::cerr << TERMINAL_RESET << " at " << TERMINAL_FILENAME << where;
        std::cerr << "\n";
        std::cerr << TERMINAL_ERROR << "        |> " << errorMsg << "\n";
        std::cerr << "           \"" << line << "\"\n            ";
        for (size_t i = 0; i < vError.column_start - 1; i++) {
            std::cerr << " ";
        }
        std::cerr << "^";

        if (vError.column_end > vError.column_start)
        {
            for (size_t i = vError.column_start + 1; i < vError.column_end; i++) {
                std::cerr << "~";
            }
        }
        std::cerr << "\n\n";

        std::cerr << TERMINAL_RESET;
    }
    else
    {

        std::cerr << TERMINAL_ERROR << "ERROR   |" << TERMINAL_RESET << " While Parsing VulpineScript";
        const std::string where = location(lineNumber > 0 ? lineNumber : 0);
        if (!where.empty())
            std::cerr << " at " << TERMINAL_FILENAME << where << TERMINAL_RESET;
        std::cerr << "\n" << TERMINAL_ERROR << "        |> " << errorMsg << "\n\n" << TERMINAL_RESET;
    }
}

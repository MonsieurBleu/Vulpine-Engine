#pragma once

#include "AssetManager.hpp"
#include "Globals.hpp"
#include "MappedEnum.hpp"
#include "Scripting/ScriptInstance.hpp"
#include "Utils.hpp"
#include <functional>
#include <initializer_list>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <nlohmann/json_fwd.hpp>

#include <User/StructureBinding.hpp>

struct ScriptOrigin {
    std::string file;
    int line = 1;
};
using ScriptOriginPtr = std::shared_ptr<const ScriptOrigin>;

ScriptOriginPtr& loadingOrigin();

struct ScriptOriginScope {
    ScriptOriginPtr previous;
    ScriptOriginScope(ScriptOriginPtr origin) : previous(std::move(loadingOrigin())) { loadingOrigin() = std::move(origin); }
    ~ScriptOriginScope() { loadingOrigin() = std::move(previous); }
    ScriptOriginScope(const ScriptOriginScope&) = delete;
    ScriptOriginScope& operator=(const ScriptOriginScope&) = delete;
};

std::string& errorMessageStorage();

extern constinit thread_local
    struct ErrorInfos
    // #elif defined(__GNUC__)
    // thread_local static struct ErrorInfos
    // #endif
    {
        bool success;
        enum class ErrorType {
            NONE,
            UNKNOWN_FLAG,
            UNSUPPORTED_OPERATION,
            SYNTAX_ERROR,
            UNMATCHED_PARENS,
            UNMATCHED_BRACES,
            UNKNOWN_FUNCTION,
            FUNCTION_CALL_FAILED,
            INVALID_ARGUMENTS,
            MALFORMED_IF_STATEMENT,
            FUNCTION_CALL_ERROR_COUNT,
            FUNCTION_CALL_ERROR_TYPE,
            INVALID_ASSIGNMENT,
            RECURSION_LIMIT,
            UNKNOWN_ACCESS,
            AMBIGUOUS_CALL
        } errorType;

        std::string* fileName;
        const ScriptOrigin* origin;

        const char* LineContent;
        int lineNumber;
        size_t column_start;
        size_t column_end;
        std::string* messageExtra;

        static inline thread_local int silenced = 0;

        constexpr ErrorInfos() : success(true), errorType(ErrorType::NONE), fileName(nullptr), origin(nullptr), LineContent(nullptr), lineNumber(-1), column_start(0), column_end(0), messageExtra(nullptr) {}

        void setMessage(std::string message)
        {
            errorMessageStorage() = std::move(message);
            messageExtra = &errorMessageStorage();
        }

        void clear();
        void printError() const;
        std::string location(int line) const;
    }
vError
;

struct ErrorContextScope {
    bool success;
    ErrorInfos::ErrorType errorType;
    std::string* fileName;
    const ScriptOrigin* origin;
    const char* lineContent;
    int lineNumber;
    size_t columnStart;
    size_t columnEnd;
    std::string* messageExtra;
    void* lazyScope;

    ErrorContextScope(const char* content, std::string* fileName = nullptr, const ScriptOrigin* origin = nullptr);
    ~ErrorContextScope();
    ErrorContextScope(const ErrorContextScope&) = delete;
    ErrorContextScope& operator=(const ErrorContextScope&) = delete;
};

void prepareErrorContext();

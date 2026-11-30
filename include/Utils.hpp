#ifndef UTILS_HPP
#define UTILS_HPP

#include <iostream>
#include <iomanip>

#include <string>
#include <chrono>
#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

#include "MappedEnum.hpp"

#include "Logging.hpp"

#define PRINTVAR(v) "\n\t", #v, " : ", v

#ifdef _WIN32
    #include <shlwapi.h>
    #define STR_CASE_STR(str1, str2) StrStrIA(str1, str2)
#else
    #define STR_CASE_STR(str1, str2) strcasestr(str1, str2)
#endif

enum ThreadID : int
{
    THREAD_ID_UNDEFINED = -1,
    THREAD_ID_MAIN = 0,
    THREAD_ID_RP3D_MAIN = 1,
    THREAD_ID_JOLT_MAIN = 2,
    THREAD_ID_NAVMESH_BUILD = 3,
    THREAD_ID_NAVMESH_QUERY = 4,
};

#ifdef __clang__
inline thread_local int currentThreadID = THREAD_ID_UNDEFINED;
#elif defined(__GNUC__)
static inline thread_local int currentThreadID = THREAD_ID_UNDEFINED;
#endif


// glm print overloads
std::ostream& operator<<(std::ostream& os, const glm::vec2& u);
std::ostream& operator<<(std::ostream& os, const glm::vec3& u);
std::ostream& operator<<(std::ostream& os, const glm::vec4& u);

std::ostream& operator<<(std::ostream& os, const glm::ivec2& u);
std::ostream& operator<<(std::ostream& os, const glm::ivec3& u);
std::ostream& operator<<(std::ostream& os, const glm::ivec4& u);

std::ostream& operator<<(std::ostream& os, const glm::uvec2& u);
std::ostream& operator<<(std::ostream& os, const glm::uvec3& u);
std::ostream& operator<<(std::ostream& os, const glm::uvec4& u);

std::ostream& operator<<(std::ostream& os, const glm::mat2& u);
std::ostream& operator<<(std::ostream& os, const glm::mat3& u);
std::ostream& operator<<(std::ostream& os, const glm::mat4& u);

std::ostream& operator<<(std::ostream& os, const glm::quat& u);

/// LOGGING


#define FILE_ERROR_MESSAGE(filename, ...) { \
    Logger::fileError(filename, __VA_ARGS__); \
}

#define WARNING_MESSAGE(...) { \
    Logger::warn(__VA_ARGS__); \
}

#define ERROR_MESSAGE(...) { \
    Logger::error(__VA_ARGS__); \
}

#define NOTIF_MESSAGE(...) { \
    Logger::info(__VA_ARGS__); \
}

// also adding a macro called info cause I never remember it's called notif in this engine :(
#define INFO_MESSAGE(...) { \
    Logger::info(__VA_ARGS__); \
}

#define DEBUG_MESSAGE(...) { \
    Logger::debug(__VA_ARGS__); \
}

#define _DEBUG_PRINT_VARIABLE(x)  \
    #x, ": ", x, " ", \


#define DEBUG_PRINT_VARIABLES(...) { \
    __VA_OPT__(DEBUG_MESSAGE(MAPGEN_FOR_EACH(_DEBUG_PRINT_VARIABLE, __VA_ARGS__) "")); \
}


/// TERMINAL
#ifdef _WIN32
    // #include <shlwapi.h>
    // #define strcasestr StrStrI
    #include <string.h>
#endif

/// FILES
/*
    TODO : replace with a faster version, using C functions (like in readOBJ)
*/
std::string readFile(const std::string& filePath);
std::string getFileExtension(const std::string &fileName);
const char* getFileExtensionC(const char* fileName);


/// CHRONO
typedef std::chrono::high_resolution_clock clockmicro;
typedef std::chrono::duration<float, std::milli> duration;

void startbenchrono();
void endbenchrono();
uint64_t GetTimeMs();

double Get_delta_time();

/// HEAP CORRUPTION
void checkHeap();

/// VECTORS

// #include <glm/glm.hpp>
// #include <glm/gtx/string_cast.hpp>

// std::ostream& operator<<(std::ostream& os, const glm::vec2& u)
// {
//     os << "vec2(" << u.x << ", " << u.y << ")";
//     return os;
// };

// #include <glm/glm.hpp>

// std::ostream& operator<<(std::ostream& os, const glm::vec3& u)
// {
//     os << "vec3(" << u.x << ", " << u.y << ", " << u.z << ")";
//     return os;
// };

// std::ostream& operator<<(std::ostream& os, const glm::vec4& u)
// {
//     os << "vec2(" << u.x << ", " << u.y << ", " << u.z << ", " << u.w << ")";
//     return os;
// };


// template<typename genType>
// std::ostream& operator<<(std::ostream& out, const genType& g)
// {
//     return out << glm::to_string(g);
// }

std::string getFileNameFromPath(const char *path);
std::string getNameOnlyFromPath(const char *path);

void replace(std::string &str, const std::string &substr, const std::string &newsubstr);

inline constexpr double fromDayMonth(int day, int month)
{
    return (day + (month - 1) * 30) / 365.0 + 0.25;
}

bool fileExists(const char *path);

// rgba user defined literal
// source: https://stackoverflow.com/questions/66813961/c-constexpr-constructor-for-colours
namespace colours
{
struct Colour
{
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t a;

    constexpr operator glm::vec3() const
    {
        return {r / 255.0f, g / 255.0f, b / 255.0f};
    }
    constexpr operator glm::vec4() const
    {
        return {r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f};
    }
};

// helper to display values
std::ostream inline &operator<<(std::ostream &os, const Colour &c)
{
    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << '{' << std::setw(2) << static_cast<int>(c.r) << ',' << std::setw(2)
        << static_cast<int>(c.g) << ',' << std::setw(2) << static_cast<int>(c.b) << ',' << std::setw(2)
        << static_cast<int>(c.a) << '}';
    return os << oss.str();
}

// decode a nibble
constexpr inline std::uint8_t nibble(char n)
{
    if (n >= '0' && n <= '9')
        return n - '0';
    return n - 'a' + 10;
}

// decode a byte
constexpr inline std::uint8_t byte(const char *b)
{
    return nibble(b[0]) << 4 | nibble(b[1]);
}

// User-defined literals - These don't care if you start with '#' or
// if the strings have the correct length.

constexpr int roff = 1; // offsets in C strings
constexpr int goff = 3;
constexpr int boff = 5;
constexpr int aoff = 7;

namespace literals
{
constexpr Colour inline operator""_rgb(const char *s, std::size_t)
{
    return {byte(s + roff), byte(s + goff), byte(s + boff), 0xff};
}

constexpr Colour inline operator""_rgba(const char *s, std::size_t)
{
    return {byte(s + roff), byte(s + goff), byte(s + boff), byte(s + aoff)};
}
}
} // namespace colours

using namespace colours::literals;

namespace EngineLitterals
{

struct StrHex
{
    uint64_t num;

    constexpr operator uint8_t()
    {
        return (uint8_t)num;
    }

    constexpr operator uint16_t()
    {
        return (uint16_t)num;
    }

    constexpr operator uint32_t()
    {
        return (uint32_t)num;
    }

    constexpr operator uint64_t()
    {
        return (uint64_t)num;
    }
};

namespace litterals
{
    constexpr StrHex inline operator""_hex(const char *s, std::size_t size)
    {
        switch (size)
        {
            case 0:
                return {};
            case 1:
                return {(uint64_t)s[0]};
            case 2:
                return {(uint64_t)(s[0]) | (uint64_t)(s[1]) << 8};
            case 3:
                return {(uint64_t)(s[0]) | (uint64_t)(s[1]) << 8 | (uint64_t)(s[2]) << 16};
            default:
                return {(uint64_t)(s[0]) | (uint64_t)(s[1]) << 8 | (uint64_t)(s[2]) << 16 | (uint64_t)(s[3]) << 24};
        }
    }
};

} // namespace EngineLitterals

using namespace EngineLitterals::litterals;

inline void str2lower(char* s) {
    for (; *s; ++s) *s = tolower(*s);
}

inline void str2upper(char* s) {
    for (; *s; ++s) *s = toupper(*s);
}

inline bool isInteger(const std::string& s, int& value) {
    if (s.empty() || ((!isdigit(s[0])) && (s[0] != '-') && (s[0] != '+'))) return false;

    char* p;
    value = strtol(s.c_str(), &p, 10);

    return (*p == 0);
}

inline bool isFloat(const std::string& s, float& value) {
    if (s.empty() || ((!isdigit(s[0])) && (s[0] != '-') && (s[0] != '+') && (s[0] != '.'))) return false;

    char* p;
    value = strtof(s.c_str(), &p);

    return (*p == 0);
}

// cool variadric min & max wrappers for multi argument min/max
template <typename T>
inline constexpr T minN(T arg0, T arg1)
{
    return glm::min(arg0, arg1);
}

template <typename T, typename... Args>
inline constexpr T minN(T arg0, T arg1, Args... args)
{
    return glm::min(arg0, minN(arg1, args...));
}

template <typename T>
inline constexpr T maxN(T arg0, T arg1)
{
    return glm::max(arg0, arg1);
}

template <typename T, typename... Args>
inline constexpr T maxN(T arg0, T arg1, Args... args)
{
    return glm::max(arg0, maxN(arg1, args...));
}

void angleVectors(const glm::vec3& angles, glm::vec3& forward, glm::vec3& right, glm::vec3& up);

void ensureNonZeroVectorComponents(glm::vec3& v);

// get a specific line from a string, lines are 0-indexed and separated by '\n'. 
// assumes a null-terminated string.
// returns empty string if line not found
std::string getLineFromString(const char* str, size_t line);

namespace 
{
template <std::size_t N, typename T>
inline constexpr std::array<T, N> _make_full_array(const T& value)
{
    std::array<T, N> a;
    a.fill(value);
    return a;
}
}

// creates a static sized std array of size N initialized with the value V
// this is equivalent to making a brace initialized list of the same size but should allow automatic resizing
// usage: std::array<type, size> = make_full_array<size, value>;
//
// NOTE: this is a so called "constexpr templated variable" which I didn't even know was possible before this
template <std::size_t N, auto V>
inline constexpr std::array<decltype(V), N> make_full_array = _make_full_array<N>(V);

// unsatisfying solution to generate a filled c-style array, uses the gnu range designator which is valid c++ in clang and only in clang...
// if we ever want to make the engine gcc or msvc compatible we'll have to figure out another solution ig
#define FILLED_C_ARRAY(N, V) { [0 ... (N) - 1] = V }

// for when we replace \ escapes in parsed text
static constexpr char escapeReplaceToken = '\x07'; // bell !! yay bell !!!

#endif
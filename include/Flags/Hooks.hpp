#pragma once

#include "FlagData.hpp"

struct HookPriority {
    static constexpr int Base = -100;
    static constexpr int VeryHigh = Base;
    static constexpr int Additive = 0;
    static constexpr int High = Additive;
    static constexpr int Multiplicative = 100;
    static constexpr int Low = Multiplicative;
    static constexpr int Override = 200;
    static constexpr int VeryLow = Override;
    static constexpr int Default = High;

    static bool parse(std::string_view text, int& out);
    static std::string name(int priority);
};

#pragma once
#include <Arduino.h>
#include <span>
#include <string_view>

namespace markov
{
    extern const std::size_t SID_BEGIN;
    extern const std::size_t WID_END;

    extern const std::span<const std::string_view> VOCABULARY;
    extern const std::span<const std::span<const std::size_t>> STATES;
    extern const std::span<const std::span<const std::size_t>> CHAIN;
} // namespace markov

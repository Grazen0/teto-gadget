#pragma once
#include "generated/markov.hpp"
#include <Arduino.h>
#include <span>

namespace markov
{
    // buf must be at least max_width bytes long
    std::string_view generate(std::span<char> buf);

} // namespace markov

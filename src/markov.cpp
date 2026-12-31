#include "markov.hpp"
#include "generated/markov.hpp"
#include <Arduino.h>
#include <cstddef>
#include <cstring>
#include <span>

namespace
{
    std::size_t choose_next(std::size_t wid)
    {
        std::size_t idx = random(0, markov::CHAIN[wid].size());
        return markov::CHAIN[wid][idx];
    }
} // namespace

namespace markov
{
    std::string_view generate(std::span<char> buf)
    {
        std::size_t len = 0;
        std::size_t wid = WID_BEGIN;

        while (true) {
            wid = choose_next(wid);
            if (wid == WID_END)
                break;

            std::string_view word = VOCABULARY[wid];

            if (len != 0) {
                if (len + 1 > buf.size())
                    break;

                buf[len++] = ' ';
            }

            if (len + word.size() > buf.size())
                break;

            std::ranges::copy(word, buf.subspan(len).begin());
            len += word.size();
        }

        return std::string_view{buf.data(), len};
    }
} // namespace markov

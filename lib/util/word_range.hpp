#pragma once
#include <Arduino.h>
#include <cctype>
#include <string_view>

class word_range {
private:
    std::string_view sv;

public:
    class sentinel {};

    class iterator {
    private:
        std::string_view sv;
        std::size_t cur = 0;
        std::string_view word;

        constexpr void advance()
        {
            while (cur < sv.size() && std::isspace(sv[cur]))
                ++cur;

            if (cur == sv.size()) {
                word = {};
                return;
            }

            std::size_t begin = cur;

            while (cur < sv.size() && !std::isspace(sv[cur]))
                ++cur;

            word = sv.substr(begin, cur - begin);
        }

    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = std::string_view;
        using reference = value_type;

        constexpr explicit iterator(std::string_view sv)
            : sv{sv}
        {
            advance();
        }

        reference operator*() const
        {
            return word;
        }

        iterator &operator++()
        {
            advance();
            return *this;
        }

        void operator++(int)
        {
            ++(*this);
        }

        constexpr bool operator==(sentinel)
        {
            return word.empty();
        }
    };

    explicit word_range(std::string_view sv)
        : sv{sv}
    {
    }

    constexpr auto begin() const
    {
        return iterator{sv};
    }

    constexpr auto end() const
    {
        return sentinel{};
    }
};

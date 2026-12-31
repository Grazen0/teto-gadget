#include "esp32-hal.h"
#include "generated/bitmaps.hpp"
#include "inplace_vector.hpp"
#include "markov.hpp"
#include "word_range.hpp"
#include <Adafruit_SH110X.h>
#include <Arduino.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <span>
#include <string_view>

namespace
{
    constexpr uint64_t BAUD_RATE = 115200;

    constexpr uint8_t BTN_PIN = 15;

    constexpr uint8_t OLED_ADDR = 0x3C;

    constexpr uint16_t SCREEN_WIDTH = 128;
    constexpr uint16_t SCREEN_HEIGHT = 64;

    static Adafruit_SH1106G display{SCREEN_WIDTH, SCREEN_HEIGHT};

    // hardcoded because they're magic numbers in the library source code
    constexpr int16_t FONT_WIDTH = 6;
    constexpr int16_t FONT_HEIGHT = 8;

    // checked against actual bitmap dimensions with assert()
    const uint16_t TETO_WIDTH = 64;
    const uint16_t TETO_HEIGHT = 64;

    const auto TETOS = std::to_array({TETO_1, TETO_2});

    constexpr uint16_t MESSAGE_WIDTH = 64;
    constexpr uint16_t MESSAGE_X = SCREEN_WIDTH - MESSAGE_WIDTH;

    constexpr uint16_t BG_COLOR = SH110X_WHITE;
    constexpr uint16_t FG_COLOR = SH110X_BLACK;

    constexpr uint16_t MAX_LINE_SIZE = MESSAGE_WIDTH / FONT_WIDTH;
    constexpr uint16_t MAX_LINES = SCREEN_HEIGHT / FONT_HEIGHT;

    template<std::size_t N>
    using inplace_string = inplace_vector<char, N>;

    template<std::size_t S, std::size_t N>
    using inplace_strings = inplace_vector<inplace_string<S>, N>;

    template<std::size_t S, std::size_t N>
    void format_text(std::string_view text, inplace_strings<S, N> &lines)

    {
        lines.clear();
        lines.emplace_back();

        for (auto word : word_range{text}) {
            auto *dest = &lines.back();

            if (word.size() > dest->capacity())
                word = word.substr(0, dest->capacity());

            if (!dest->empty()) {
                // add a space
                if (dest->full()) {
                    lines.emplace_back();
                    dest = &lines.back();
                } else {
                    dest->emplace_back(' ');
                }
            }

            if (dest->size() + word.size() > dest->capacity()) {
                lines.emplace_back();
                dest = &lines.back();
            }

            std::ranges::copy(word, std::back_inserter(*dest));
        }
    }

    void print_message(std::string_view text)
    {
        static inplace_strings<MAX_LINE_SIZE, MAX_LINES> lines{};

        format_text(text, lines);

        uint16_t height = FONT_HEIGHT * lines.size();
        uint16_t base = (SCREEN_HEIGHT - height) / 2;

        display.fillRect(MESSAGE_X, 0, MESSAGE_WIDTH, SCREEN_HEIGHT, BG_COLOR);
        display.setTextSize(1);
        display.setTextColor(FG_COLOR);
        display.setTextWrap(false);
        display.setCursor(MESSAGE_X, base);

        for (auto [i, line] : std::views::enumerate(lines)) {
            uint16_t line_width = FONT_WIDTH * line.size();
            uint16_t line_x = MESSAGE_X + ((MESSAGE_WIDTH - line_width) / 2);
            uint16_t line_y = base + (FONT_HEIGHT * i);

            display.setCursor(line_x, line_y);
            display.write(line.data(), line.size());
        }
    }

    void new_message()
    {
        static std::array<char, 40> message_buf{};
        auto message = markov::generate(message_buf);

        print_message(message);
        display.display();
    }

    class task {
    public:
        using time = unsigned long;
        using runner = void (*)();

    private:
        time m_last_ms = 0;
        time m_interval_ms;
        runner m_runner;

    public:
        task(time interval_ms, runner runner)
            : m_interval_ms{interval_ms},
              m_runner{runner}
        {
        }

        bool execute(time now)
        {
            if (now - m_last_ms < m_interval_ms)
                return false;

            m_runner();
            m_last_ms = now;
            return true;
        }
    };

    constexpr std::size_t MAX_TASKS = 3;
    static inplace_vector<task, MAX_TASKS> tasks{};

    void animate_teto()
    {
        static std::size_t cur = 0;

        display.fillRect(0, 0, TETO_WIDTH, TETO_HEIGHT, BG_COLOR);
        display.drawBitmap(0, 0, TETOS[cur].data(), TETO_WIDTH, TETO_HEIGHT,
                           FG_COLOR);
        display.display();

        ++cur;
        if (cur == TETOS.size())
            cur = 0;
    }

    void check_btn()
    {
        static int last_val = 1;
        int val = digitalRead(BTN_PIN);
        if (val == last_val)
            return;

        last_val = val;
        if (val == LOW)
            new_message();
    }

} // namespace

void setup()
{
    assert(TETO_1_WIDTH == TETO_WIDTH);
    assert(TETO_1_HEIGHT == TETO_HEIGHT);
    assert(TETO_2_WIDTH == TETO_WIDTH);
    assert(TETO_2_HEIGHT == TETO_HEIGHT);

    Serial.begin(BAUD_RATE);
    pinMode(BTN_PIN, INPUT_PULLUP);
    randomSeed(analogRead(0));

    display.begin(OLED_ADDR, true);
    display.fillScreen(BG_COLOR);
    new_message();

    tasks.emplace_back(500, animate_teto);
    tasks.emplace_back(20, check_btn);
}

void loop()
{
    auto now = millis();
    for (auto &task : tasks)
        task.execute(now);
}

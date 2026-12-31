#include "generated/bitmaps.hpp"
#include "inplace_vector.hpp"
#include "markov.hpp"
#include "task_manager.hpp"
#include "word_range.hpp"
#include <Adafruit_SH110X.h>
#include <Arduino.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>
#include <string_view>

namespace
{
    constexpr uint64_t BAUD_RATE = 115200;

    constexpr uint8_t BTN_PIN = 15;

    constexpr uint8_t OLED_ADDR = 0x3C;

    constexpr uint16_t SCREEN_WIDTH = 128;
    constexpr uint16_t TEXT_HEIGHT = 64;

    static Adafruit_SH1106G display{SCREEN_WIDTH, TEXT_HEIGHT};

    // hardcoded because they're magic numbers in the library source code
    constexpr int16_t FONT_WIDTH = 6;
    constexpr int16_t FONT_HEIGHT = 8;

    // checked against actual bitmap dimensions with assert()
    constexpr uint16_t TETO_WIDTH = 64;
    constexpr uint16_t TETO_HEIGHT = 64;

    const auto TETOS = std::to_array({TETO_1, TETO_2});

    constexpr uint16_t TEXT_WIDTH = 64;
    constexpr uint16_t TEXT_X = SCREEN_WIDTH - TEXT_WIDTH;

    constexpr uint16_t BG_COLOR = SH110X_WHITE;
    constexpr uint16_t FG_COLOR = SH110X_BLACK;

    constexpr uint16_t MAX_LINE_SIZE = TEXT_WIDTH / FONT_WIDTH;
    constexpr uint16_t MAX_LINES = TEXT_HEIGHT / FONT_HEIGHT;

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

    static inplace_strings<MAX_LINE_SIZE, MAX_LINES> lines{};

    constexpr std::size_t MAX_TASKS = 4;
    static task_manager<MAX_TASKS> task_mgr{};

    static std::size_t cur_line;
    static std::size_t cur_char;

    constexpr decltype(task_mgr)::time SCROLL_SPEED = 75;
    constexpr decltype(task_mgr)::time SCROLL_SPEED_VAR = 50;

    auto generate_scroll_delay()
    {
        return random(SCROLL_SPEED - SCROLL_SPEED_VAR,
                      SCROLL_SPEED + SCROLL_SPEED_VAR);
    }

    void reset_scroll()
    {
        cur_line = 0;
        cur_char = 0;
    }

    void scroll_text()
    {
        while (cur_line < lines.size() && cur_char == lines[cur_line].size()) {
            ++cur_line;
            cur_char = 0;
        }

        if (cur_line == lines.size())
            return;

        uint16_t height = FONT_HEIGHT * lines.size();
        uint16_t base = (TEXT_HEIGHT - height) / 2;

        auto &line = lines[cur_line];

        uint16_t line_width = FONT_WIDTH * line.size();
        uint16_t char_x =
            TEXT_X + ((TEXT_WIDTH - line_width) / 2) + (FONT_WIDTH * cur_char);
        uint16_t char_y = base + (FONT_HEIGHT * cur_line);

        display.setCursor(char_x, char_y);
        display.print(line[cur_char++]);
        display.display();

        task_mgr.add_oneshot(generate_scroll_delay(), scroll_text);
    }

    bool new_message()
    {
        constexpr std::size_t MAX_MESSAGE_LEN = 64;
        static std::array<char, MAX_MESSAGE_LEN> message_buf{};

        if (cur_line < lines.size())
            return false;

        auto text = markov::generate(message_buf);
        format_text(text, lines);

        display.fillRect(TEXT_X, 0, TEXT_WIDTH, TEXT_HEIGHT, BG_COLOR);
        reset_scroll();
        scroll_text();
        return true;
    }

    void animate_teto()
    {
        static std::size_t cur = 0;

        display.fillRect(0, 0, TETO_WIDTH, TETO_HEIGHT, BG_COLOR);
        display.drawBitmap(0, 0, TETOS[cur].data(), TETO_WIDTH, TETO_HEIGHT,
                           FG_COLOR);
        display.display();

        if (++cur == TETOS.size())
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

    display.begin(OLED_ADDR, true);
    display.fillScreen(BG_COLOR);
    display.setTextSize(1);
    display.setTextColor(FG_COLOR);
    display.setTextWrap(false);

    new_message();

    task_mgr.add_periodic(500, animate_teto, true);
    task_mgr.add_periodic(20, check_btn, true);
}

void loop()
{
    task_mgr.tick();
}

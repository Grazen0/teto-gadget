#include "generated/bitmaps.hpp"
#include "generated/markov.hpp"
#include <Adafruit_SH110X.h>
#include <Arduino.h>
#include <cstdint>

namespace
{
    constexpr uint64_t BAUD_RATE = 115200;

    constexpr uint16_t SCREEN_WIDTH = 128;
    constexpr uint16_t SCREEN_HEIGHT = 64;

    constexpr uint8_t OLED_ADDR = 0x3C;
    constexpr uint8_t OLED_SDA = 2;
    constexpr uint8_t OLED_SCL = 4;
    constexpr int16_t OLED_RESET = -1;

    Adafruit_SH1106G display{SCREEN_WIDTH, SCREEN_HEIGHT};

    // hardcoded because they're magic numbers in the library source code
    constexpr int16_t FONT_WIDTH = 6;
    constexpr int16_t FONT_HEIGHT = 8;

    const uint16_t LYRICS_WIDTH = SCREEN_WIDTH - TETO_1_WIDTH;
    const uint16_t LYRICS_X = SCREEN_WIDTH - LYRICS_WIDTH;
    const uint16_t MAX_CHARS_PER_ROW = LYRICS_WIDTH / FONT_WIDTH;

    class WordIterator {
    private:
        const char *str;
        const char *cur;

    public:
        explicit WordIterator(const char str[])
            : str{str},
              cur{str}
        {
        }

        void reset()
        {
            cur = str;
        }

        const char *next(unsigned int &sz)
        {
            while (*cur && std::isspace(*cur))
                ++cur;

            if (!*cur)
                return nullptr;

            const char *retval = cur;

            sz = 0;
            while (*cur && !std::isspace(*cur)) {
                ++sz;
                ++cur;
            }

            return retval;
        }
    };

    void print_lyrics(const char str[])
    {

        WordIterator iter{str};
        unsigned int word_size = 0;
        uint16_t n_rows = 1;
        uint16_t cur_width = 0;

        bool first = true;
        while (iter.next(word_size) != nullptr) {
            if (first) {
                first = false;
            } else {
                cur_width += FONT_WIDTH; // add a space

                if (cur_width > LYRICS_WIDTH) {
                    cur_width = 0;
                    ++n_rows;
                }
            }

            unsigned int eff_size = std::min(
                word_size, static_cast<unsigned int>(MAX_CHARS_PER_ROW));

            cur_width += FONT_WIDTH * eff_size;
            if (cur_width > LYRICS_WIDTH) {
                cur_width -= LYRICS_WIDTH;
                ++n_rows;
            }
        }

        uint16_t height = n_rows * FONT_HEIGHT;

        display.fillRect(LYRICS_X, 0, LYRICS_WIDTH, SCREEN_HEIGHT,
                         SH110X_WHITE);
        display.setTextSize(1);
        display.setTextColor(SH110X_BLACK);
        display.setTextWrap(false);
        display.setCursor(LYRICS_X, (SCREEN_HEIGHT - height) / 2);

        first = true;
        iter.reset();
        while (auto *word = iter.next(word_size)) {
            if (first) {
                first = false;
            } else {
                display.print(' ');

                if (display.getCursorX() > SCREEN_WIDTH) {
                    display.setCursor(LYRICS_X,
                                      display.getCursorY() + FONT_HEIGHT);
                }
            }

            unsigned int eff_size = std::min(
                word_size, static_cast<unsigned int>(MAX_CHARS_PER_ROW));

            if (display.getCursorX() + FONT_WIDTH * eff_size > SCREEN_WIDTH) {
                display.setCursor(LYRICS_X, display.getCursorY() + FONT_HEIGHT);
            }

            display.print(String{word, word_size});
        }
    }

    size_t choose_next(size_t word)
    {
        size_t idx = esp_random() % CHAIN_SIZE[word];
        return CHAIN[word][idx];
    }

} // namespace

constexpr size_t MAX_WIDTH = 40;

char buf[MAX_WIDTH];

void setup()
{
    Serial.begin(BAUD_RATE);
    display.begin(OLED_ADDR, true);

    display.fillScreen(SH110X_WHITE);

    size_t len = 0;
    size_t word = WID_BEGIN;

    while (true) {
        word = choose_next(word);
        if (word == WID_END)
            break;

        size_t wlen = strlen(VOCABULARY[word]);
        if (len + 1 + wlen > MAX_WIDTH)
            break;

        if (len != 0)
            buf[len++] = ' ';

        memcpy(buf + len, VOCABULARY[word], wlen);
        len += wlen;
    }

    print_lyrics(buf);
    display.display();
}

void loop()
{
    display.fillRect(0, 0, TETO_1_WIDTH, TETO_1_HEIGHT, SH110X_WHITE);
    display.drawBitmap(0, 0, TETO_1, TETO_1_WIDTH, TETO_1_HEIGHT, SH110X_BLACK);
    display.display();
    delay(500);

    display.fillRect(0, 0, TETO_2_WIDTH, TETO_2_HEIGHT, SH110X_WHITE);
    display.drawBitmap(0, 0, TETO_2, TETO_2_WIDTH, TETO_2_HEIGHT, SH110X_BLACK);
    display.display();
    delay(500);
}

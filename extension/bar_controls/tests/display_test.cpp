#include <opxy/bar_controls_view.hpp>
#include <cassert>
#include <cstring>
#include <initializer_list>

struct Pixels {
    unsigned buffer[220][480];
    unsigned calls;
    void span(int x0, int x1, int y, unsigned color) {
        assert(x0 >= 0 && x0 <= x1 && x1 < 480 && y >= 0 && y < 220);
        ++calls;
        for (int x = x0; x <= x1; ++x) buffer[y][x] = color;
    }
    void check_bounds(int left, int top, int right, int bottom) const {
        for (int y = 0; y < 220; ++y)
            for (int x = 0; x < 480; ++x)
                assert(bool(buffer[y][x]) == (left <= x && x <= right && top <= y && y <= bottom));
    }
};

static Pixels pixels;
static const char* const patterns[8] = {
    "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001010010010", "111101111101111"
};

void check_glyph(int cx, int cy, unsigned number, unsigned ink, unsigned background) {
    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 6; ++x) {
            const bool on = patterns[number - 1][(y/2)*3 + x/2] == '1';
            assert(pixels.buffer[cy - 5 + y][cx - 3 + x] == (on ? ink : background));
        }
}

int main() {
    for (unsigned first : {0u, 41u, 42u, 67u, 81u})
        for (unsigned second : {0u, 42u, 67u, 81u})
            for (unsigned flags = 0; flags < 4; ++flags)
                assert(bar_controls::visible(first, second, flags & 1, flags & 2) ==
                    (flags == 1 && first != 42 && first != 67 && second != 42 && second != 67));

    for (unsigned n = 0; n <= 9; ++n)
        for (unsigned page = 0; page < 9; ++page) {
            const auto v = bar_controls::view(n, page);
            const bool valid = n >= 1 && n <= 8 && page < n;
            assert(v.number == (valid ? page + 1 : 0));
            std::memset(&pixels, 0, sizeof pixels);
            bar_controls::badge(pixels, v);
            if (valid) {
                pixels.check_bounds(463, 158, 473, 172);
                check_glyph(468, 165, v.number, 0xffffffffu, 0xff171717u);
            } else assert(pixels.calls == 0);
            std::memset(&pixels, 0, sizeof pixels);
            bar_controls::strip(pixels, v);
            if (!valid) { assert(pixels.calls == 0); continue; }
            pixels.check_bounds(82, 42, 238, 79);
            for (unsigned i = 0; i < 8; ++i) {
                const unsigned bg = i == page ? 0xffeeeeeeu : 0xff171717u;
                const unsigned ink = i == page ? 0xff101010u : i < n ? 0xffeeeeeeu : 0xff606060u;
                const int cx = 92 + int(i) * 19;
                assert(pixels.buffer[52][cx] == bg);
                check_glyph(cx, 60, i + 1, ink, bg);
            }
        }
}

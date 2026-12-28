#include <opxy/bar_controls_input.hpp>
#include <cassert>
#include <cstdio>

struct Panel {
    unsigned code, channel, count, page;
    bool bar, shift, tap;
    unsigned normal, shifted, reads, writes;
    unsigned key() const { return code; }
    bool bar_held() const { return bar; }
    bool shift_held() const { return shift; }
    void cancel_bar_tap() { tap = false; }
    unsigned track() const { return channel; }
    unsigned bar_count(unsigned t) { assert(t == channel && t < 16); ++reads; return count; }
    bool ready() const { return true; }
    bool copy_bar(unsigned, unsigned, unsigned) { assert(false); return false; }
    void set_count(unsigned, unsigned) { assert(false); }
    void notify_track(unsigned) { assert(false); }
    void select_page(unsigned t, unsigned p) {
        assert(t == channel && p < count && p < 8);
        ++writes;
        page = p;
    }
    unsigned original(bool use_shift) {
        if (use_shift) { ++shifted; return 12; }
        ++normal;
        return 11;
    }
};

int main() {
    const unsigned keys[] = {27,29,31,34,36,39,41,43};
    unsigned cases = 0;
    for (unsigned key=0; key<64; ++key)
    for (unsigned t=0; t<=16; ++t)
    for (unsigned n=0; n<=9; ++n)
    for (unsigned flags=0; flags<8; ++flags) {
        if (key == 54) continue; // Tested separately with read/write ordering.
        Panel p = {key,t,n,99,bool(flags&1),bool(flags&2),true,0,0,0,0};
        bool shifted = (flags & 4) != 0;
        unsigned index=0;
        while (index<8 && key!=keys[index]) ++index;
        const bool scale_only_key = key == 46 || key == 48;
        bool chord = p.bar && (index<8 || (scale_only_key && (shifted || p.shift)));
        bool scale = chord && t<16 && (shifted || p.shift);
        bool navigate = chord && t<16 && !scale;
        bool write = navigate && index<n && n<=8;
        unsigned status = bar_controls::press(p,shifted);
        assert(p.tap == !chord);
        assert(p.normal == unsigned((!chord && !shifted) || scale));
        assert(p.shifted == unsigned(!chord && shifted));
        assert(status == (p.normal ? 11u : p.shifted ? 12u : 1u));
        assert(p.reads == unsigned(navigate));
        assert(p.writes == unsigned(write));
        assert(p.page == (write ? index : 99));
        ++cases;
    }
    std::printf("%u BAR dispatch cases passed\n", cases);
}

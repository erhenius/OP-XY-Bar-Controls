#include <opxy/bar_controls_input.hpp>
#include <cassert>

struct Track {
    unsigned channel, count;
    bool available, paste_ok;
    unsigned stage;
    unsigned key() const { return 54; }
    bool bar_held() const { assert(false); return false; }
    bool shift_held() const { assert(false); return false; }
    void cancel_bar_tap() { assert(false); }
    void select_page(unsigned, unsigned) { assert(false); }
    unsigned track() const { return channel; }
    bool ready() const { return available; }
    unsigned bar_count(unsigned t) {
        assert(stage == 0 && available && t == channel && t < 16);
        stage = 1;
        return count;
    }
    unsigned original(bool shifted) {
        assert(stage == 1 && count > 0 && count < 4);
        stage = 2;
        return shifted ? 22 : 21;
    }
    bool copy_bar(unsigned t, unsigned src, unsigned dst) {
        assert(stage == 1 && t == channel && dst == count && dst >= 4 && dst < 8);
        assert(src == dst - 4);
        stage = 3;
        return paste_ok;
    }
    void set_count(unsigned t, unsigned next) {
        assert(t == channel && (stage == 1 || (stage == 3 && paste_ok)));
        assert(next == count + 1 && next <= 8);
        count = next;
        stage = 4;
    }
    void notify_track(unsigned t) { assert(stage == 4 && t == channel); stage = 5; }
};

int main() {
    for (unsigned track = 0; track <= 16; ++track)
    for (unsigned count = 0; count <= 10; ++count)
    for (unsigned flags = 0; flags < 8; ++flags) {
        const bool duplicate = flags & 1, ready = flags & 2, ok = flags & 4;
        Track target{track, count, ready, ok, 0};
        const unsigned status = bar_controls::press(target, duplicate);
        const bool usable = track < 16 && ready;
        const bool delegated = usable && count > 0 && count < 4;
        const bool growing = usable && count >= 4 && count < 8;
        const bool changed = growing && (!duplicate || ok);
        assert(target.stage == (!usable ? 0u : delegated ? 2u : changed ? 5u : growing ? 3u : 1u));
        assert(status == (delegated ? (duplicate ? 22u : 21u) : 1u));
        assert(target.count == count + unsigned(changed));
    }
}

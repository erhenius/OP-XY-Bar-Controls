#include <opxy/bar_controls_view.hpp>
#include <cassert>

using bar_controls::Surface;
using bar_controls::surface_view;

struct Clocks {
    bool playing;
    unsigned expected_track, pinned;
    int ticks;
    unsigned clock_reads, page_reads;
    bool running() const { return playing; }
    int pattern_ticks(unsigned t) { assert(t == expected_track); ++clock_reads; return ticks; }
    unsigned edit_page(unsigned t) { assert(t == expected_track); ++page_reads; return pinned; }
};

int main() {
    for (unsigned track = 0; track < 16; ++track)
    for (unsigned count = 1; count <= 8; ++count)
    for (unsigned pinned = 0; pinned < count; ++pinned)
    for (unsigned playing = 0; playing <= 1; ++playing)
    for (unsigned step = 0; step < count * 16; ++step)
    for (unsigned edge = 0; edge <= 1; ++edge) {
        Clocks clocks{bool(playing), track, pinned, int(step*480 + edge*479), 0, 0};
        assert(surface_view(clocks, track, count, Surface::badge).number ==
               (playing ? step/16 + 1 : pinned + 1));
        assert(surface_view(clocks, track, count, Surface::strip).number == pinned + 1);
        assert(clocks.clock_reads == playing && clocks.page_reads == 2 - playing);
    }
    Clocks clock{true, 0, 3, -1, 0, 0};
    assert(!surface_view(clock, 0, 4, Surface::badge).number);
    clock.ticks = 4*7680;
    assert(!surface_view(clock, 0, 4, Surface::badge).number);
    clock.ticks = 0;
    assert(surface_view(clock, 0, 4, Surface::badge).number == 1);
    clock.playing = false;
    assert(surface_view(clock, 0, 4, Surface::badge).number == 4);
    assert(!surface_view(clock, 16, 4, Surface::badge).number);
}

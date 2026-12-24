// Host-only port into the original tests/bar_release.cpp stock doubles.
// The generated extension registry and post-stock SDK queue are unchanged.
#include "Navigation.hpp"

namespace {
using bar_controls::v2::Editor;

struct TestPort {
    void cancelTap() { panel[8] = 0; }
    Editor read() const {
        if (loading || !enabled) return {};
        return {project, generation, pattern, track, count, page};
    }
    void select(const Editor& before, u32 target) {
        if (before.track < 8 && !transport[0] && !transport[1])
            bar_edit_page(before.track, target, grid(before.track, 1));
        set_page(before.track, target);
    }
    void restore(const Editor& now, u32 target) {
        // Do not exchange the dense note bank a second time.
        set_page(now.track, target);
    }
};
TestPort port;
bar_controls::v2::Navigation navigation;

u32 number_down(void* controller, const u32* event, bool shifted) {
    const auto index = bar_controls::accidental_index(event[0]);
    if (navigation.press(port, index + 1, down[bar], shift || shifted)) return 1;
    return sdk_bar_stock_press(controller, event);
}
}

u32 sdk_bar_press(void* controller, const u32* event) {
    return number_down(controller, event, false);
}
u32 sdk_bar_shift_press(void* controller, const u32* event) {
    return number_down(controller, event, true);
}

void bar_controls::queued_control(const opxy::extensions::Context&,
                                  const opxy::extensions::Control& key,
                                  const opxy::extensions::Actions&) {
    navigation.queued(port, key);
}

// Host-only editor and immediate input. The actual extension subscribes to
// the SDK queue. The original BAR fixture supplies the panel and editor state.
#include <opxy/experimental/bar_navigation/Service.hpp>

namespace {
using bar_controls::v2::Editor;

Editor readEditor() {
    if (loading || !enabled) return {};
    return {project, generation, pattern, track, count, page};
}
void cancelTap() { panel[8] = 0; }
void selectPage(const Editor& before, u32 target) {
    if (before.track < 8 && !transport[0] && !transport[1])
        bar_edit_page(before.track, target, grid(before.track, 1));
    set_page(before.track, target);
}
void restorePage(const Editor& now, u32 target) {
    set_page(now.track, target);
}
u32 number_down(void* controller, const u32* event, bool shifted) {
    using namespace bar_controls::v2;
    if (immediate(positionOf(event[0]), down[bar], shift || shifted)) return 1;
    return sdk_bar_stock_press(controller, event);
}
}

u32 sdk_bar_press(void* controller, const u32* event) {
    return number_down(controller, event, false);
}
u32 sdk_bar_shift_press(void* controller, const u32* event) {
    return number_down(controller, event, true);
}

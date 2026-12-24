/// GUI service. Install the editor callbacks before delivering any chord.
/// Call disconnect before project replacement, UI teardown or port removal.
#pragma once
#include "Navigation.hpp"

namespace bar_controls::v2 {
/// The functions have process lifetime. No pointer to a borrowed key or
/// project object is retained across the two input paths.
struct EditorPort {
    Editor (*read)();
    void (*cancelTap)();
    void (*select)(const Editor& before, u32 page);
    void (*restore)(const Editor& now, u32 page);
};

/// Install an editor as one unit. Invalid input disconnects the old editor.
[[nodiscard]] bool connect(EditorPort port);
void disconnect();

/// GUI keyboard path. True consumes the event. An unavailable port leaves
/// stock in charge. The accidental position is 1..10, zero for other keys.
[[nodiscard]] bool immediate(u32 position, bool barHeld, bool shifted);

/// Map a stock panel key to its numbered position. 0 indicates another key.
constexpr u32 positionOf(u32 key) {
    constexpr opxy::u8 codes[] = {27, 29, 31, 34, 36, 39, 41, 43, 46, 48};
    for (u32 n = 0; n < sizeof codes; ++n)
        if (key == codes[n]) return n + 1;
    return 0;
}

/// Called via the SDK post-stock queued_control hook, after normal delivery.
void release(const opxy::extensions::Context&, const opxy::extensions::Control&,
             const opxy::extensions::Actions&);
} // namespace bar_controls::v2

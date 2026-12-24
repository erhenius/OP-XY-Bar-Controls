/// BAR selection for SDK 2. UI thread only. The caller owns all page I/O.
#pragma once
#include <opxy/extension/Extension.hpp>

namespace bar_controls::v2 {
using opxy::u32;

/// Opaque project, generation and pattern identities, never pointers. Editor
/// track and page are zero-based. Count is the pattern length in bars.
struct Editor {
    u32 project, generation, pattern, track, count, page;
    bool valid() const {
        return project && pattern && track < 16 && count && count <= 8 && page < count;
    }
    bool same(const Editor& other) const {
        return project == other.project && generation == other.generation &&
               pattern == other.pattern && track == other.track && count == other.count;
    }
};

/// A numbered chord never owns a later tap. The port supplies a current
/// editor snapshot, normal selection and a page-only repair operation.
/// Return an empty Editor while unavailable or during project replacement.
class Navigation {
    Editor saved{};

    // Prepare the release only for a selection we can verify.
    template<class Port>
    void number(Port& port, u32 oneBased) {
        const Editor before = port.read();
        if (!before.valid()) return;
        const u32 page = oneBased - 1;
        if (page >= before.count) {
            // An unavailable choice keeps the current bar. No select, copy,
            // length edit, or note-bank exchange is appropriate.
            saved = before;
            return;
        }
        port.select(before, page);
        const Editor after = port.read();
        if (after.valid() && before.same(after) && after.page == page) saved = after;
    }

public:
    void cancel() { saved = {}; }

    /// Immediate key path. Map 1..9 and 0 to positions 1..10, others to zero.
    /// True consumes a page chord. False delegates to the original handler.
    template<class Port>
    [[nodiscard]] bool press(Port& port, u32 position, bool barHeld, bool shifted) {
        cancel();
        if (!barHeld || !position || position > 10 || (!shifted && position > 8))
            return false;
        port.cancelTap();
        if (shifted) return false; // Stock scale selection keeps all ten keys.
        number(port, position);
        return true;
    }

    /// Consume at most one accepted BAR release after normal key processing.
    /// Ignore unrelated key-up events. Another press relinquishes ownership.
    template<class Port>
    void queued(Port& port, const opxy::extensions::Control& key) {
        constexpr u32 bar = 25; // SDK 2 has no named BAR key yet.
        if (!saved.count) return;
        if (key.pressed) {
            cancel();
            return;
        }
        if (key.key != bar) return;
        const Editor held = saved;
        cancel();
        if (!key.accepted || key.modifier != opxy::extensions::keys::none || held.count < 2)
            return;
        const Editor now = port.read();
        if (!now.valid() || !held.same(now)) return;
        const u32 next = held.page + 1 == held.count ? 0 : held.page + 1;
        if (now.page == next) port.restore(now, held.page);
    }
};
} // namespace bar_controls::v2

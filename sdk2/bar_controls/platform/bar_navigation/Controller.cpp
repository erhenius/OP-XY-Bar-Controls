#include <opxy/experimental/bar_navigation/Service.hpp>

namespace bar_controls::v2 {
namespace {
EditorPort editor{};
Navigation navigation{};
}

void disconnect() {
    navigation.cancel();
    editor = {};
}

bool connect(EditorPort port) {
    disconnect();
    if (!port.read || !port.cancelTap || !port.select || !port.restore) return false;
    editor = port;
    return true;
}

bool immediate(u32 position, bool barHeld, bool shifted) {
    if (!editor.read) return false;
    return navigation.press(editor, position, barHeld, shifted);
}

void release(const opxy::extensions::Context&, const opxy::extensions::Control& event,
             const opxy::extensions::Actions&) {
    if (editor.read) navigation.queued(editor, event);
}
} // namespace bar_controls::v2

#include "extension.cpp"
#include "platform/bar_navigation/Controller.cpp"
#include <cassert>

namespace {
using namespace bar_controls::v2;
Editor current{1, 1, 1, 0, 8, 0};
unsigned cancelled{}, selections{}, repairs{};
Editor readEditor() { return current; }
void cancelTap() { ++cancelled; }
void selectPage(const Editor&, u32 p) { current.page = p; ++selections; }
void restorePage(const Editor&, u32 p) { current.page = p; ++repairs; }

void up(bool accepted = true, u32 modifier = opxy::extensions::keys::none) {
    const auto& hooks = opxy::extensions::bar_controls::hooks;
    assert(hooks.queued_control);
    hooks.queued_control({}, {25, false, accepted, false, 1, modifier}, {});
}
}

int main() {
    using namespace bar_controls::v2;
    const EditorPort p{readEditor, cancelTap, selectPage, restorePage};
    assert(!immediate(6, true, false));
    assert(!connect({readEditor, cancelTap, selectPage, nullptr}));
    assert(connect(p));
    assert(!immediate(6, false, false));
    assert(!cancelled);
    assert(immediate(6, true, false));
    assert(current.page == 5 && cancelled == 1 && selections == 1);
    current.page = 6;
    up();
    assert(current.page == 5 && repairs == 1);
    current.page = 6;
    up();
    assert(current.page == 6 && repairs == 1);
    for (unsigned scenario = 0; scenario < 5; ++scenario) {
        assert(immediate(6, true, false));
        current.page = 6;
        if (scenario == 0) ++current.generation;
        if (scenario == 1) assert(connect(p));
        if (scenario == 2) assert(!connect({}));
        up(scenario != 3, scenario == 4 ? 1 : opxy::extensions::keys::none);
        assert(current.page == 6 && repairs == 1);
        assert(connect(p));
    }
    disconnect();
    assert(!immediate(1, true, false));
    up();
}

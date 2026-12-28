#include <opxy/extension/Bar.hpp>
#include <opxy/bar_controls_input.hpp>
#include <opxy/bar_controls_view.hpp>

namespace opxy::extensions::bar_controls {
using namespace bars;
namespace {
struct Panel {
    const Event& e;
    u32 key() const { return e.button; }
    bool bar_held() const { return e.held; }
    bool shift_held() const { return e.shift; }
    bool ready() const { return e.ready; }
    u32 track() const { return e.channel; }
    u32 bar_count(u32) const { return e.bars; }
    u32 original(bool alt) { e.reply = alt ? Reply::shifted : Reply::normal; return 1; }
    void cancel_bar_tap() { e.cancelTap = true; e.reply = Reply::consume; }
    void select_page(u32, u32 page) { e.reply = Reply::select; e.result = page; }
    bool copy_bar(u32, u32 from, u32) { e.result = from; return true; }
    void set_count(u32, u32) { e.reply = e.alternate ? Reply::duplicate : Reply::grow; }
    void notify_track(u32) {}
    bool running() const { return e.playing; }
    i32 pattern_ticks(u32) const { return e.ticks; }
    u32 edit_page(u32) const { return e.edit; }
};
void handle(const Context&, const Control& c, const Actions&) {
    const Event* e = Event::get(c);
    if (!e) return;
    Panel panel{*e};
    if (e->request == Request::press) {
        e->reply = Reply::consume;
        ::bar_controls::press(panel, e->alternate);
        return;
    }
    using ::bar_controls::Surface;
    const auto which = e->request == Request::strip ? Surface::strip : Surface::badge;
    const auto v = ::bar_controls::surface_view(panel, e->channel, e->bars, which);
    if (v.number) {
        e->reply = Reply::draw;
        e->result = v.number;
    }
}
}
extern constexpr Hooks hooks = Hooks().with_queued_control(handle);
}

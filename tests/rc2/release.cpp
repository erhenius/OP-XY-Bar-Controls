// BAR uses the SDK control queue. Numbered keys reach the BAR panel directly.
// The stock double can inject an extra page advance on release. This models
// the reported symptom without assuming how the device decides a tap.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <ExtensionRuntime.cpp>
#include <extension_collection.cpp>
#include <extension_bar_controls.cpp>
#include <ExtensionStock.cpp>
#include <BarInput.cpp>
#ifdef R31_BAR_INTEROP
#include "front.inc"
#endif

using namespace opxy;
using namespace opxy::platform;

void (*sdk_control_activity)(u32, u32, u32, bool) = nullptr;
namespace {
const u32 bar = 25, keys[] = {27,29,31,34,36,39,41,43};
u32 project = 1, generation = 1, pattern = 2, track, count = 8, page;
u32 loading, enabled = 1, screen = 13, zero;
u8 transport[24], panel[9];
bool down[56], shift, extraAdvance, refusePage;
unsigned writes, edits, stockUps, scalePresses;
notes::Container notesOnTrack;

u32 key_down(u32 k) { return down[k]; }
u32 shifted() { return shift; }
u32 nowUs = 42;
void read_clock(extensions::Time* t) { *t = nowUs; }
u32 get_pattern(u32 t) { assert(t == track); return pattern; }
u32 get_steps(u32 t) { assert(t == track); return count * 16; }
u32 get_zero(u32) { return 0; }
u32 get_count(u32 t) { assert(t == track); return count; }
u32 get_page(u32 t) { assert(t == track); return page; }
void set_page(u32 t, u32 p) {
    assert(t == track && p < count);
    ++writes;
    if (!refusePage) page = p;
}
notes::Container* grid(u32 t, u32 edit) {
    assert(t == track && edit == 1);
    return &notesOnTrack;
}
void stock_key(const u32* e) {
    if (!enabled) return;
    down[e[0]] = e[1] != 0;
    if (e[0] != bar) return;
    if (e[1]) { panel[8] = 1; return; }
    ++stockUps;
    if (panel[8] || extraAdvance) page = (page + 1) % count;
    panel[8] = 0;
}
void queue(u32 code, bool press) {
    const u32 event[] = {code, press ? 100u : 0u, 0, 0};
    sdk_extensions_key_queue(event);
}
void number(u32 n, bool press) {
    down[keys[n - 1]] = press;
    if (!press) return;  // keyboard up does not enter the queued-control API
    const u32 event[] = {keys[n - 1]};
    if (shift) sdk_bar_shift_press(panel, event);
    else sdk_bar_press(panel, event);
}
void release(u32 n, bool barFirst) {
    if (barFirst) queue(bar, false);
    number(n, false);
    if (!barFirst) queue(bar, false);
    assert(!down[bar] && !down[keys[n - 1]]);
}
}

bool bar_edit_page(unsigned t, unsigned p, notes::Container* c) {
    assert(t == track && p < count && c == &notesOnTrack);
    ++edits;
    return false;
}
u32 sdk_bar_stock_press(void*, const u32*) { ++scalePresses; return 1; }
u32 sdk_bar_stock_shift_press(void*, const u32*) { std::abort(); }

namespace opxy { namespace platform {
Address host_stock_address(Address address) {
    switch (address) {
        case 0x840a0524: return Address(&project);
        case 0x840a0528: return Address(&loading);
        case 0x840a0538: return Address(&generation);
        case kSelectedTrack: return Address(&track);
        case kScreen: return Address(&screen);
        case 0x08023c48: return Address(&enabled);
        case 0x860c072c: case 0x860c072d: return Address(&zero);
        case 0x8d5be3a0: return Address(&read_clock);
        case 0x8d5b7d7c: return Address(&key_down);
        case 0x8d51f184: return Address(&shifted);
        case 0x8d586014: return Address(&get_pattern);
        case 0x8d586800: return Address(&get_steps);
        case 0x8d586b50: case 0x8d586c8c: return Address(&get_zero);
        case 0x8d585fe4: return Address(&get_count);
        case 0x8d585fb4: return Address(&get_page);
        case 0x8d587458: return Address(&set_page);
        case 0x8d5875c8: return Address(&grid);
        case 0x8c0b5d58: return Address(&stock_key);
        default:
            if (address >= kPlaying && address < kPlaying + sizeof transport)
                return Address(transport + (address - kPlaying));
            std::fprintf(stderr,"unknown %lx\n",(unsigned long)address);std::abort();
    }
}
}}

int main() {
    // Binder must be inactive before a loader activation, even during Hold.
    assert(sdkExtensionsBuiltIn()==0);
    const char* other=nullptr;
    auto* entry=sdk_extension_bar_controls_entry();
    using opxy::platform::bars::available;
    assert(!available() && sdkExtensionsHold(0,entry,&other) && !available());
    queue(bar,true); number(1,true); release(1,false);
    assert(scalePresses==1 && writes==0);
    assert(sdkExtensionsRelease(0) && !available());
    assert(sdkExtensionsHold(0,entry,&other) && !available());
    sdkExtensionsActivate(0);
    assert(available() && !sdkExtensionsRelease(0));
    assert(!sdkExtensionsHold(1,entry,&other) && other);
    scalePresses=0;

    unsigned cases = 0, failures[2] = {};
    for (track = 0; track < 16; ++track)
    for (count = 1; count <= 8; ++count)
    for (unsigned n = 1; n <= count; ++n)
    for (unsigned flags = 0; flags < 8; ++flags) {
        const bool barFirst = flags & 1;
        transport[0] = (flags >> 1) & 1;
        extraAdvance = flags & 4;
        page = 0;
        writes = edits = stockUps = 0;
        queue(bar, true);
        number(n, true);
        assert(page == n - 1 && writes == 1 && !panel[8]);
        release(n, barFirst);
        if (page != n - 1) ++failures[barFirst];
        else assert(writes == 1 + unsigned(extraAdvance && count > 1));
        assert(stockUps == 1 && edits == unsigned(track < 8 && !transport[0]));
        // The very next independent tap must pass through, even at this clock time.
        extraAdvance = false;
        const u32 before = page;
        queue(bar, true);
        queue(bar, false);
        assert(page == (before + 1) % count && stockUps == 2);
        ++cases;
    }
    std::printf("%u gestures, wrong page after number first: %u, BAR first: %u\n",
                cases, failures[0], failures[1]);
    if (failures[0] || failures[1]) return 1;

    track = 0;
    count = 8;
    transport[0] = 0;
    // An unrelated key release must not drop the selection.
    queue(bar, true);
    number(3, true);
    queue(53, false);
    panel[8] = 1;
    release(3, false);
    assert(page == 2);

    // Last valid press wins.
    queue(bar, true);
    number(2, true);
    number(2, false);
    queue(53, false);
    number(8, true);
    number(8, false);
    panel[8] = 1;  // A rearmed tap must not move bar 8 to 1.
    extraAdvance = false;
    queue(bar, false);
    assert(page == 7);
    queue(bar, true);
    queue(bar, false);
    assert(page == 0);

    // Releasing BAR while the key is held must leave the following tap alone.
    queue(bar, true);
    number(3, true);
    panel[8] = 1;
    queue(bar, false);
    assert(page == 2);
    queue(bar, true);
    queue(bar, false);
    number(3, false);
    assert(page == 3);

    // A shifted scale shortcut after navigation stays stock.
    queue(bar, true);
    number(2, true);
    number(2, false);
    shift = true;
    number(3, true);
    shift = false;
    release(3, false);
    assert(scalePresses == 1 && page == 1);
    // A non-existent bar must not arm a correction.
    count = 2;
    writes = 0;
    queue(bar, true);
    number(8, true);
    release(8, true);
    assert(page == 1 && !writes);

    // Do not infer a jump from another context, a rejected press, another
    // control, an unrelated page change, or a stale/disabled BAR release.
    for (unsigned scenario = 0; scenario < 12; ++scenario) {
        track = 0;
        count = 8;
        project = generation = pattern = enabled = 1;
        loading = 0;
        page = 3;
        writes = 0;
        queue(bar, true);
        refusePage = scenario == 0;
        number(3, true);
        number(3, false);
        refusePage = false;
        page = 3;  // The apparent successor. Only an owned release may correct it.
        switch (scenario) {
            case 0: break;
            case 1: ++track; break;
            case 2: ++project; break;
            case 3: ++generation; break;
            case 4: ++pattern; break;
            case 5: --count; break;
            case 6: loading = 1; break;
            case 7: enabled = 0; break;
            case 8: page = 5; break;
            case 9: queue(53, true); queue(53, false); break;
            case 10: queue(bar, true); panel[8] = 0; break; // lost release
            case 11: shift = true; number(4, true); number(4, false); shift = false; break;
        }
        const u32 before = page;
        queue(bar, false);
        assert(page == before && writes == 1);
        // Even a refused release expires the previous selection.
        track = loading = 0;
        project = generation = pattern = enabled = 1;
        count = 8;
        page = 3;
        queue(bar, false);
        assert(page == 3 && writes == 1);
    }
    for (unsigned first=0;first<2;++first) {
        for (unsigned n=1;n<=8;++n) {
            for (unsigned interrupted=0;interrupted<3;++interrupted) {
                track=0; count=8; page=0; extraAdvance=false;
                queue(bar,true);
                number(n,true);
                // Simulate note queue echoes, re-armed taps and a legitimate prior page change.
                if (interrupted==1) { queue(keys[n-1],true); queue(keys[n-1],false); }
                if (interrupted==2) { page=n%8; assert(!panel[8]); }
                else panel[8]=1;
                const auto beforeEdits=edits;
                release(n,first);
                assert(page==(interrupted==2?n%8:n-1) && edits==beforeEdits);
            }
        }
    }
    for (unsigned order=0;order<2;++order) {
        for (unsigned n=1;n<=8;++n) {
            for (unsigned scenario=0;scenario<10;++scenario) {
                track=loading=0; count=8; project=generation=pattern=enabled=1;
                page=0; extraAdvance=false; shift=false; nowUs=0xfffff800;
                queue(bar,true); number(n,true); release(n,order);
                assert(page==n-1);
                const auto before=writes;
                nowUs+=19000; // includes wrap of the low word
                switch(scenario) {
                    case 0: break;
                    case 1: ++track; break;
                    case 2: ++project; break;
                    case 3: ++generation; break;
                    case 4: ++pattern; break;
                    case 5: nowUs+=40000; break;
                    case 6: bars::finish_release(); break;
                    case 7: queue(bar,true); queue(bar,false); break;
                    case 8: queue(53,true); queue(53,false); break;
                    case 9: loading=1; break;
                }
                page=n%8;
                bars::finish_release();
                assert(page==(scenario==0?n-1:n%8) && writes==before+(scenario==0));
                page=n%8;
                bars::finish_release();
                assert(page==n%8);
            }
        }
    }
    std::puts("PASS 160 late advances, expiry, wrap, new taps and context changes");
    std::puts("PASS activation, conflict, 48 reordered/rearmed and unrelated page cases");
    std::puts("BAR wrap, rapid re-tap, scale, multiple selections and cancellation passed");
}

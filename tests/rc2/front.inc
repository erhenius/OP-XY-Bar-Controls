// Use the pinned tempo handler and R31 controller. Stub unrelated hardware
// actions so any attempt by BAR to invoke them fails in this test.
#include <Front.hpp>
namespace control_test {
using U = opxy::u32;
bool ready=true, tempo,opened,pending,system_origin,settings;
U held_tracks,owned,scope,selected,origin,pressed,down[4];
struct { int pinned; bool pin(){std::abort();} } history;
struct { void pin(int){std::abort();} } writer;
int editor;
U micros(){return 10;}
void pp_update(){std::abort();}
bool system_page(){return false;}
void hold(U){std::abort();}
void copy(U*,const U*,unsigned){std::abort();}
void liminal_panel_forward(const U*){std::abort();}
void stop_audition(bool){std::abort();}
void action(U){std::abort();}
void set_shift(U){std::abort();}
using opxy::platform::byte;
#include <PrintKey.inc>
}
bool liminal::tempoKey(const opxy::u32* e,bool eligible) {
    // All non-Tempo keys delegate to pp_key for an active owner.
    return control_test::pp_key(e,eligible);
}
extern "C" bool liminal_print_system(){return false;}
extern "C" bool liminal_front_key(const opxy::u32* e,bool eligible,bool) {
    using namespace liminal::performance;
    static Controller controller(Keyboard{});
    static Front front{};
    front.panel=&controller;
    front.live=true;
    return front.key(e,eligible);
}

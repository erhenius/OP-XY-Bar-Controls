// Host file boundary for the real stock-layout adapter and real SDK .oxy codec.
// After the edited note is parked, the 120 resident notes again equal the
// supplied seed. Verify each one before standing in for the stock .xy writer.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "Stock.hpp"
#include "BarEdit.hpp"
#include "BarNoteDisplay.hpp"
#include "ProjectCompanion.hpp"
#include "project_master.hpp"
using namespace opxy;
using namespace opxy::platform;
using namespace opxy::platform::notes;

extern "C" bool sdk_bar_has_parked(const void*,unsigned) __asm__("sdk_bar_has_parked");
extern "C" u32 sdk_project_save(void*,const char*) __asm__("sdk_project_save");
extern "C" u32 sdk_project_load(void*,const char*) __asm__("sdk_project_load");
extern "C" void* sdk_bar_dense_clock(void*) __asm__("sdk_bar_dense_clock");
extern "C" u32 sdk_bar_dense_load(u8*,const char*) __asm__("sdk_bar_dense_load");
extern "C" u32 sdk_bar_dense_stock_load(u8*,const char*) __asm__("sdk_bar_dense_stock_load");
extern bool bar_edit_page(unsigned,unsigned,Container*);
extern int bar_edit_saved(void*,u8*,unsigned* = nullptr,unsigned = 3);
// A mock player and lock pool share the 64 KiB companion with the real bar rows.
extern u32 sdk_companion_reserved;
static const u32 player_bytes = 128, lock_bytes = 64, kept_bytes = 32;
static u32 lock_budget;
extern "C" u32 sdk_project_kept(void*) {
    const u32 section_budget = 64 * 1024 - 2048;
    const u32 parts_room = 198; // SDK 1.45 reserves the parts notice before sizing locks.
    assert(lock_budget <= section_budget - parts_room);
    assert(sdk_companion_reserved == section_budget - lock_budget - parts_room + player_bytes + lock_bytes + kept_bytes);
    return 0;
}
extern "C" void sdk_project_loaded(const char*) {}
extern "C" u32 sdk_project_locks_size(void*,u32 budget) {lock_budget = budget; return lock_bytes;}
extern "C" void sdk_project_locks_write(void*) {}
extern "C" void sdk_project_locks_begin() {}
extern "C" void sdk_project_locks_byte(u32) {}
extern "C" void sdk_project_locks_loaded(void*,u32) {}
extern "C" opxy::u32 sdk_project_players_size() { return player_bytes; }
extern "C" unsigned sdk_project_players_write(void*) { return player_bytes; }
extern "C" void sdk_project_players_begin() {}
extern "C" void sdk_project_players_entry(opxy::u32) {}
extern "C" void sdk_project_players_id(const char*, opxy::u32) {}
extern "C" void sdk_project_players_state() {}
extern "C" void sdk_project_players_byte(opxy::u32) {}
extern "C" void sdk_project_players_end(opxy::u32) {}
extern "C" void sdk_project_players_loaded(void*, opxy::u32) {}
extern "C" opxy::u32 sdk_project_players_room(opxy::u32 room) { assert(room == kept_bytes || room == 256 * 1024 - 1024 - player_bytes); return kept_bytes; }
extern "C" void sdk_project_players_part(opxy::u32) {}
extern "C" void sdk_project_players_kept(opxy::u32, const char*, opxy::u32) {}
extern "C" void sdk_project_players_words() {}
static const CompanionMachine companions[] = {{nullptr,nullptr,nullptr,false}};
const CompanionMachine* sdk_companion_machines = companions;
extern "C" void sdk_machine_tables() {}

alignas(4) u8 project[0x54076c];
Address active;
u32 zero;
Note rows[120];
bool short_write;
std::vector<char> seed;
u8* track() {return project+0xd7c+3*0x53f44;}
Container* resident() {return reinterpret_cast<Container*>(track()+0x457c);}
#include "multi_case.inc"
u32 save_xy(void* serialized,const char* path) {
    if (multi_case) {
        assert(reinterpret_cast<Address>(serialized)==0x85b7e3d4u);
        return save_octet(path);
    }
    auto* c=resident();
    assert(c->count==120);
    int slot=c->head;
    for (const Note& row: rows) {
        assert(index(slot) && bar_dense::equal(c->slots[slot].note,row));
        slot=c->slots[slot].next;
    }
    assert(slot==-1);
    std::ofstream f(path,std::ios::binary);
    f.write(seed.data(),seed.size());
    return bool(f);
}
Container* lookup(void* c) {return static_cast<Container*>(c);}
void* ofile(const char* path,const char* mode) {return std::fopen(path,mode);}
u32 rfile(void* dst,u32 size,u32 count,void* fp) {return std::fread(dst,size,count,static_cast<FILE*>(fp));}
u32 wfile(const void* src,u32 size,u32 count,void* fp) {
    return short_write ? 0 : std::fwrite(src,size,count,static_cast<FILE*>(fp));
}
int cfile(void* fp) {return std::fclose(static_cast<FILE*>(fp));}
u32 sdk_bar_dense_stock_load(u8* p,const char* path) {
    if (!std::ifstream(path,std::ios::binary)) return 0;
    assert(p==project);
    std::memset(project,0,sizeof project);
    if (multi_case) {seed_octet(); return 1;}
    track()[0]=128;
    *reinterpret_cast<u32*>(track()+0x53f40)=1;
    auto* c=resident();
    c->head=0; c->tail=119; c->free=-1; c->count=120;
    for (int i=0;i<120;++i) c->slots[i]={i16(i-1),i16(i==119?-1:i+1),rows[i]};
    return 1;
}
Address opxy::platform::host_stock_address(Address address) {
    switch (address) {
        case 0x840a0524: return reinterpret_cast<Address>(&active);
        case 0x840a0528: case 0x840a0530: return reinterpret_cast<Address>(&zero);
        case 0x8fed0348: return reinterpret_cast<Address>(&ofile);
        case 0x8fed05bc: return reinterpret_cast<Address>(&rfile);
        case 0x8fed0780: return reinterpret_cast<Address>(&wfile);
        case 0x8fed00ae: return reinterpret_cast<Address>(&cfile);
        case 0x8d599074: return reinterpret_cast<Address>(&save_xy);
        case 0x8d599b10: return reinterpret_cast<Address>(&sdk_bar_dense_stock_load);
        case 0x8d5875c8: return reinterpret_cast<Address>(&gui_lookup);
        case 0x8d55c050: return reinterpret_cast<Address>(&stock_roll);
        case 0x8d5ab800: return reinterpret_cast<Address>(&lookup);
    }
    std::abort();
}
// Model the stock fresh-step admission guard. On hardware the original
// instruction and recorder own the insertion, held pointer and release.
bool add_fresh(Container& c,const Note& n) {
    if (c.count>=120) return false;
    bar_edit::restore(c,n);
    return true;
}
void verify_pattern(Container* c,const std::vector<Note>& expected) {
    auto* view=static_cast<bar_dense::Image*>(sdk_bar_dense_clock(c));
    assert(view!=reinterpret_cast<bar_dense::Image*>(c));
    assert(view->base.count==int(expected.size()));
    int id=view->base.head,previous=-1;
    for (const Note& note:expected) {
        assert(id>=0 && id!=120 && id<=240);
        const Slot& slot=view->slot(id);
        assert(slot.previous==previous && bar_dense::equal(slot.note,note));
        previous=id;
        id=slot.next;
    }
    assert(id==-1 && previous==view->base.tail);
}
void check_capacity(const char* mode,const char* seed_path,const char* saved,const char* reference) {
    const bool writing=std::strcmp(mode,"cap-write")==0;
    std::ifstream file(reference,std::ios::binary);
    std::vector<Note> expected(239);
    file.read(reinterpret_cast<char*>(expected.data()),239*sizeof(Note));
    assert(file.gcount()==239*sizeof(Note));
    const Note final={127*480,379,96,103,0,0};
    if (!writing) expected.push_back(final);
    assert(sdk_project_load(project,writing ? seed_path : saved)==1);
    active=reinterpret_cast<Address>(project);
    auto* c=resident();
    verify_pattern(c,expected);
    assert(sdk_bar_has_parked(project,3) && !sdk_bar_has_parked(project,4));
    assert(!sdk_bar_has_parked(project+1,3) && !sdk_bar_has_parked(nullptr,3));
    bar_edit_page(3,7,c);
    verify_pattern(c,expected);
    if (writing) {
        assert(c->count==119);
        assert(add_fresh(*c,{127*480,240,91,103,0,0}));
        c->slots[c->tail].note=final; // A same-count pitch and gate edit
        expected.push_back(final);
    }
    assert(c->count==120 && c->free==-1);
    assert(!add_fresh(*c,{113*480,240,55,90,0,0}));
    verify_pattern(c,expected);
    for (unsigned page=8;page--;) {
        bar_edit_page(3,page,c);
        verify_pattern(c,expected);
        unsigned visible=0,wanted=0;
        for (int i=c->head;i!=-1;i=c->slots[i].next)
            if (bar_edit::on_page(c->slots[i].note,page)) ++visible;
        for (const auto& n:expected) if (bar_edit::on_page(n,page)) ++wanted;
        assert(wanted==visible);
    }
    if (writing) assert(sdk_project_save(project,saved)==1);
}
int main(int argc,char** argv) {
    assert(argc==5 || argc==6);
    std::ifstream records(argv[2],std::ios::binary);
    records.read(reinterpret_cast<char*>(rows),sizeof rows);
    assert(records.gcount()==sizeof rows);
    const bool write=std::strcmp(argv[1],"write")==0 || std::strcmp(argv[1],"fail")==0;
    std::ifstream original(argv[3],std::ios::binary);
    seed.assign(std::istreambuf_iterator<char>(original),{});
    assert(!seed.empty());
    multi_case=std::strncmp(argv[1],"octet-",6)==0;
    if (multi_case) {run_octet(std::strcmp(argv[1],"octet-write")==0,argv[3],argv[4],argv[5]);return 0;}
    if (argc==6) {
        check_capacity(argv[1],argv[3],argv[4],argv[5]);
        return 0;
    }
    assert(sdk_project_load(project,write ? argv[3] : argv[4])==1);
    active=reinterpret_cast<Address>(project);
    auto* c=resident();
    u8 data[12]={};
    if (write) {
        assert(bar_edit_saved(project,data)==-1); // No project-name-based activation
        extern void bar_edit_loaded(void*,u8 const*,unsigned,unsigned,unsigned);
        bar_edit_loaded(project,data,0,1,3);
        assert(bar_edit_saved(project,data)==0 && !sdk_bar_has_parked(project,3));
        bar_edit_page(3,4,c);
        assert(c->count==119);
        bar_edit::restore(*c,{30720,240,88,95,2,0});
        Note& recorded=c->slots[c->tail].note;
        recorded.flags=0; recorded.pitch=92; recorded.length=733;
        bar_edit_page(3,0,c);
        short_write=std::strcmp(argv[1],"fail")==0;
        assert(sdk_project_save(project,argv[4])==u32(!short_write));
    } else if (std::strcmp(argv[1],"read")==0) {
        assert(bar_edit_saved(project,data)==1 && sdk_bar_has_parked(project,3));
        auto* view=static_cast<bar_dense::Image*>(sdk_bar_dense_clock(c));
        assert(view->base.count==121 && view->slot(view->base.tail).note.length==733);
        bar_edit_page(3,4,c);
        assert(c->slots[c->tail].note.pitch==92 && c->slots[c->tail].note.length==733);
    } else {
        assert(bar_edit_saved(project,data)==-1 && sdk_bar_dense_clock(c)==c);
    }
}

#include <BarService.hpp>
namespace opxy::platform::bars {
bool available() { return false; }
void finish_release() {}
void request(extensions::bars::Event&) { std::abort(); }
}

extern "C" const char* sdk_player_machine(opxy::u32,opxy::u32*) {return nullptr;}

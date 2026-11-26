#include <cassert>
#include <cstdio>
#include <cstring>
#include "probe-under-test.cpp"

namespace opxy { namespace platform {
Address active;
u32 busy, generation;
unsigned lookups;
notes::Container* original_lookup(void* result) {
    ++lookups;
    return static_cast<notes::Container*>(result);
}
}}
unsigned loads, result = 1;
u32 sdk_bar_dense_stock_load(u8*, const char*) { ++loads; return result; }

alignas(4) u8 a[0xd7c + 4*0x53f44], b[sizeof a];
Container* prepare(u8* project, const char* path) {
    u8* track = project + 0xd7c + 3*0x53f44;
    track[0] = 128;
    *reinterpret_cast<u32*>(track+0x53f40) = 1;
    auto* c = reinterpret_cast<Container*>(track+0x457c);
    c->free = -1;
    c->head = 0;
    c->tail = (119*7)%120;
    c->count = 120;
    auto* file = std::fopen(path, "rb");
    assert(file);
    for (int i=0; i<120; ++i) {
        auto& s = c->slots[(i*7)%120];
        s.previous = i ? ((i-1)*7)%120 : -1;
        s.next = i==119 ? -1 : ((i+1)*7)%120;
        assert(std::fread(&s.note,sizeof(s.note),1,file)==1);
    }
    assert(std::fgetc(file) == EOF);
    std::fclose(file);
    return c;
}
void inspect(Container* original, int total) {
    const auto saved = *original;
    auto* img = static_cast<Image*>(sdk_bar_dense_clock(original));
    assert(img != reinterpret_cast<Image*>(original) && img->base.count == total);
    bool seen[241]{};
    int prev=-1, i=img->base.head;
    for (int k=0; k<total; ++k) {
        assert(i>=0 && i<=240 && i!=120 && !seen[i]);
        seen[i]=true;
        auto& s=img->slot(i);
        assert(s.previous==prev && s.note.length>0);
        if (k==120) assert(s.note.position==15360 && s.note.pitch==84);
        if (k==239) assert(s.note.position==60960 && s.note.pitch==96);
        if (prev>=0) assert(img->slot(prev).note.position<s.note.position);
        prev=i;
        i=s.next;
    }
    assert(i==-1 && img->base.tail==prev);
    for (int k=0; k<total; ++k) { assert(prev>=0); prev=img->slot(prev).previous; }
    assert(prev==-1 && std::memcmp(&saved,original,sizeof saved)==0);
}
int main(int argc, char** argv) {
    assert(argc == 3);
    auto* ca=prepare(a,argv[1]);
    auto* cb=prepare(b,argv[2]);
    assert(sdk_bar_dense_clock(ca)==ca);
    assert(sdk_bar_dense_load(a,"/projects/N121.xy")==1);
    assert(sdk_bar_dense_clock(ca)==ca);
    active=reinterpret_cast<Address>(a);
    inspect(ca,121);
    assert(sdk_bar_dense_clock(cb)==cb);
    assert(sdk_bar_dense_load(b,"N240.xy")==1);
    inspect(ca,121);
    active=reinterpret_cast<Address>(b);
    busy=1;
    assert(sdk_bar_dense_clock(cb)==cb);
    busy=0;
    inspect(cb,240);
    assert(sdk_bar_dense_clock(ca)==ca);
    ++generation;
    cb->slots[0].note.length++;
    assert(sdk_bar_dense_clock(cb)==cb);
    active=0;
    assert(sdk_bar_dense_load(a,"/projects/unrelated.xy")==1);
    active=reinterpret_cast<Address>(a);
    assert(sdk_bar_dense_clock(ca)==ca);
    active=0;
    assert(sdk_bar_dense_load(a,"N240.xy")==1);
    active=reinterpret_cast<Address>(a);
    assert(sdk_bar_dense_clock(ca)==ca);
    active=0;
    assert(sdk_bar_dense_load(a,"N121.xy")==1);
    result=0;
    assert(sdk_bar_dense_load(a,"N121.xy")==0);
    active=reinterpret_cast<Address>(a);
    assert(sdk_bar_dense_clock(ca)==ca);
    assert(loads==6 && lookups>=12);
    Image out;
    assert(!bar_dense::build(out,*ca,121));
    assert(!bar_dense::build(out,*ca,0));
    ca->count=119; assert(!bar_dense::build(out,*ca,1));
    ca->count=120;
    ca->slots[0].note.flags=2; assert(!bar_dense::build(out,*ca,1));
    ca->slots[0].note.flags=0; ca->slots[0].next=0;
    assert(!bar_dense::build(out,*ca,1));
    // Real resident rows from the delivered seed. Stock insertion and editing
    // are modeled here; the hardware test exercises the physical UI and note-off.
    ca=prepare(a,argv[1]);
    cb=prepare(b,argv[1]);
    active=0; result=1;
    assert(sdk_bar_dense_load(a,"/projects/NED1.xy")==1);
    active=reinterpret_cast<Address>(a);
    u8 bytes[12]={};
    assert(bar_edit_saved(a,bytes)==0 && bar_edit_saved(b,bytes)==-1);
    bar_edit_page(3,4,ca);
    assert(ca->count==119 && bar_edit_saved(a,bytes)==1 && bytes[8]==48);
    const bar_dense::Note new_note={30720,195,90,98,2,0};
    bar_edit::restore(*ca,new_note);
    assert(ca->count==120);
    const int live_id=ca->tail;
    auto* held=&ca->slots[live_id].note;
    bar_edit_page(3,0,ca);
    assert(ca->tail==live_id && held->flags==2);
    held->flags=0;
    held->length=660;
    held->pitch=94;
    auto* v=static_cast<Image*>(sdk_bar_dense_clock(ca));
    assert(v->base.count==121 && v->slot(v->base.tail).note.pitch==94);
    held->length=700;
    assert(static_cast<Image*>(sdk_bar_dense_clock(ca))->slot(live_id).note.length==700);
    // Pin the lower page before saving so the user's edit itself is in the companion.
    bar_edit_page(3,0,ca);
    assert(ca->count==120 && bar_edit_saved(a,bytes)==1 && bytes[8]==94);
    assert(ca->slots[ca->tail].note.position<30720);
    *cb=*ca;
    assert(sdk_bar_dense_load(b,"/projects/MYTAKE.xy")==1);
    assert(bar_edit_saved(b,bytes)==-1);
    bar_edit_loaded(b,bytes,12);
    active=reinterpret_cast<Address>(b);
    v=static_cast<Image*>(sdk_bar_dense_clock(cb));
    assert(v->base.count==121 && v->slot(v->base.tail).note.pitch==94 && v->slot(v->base.tail).note.length==700);
    bar_edit_page(3,4,cb);
    assert(cb->slots[cb->tail].note.pitch==94 && cb->slots[cb->tail].note.length==700);
    assert(sdk_bar_new_slots(1,2,3,4,5)==15);
    assert(sdk_bar_dense_clock(cb)==cb && bar_edit_saved(b,bytes)==-1);
    // A normally named eight-bar project without a companion can grow from 120.
    active=0;
    cb=prepare(b,argv[1]);
    assert(sdk_bar_dense_load(b,"ordinary.xy")==1);
    active=reinterpret_cast<Address>(b);
    assert(bar_edit_page(3,7,cb) && cb->count==0);
    for (int i=0;i<120;++i)
        bar_edit::restore(*cb,{112*480+i*60,55,static_cast<u8>(60+i%12),87,0,0});
    assert(cb->free==-1 && cb->count==120);
    auto* full=static_cast<Image*>(sdk_bar_dense_clock(cb));
    assert(full->base.count==240);
    assert(bar_edit_page(3,0,cb) && cb->count==120);
    int id=cb->head;
    for (unsigned i=0;i<120;++i) {
        assert(bar_dense::equal(cb->slots[id].note,bar_dense::resident(i,1)));
        id=cb->slots[id].next;
    }
    assert(id==-1);
    std::puts("PASS ordinary track-4 pattern grows from 120 to 240 and all original rows return");
    std::puts("PASS resident insertion, held pointer, pitch and gate edit, bank exchange, serialized row, reload and project reset");
    std::puts("PASS 121/240 from actual project payloads, slot links, markers, failed, pending, unrelated and changed projects");
}

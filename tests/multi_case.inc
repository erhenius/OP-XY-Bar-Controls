// The host stock-file boundary below checks every resident row before returning
// the independently encoded .xy bytes. The production SDK writes and reads .oxy.
bool multi_case;
std::vector<Note> octet[8];
Note octet_rows[8][120], save_rows[8][120];
std::vector<char> expected_xy;
u8* instrument(unsigned t) {return project+0xd7c+t*0x53f44;}
Container* grid(unsigned t) {return reinterpret_cast<Container*>(instrument(t)+0x457c);}
void seed_octet() {
    for (unsigned t=0;t<8;++t) {
        instrument(t)[0]=128;
        *reinterpret_cast<u32*>(instrument(t)+0x53f40)=1;
        Container& c=*grid(t);
        c.head=0;
        c.tail=119;
        c.free=-1;
        c.count=120;
        for (int i=0;i<120;++i)
            c.slots[i]={i16(i-1),i16(i==119?-1:i+1),octet_rows[t][i]};
    }
}
u32 save_octet(const char* path) {
    for (unsigned t=0;t<8;++t) {
        Container& c=*grid(t);
        int id=c.head;
        assert(c.count==120);
        for (const Note& expected:save_rows[t]) {
            assert(index(id) && bar_dense::equal(c.slots[id].note,expected));
            id=c.slots[id].next;
        }
        assert(id==-1);
    }
    std::ofstream f(path,std::ios::binary);
    f.write(expected_xy.data(),expected_xy.size());
    return bool(f);
}
void verify_pattern(Container*,const std::vector<Note>&);
bool add_fresh(Container&,const Note&);
#include "gui_case.inc"
void verify_octet() {
    for (unsigned t=0;t<8;++t) {verify_pattern(grid(t),octet[t]);check_gui(t);}
}
Note last_edit(unsigned t) {
    return {127*480,u32(380+31*t),u8(85+t),u8(92+t),0,0};
}
void run_octet(bool writing,const char* source,const char* saved,const char* oracle) {
    std::ifstream inputs(oracle,std::ios::binary);
    inputs.read(reinterpret_cast<char*>(octet_rows),sizeof octet_rows);
    inputs.read(reinterpret_cast<char*>(save_rows),sizeof save_rows);
    for (unsigned t=0;t<8;++t) {
        octet[t].resize((t==3 || t==4)?239:240);
        inputs.read(reinterpret_cast<char*>(octet[t].data()),octet[t].size()*sizeof(Note));
        if (!writing && (t==3 || t==4)) octet[t].push_back(last_edit(t));
    }
    assert(inputs && inputs.peek()==EOF);
    std::ifstream exp(std::string(oracle)+".xy",std::ios::binary);
    expected_xy.assign(std::istreambuf_iterator<char>(exp),{});
    assert(!expected_xy.empty());
    if (!writing) __builtin_memcpy(octet_rows,save_rows,sizeof octet_rows);
    assert(sdk_project_load(project,writing?source:saved)==1);
    active=reinterpret_cast<Address>(project);
    verify_octet();
    if (!writing) return;
    for (unsigned t=0;t<8;++t) {
        Container& c=*grid(t);
        bar_edit_page(t,7,&c);
        if (t==3 || t==4) {
            assert(add_fresh(c,{127*480,200,55,80,0,0}));
            c.slots[c.tail].note=last_edit(t);
            octet[t].push_back(last_edit(t));
        }
        assert(!add_fresh(c,{113*480,180,80,91,0,0}));
        verify_octet();
        if (t!=3) bar_edit_page(t,0,&c);
    }
    verify_octet();
    // Stock 1.2.1 hands the serializer its fixed project snapshot. Only
    // the live project owns edit banks; unrelated objects must never borrow them.
    const Address live=active;
    void* snapshot=reinterpret_cast<void*>(0x85b7e3d4u);
    assert(bar_edit_saved(reinterpret_cast<void*>(Address(1)),nullptr)==-1);
    active=0;
    const std::string idle=std::string(saved)+".idle.xy";
    assert(sdk_project_save(snapshot,idle.c_str())==1);
    active=live;
    assert(sdk_project_save(snapshot,saved)==1);
}

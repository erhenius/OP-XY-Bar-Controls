// Exercise both production adapters before any bar exchange and after edits.
// The renderer double walks a stock-sized copy, as the BAR routine does.
extern "C" const Container* sdk_bar_step_notes(u32,u32);
extern "C" void sdk_bar_roll_notes(void*,u32,const bar_display::Pattern*,u32,u32);
const Container* gui_lookup(u32 t,u32 mode) { assert(mode==1);return grid(t); }
std::vector<bool> drawn;
void stock_roll(void* geometry,u32 t,const bar_display::Pattern* p,u32 arg4,u32 arg5) {
    assert(geometry==&drawn && arg4==188 && arg5==199);
    assert(std::memcmp(p->prefix,instrument(t),sizeof p->prefix)==0);
    const Container local=p->notes;
    bool used[120];
    assert(valid(local,used));
    int low=127,high=0;
    for (int i=local.head;i>=0;i=local.slots[i].next) {
        const Note& n=local.slots[i].note;
        if (n.pitch<low) low=n.pitch;
        if (n.pitch>high) high=n.pitch;
        std::size_t j=0;
        while (j<octet[t].size() && !bar_dense::equal(n,octet[t][j])) ++j;
        assert(j<octet[t].size());
        drawn[j]=true;
    }
    for (const Note& n:octet[t]) assert(low<=n.pitch && n.pitch<=high);
}
void check_gui(unsigned t) {
    Container before=*grid(t);
    const Container* view=sdk_bar_step_notes(t,1);
    assert(view!=grid(t));
    unsigned masks[8]={},expected[8]={};
    int id=view->head;
    for (const Note& n:octet[t]) {
        const auto* slot=reinterpret_cast<const Slot*>(
            reinterpret_cast<const u8*>(view)+id*sizeof(Slot));
        assert(id>=0 && id<=240 && id!=120 && bar_dense::equal(slot->note,n));
        unsigned k=(slot->note.position+240)/480;
        if (k<128) masks[k/16]|=1u<<(k%16);
        id=slot->next;
    }
    for (const Note& n:octet[t]) {
        unsigned k=(n.position+240)/480;
        if (k<128) expected[k/16]|=1u<<(k%16);
    }
    assert(id==-1 && std::memcmp(masks,expected,sizeof masks)==0);
    for (unsigned mask:masks) assert(mask);
    drawn.assign(octet[t].size(),false);
    sdk_bar_roll_notes(&drawn,t,reinterpret_cast<const bar_display::Pattern*>(instrument(t)),188,199);
    for (bool seen:drawn) assert(seen);
    assert(std::memcmp(grid(t),&before,sizeof before)==0);
}

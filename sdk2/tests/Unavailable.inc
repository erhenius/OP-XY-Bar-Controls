// Include inside the SDK key-queue fixture's main(). Keep every start page,
// including wrap-around, and exercise both release orders during playback.
unsigned invalidCases = 0;
unsigned skipped = 0;
for (track = 0; track < 16; ++track)
for (count = 1; count <= 7; ++count)
for (unsigned n = count + 1; n <= 8; ++n)
for (unsigned start = 0; start < count; ++start)
for (unsigned flags = 0; flags < 8; ++flags) {
    transport[0] = (flags >> 1) & 1;
    extraAdvance = flags & 4;
    page = start;
    const auto previousLength = count;
    writes = edits = stockUps = 0;
    queue(bar, true);
    number(n, true);
    assert(!panel[8] && page == start && writes == 0);
    release(n, flags & 1);
    skipped += page != start;
    assert(!edits && stockUps == 1 && count == previousLength);
    if (!extraAdvance || count == 1) assert(!writes);
    extraAdvance = false;
    queue(bar, true);
    const auto before = page;
    queue(bar, false);
    assert(page == (before + 1) % count);
    ++invalidCases;
}
std::printf("%u unavailable-bar gestures, wrong page: %u\n", invalidCases, skipped);
assert(invalidCases == 10752 && !skipped);
// Stock scale selection has ten keys, including 9 and 0. Check the
// disposition in isolation, independent of the mock panel's eight keys.
for (unsigned pos = 0; pos <= 11; ++pos) {
    panel[8] = 1;
    assert(!bar_controls::v2::immediate(pos, false, false) && panel[8]);
    assert(!bar_controls::v2::immediate(pos, true, true));
    assert(bool(panel[8]) == (pos == 0 || pos > 10));
    if (pos == 9 || pos == 10) {
        panel[8] = 1;
        assert(!bar_controls::v2::immediate(pos, true, false) && panel[8]);
    }
}

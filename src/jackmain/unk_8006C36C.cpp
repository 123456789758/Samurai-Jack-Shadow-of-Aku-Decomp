#line 2 "c:/ad/jack/src/jackmain/unk_8006C36C.cpp"
// The names of the bits of the things in a level (the "critter", "item", ... flags). A file
// without <new>: its .rodata starts with its own strings. All names are placeholders (see
// CLAUDE.md).

void fn_800FEB80(const char* name, unsigned long bits);  // names some bits (elem/mud/unk_800FEB80.cpp)

void fn_8006C36C()
{
    fn_800FEB80("critter", 1);
    fn_800FEB80("item", 2);
    fn_800FEB80("ladder_bottom", 8);
    fn_800FEB80("ladder_rung", 8);
    fn_800FEB80("ladder_top", 0x20);
    fn_800FEB80("critter_wall", 0x40);
    fn_800FEB80("switch", 0x80);
    fn_800FEB80("lock", 0x100);
    fn_800FEB80("no_jump_attack", 0x200);
}

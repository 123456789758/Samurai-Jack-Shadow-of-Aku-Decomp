#line 2 "c:/ad/jack/src/jackmain/thingflags.cpp"
// The file name is made up (the original's isn't known).
// The names of the bits of the things in a level (the "critter", "item", ... flags). A file without
// <new>: its .rodata starts with its own strings. The names are made up; the functions whose
// purpose is unknown keep their address names.

void addCollisionGroup(const char* name, unsigned long bits);  // names some bits (elem/mud/collisiongroups.cpp)

// 0x8006C36C
void fn_8006C36C()
{
    addCollisionGroup("critter", 1);
    addCollisionGroup("item", 2);
    addCollisionGroup("ladder_bottom", 8);
    addCollisionGroup("ladder_rung", 8);
    addCollisionGroup("ladder_top", 0x20);
    addCollisionGroup("critter_wall", 0x40);
    addCollisionGroup("switch", 0x80);
    addCollisionGroup("lock", 0x100);
    addCollisionGroup("no_jump_attack", 0x200);
}

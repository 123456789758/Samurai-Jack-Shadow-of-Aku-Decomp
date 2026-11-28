#ifndef JACKMAIN_UNK_8009247C_H
#define JACKMAIN_UNK_8009247C_H
// The menus (jackmain/unk_8009247C.cpp): a menu of pages, each a list of items, and the items'
// base (jackmain/pausemenu.cpp). Only what other files use is declared so far. All names are
// placeholders (see CLAUDE.md).
#include "elem/unk_8008D2AC.h"
#include "jackmain/unk_80078F5C.h"
#include <vector>

// An item's position (Class_80098D7C::unk4) is a screen point: with its user-written copy
// constructor, assignments are word copies (the save menu's loading animations assign it as a
// temporary) and the spreading functions stay too big to inline
typedef Struct_80078F5C Struct_8009314C;

// A menu item (no virtual destructor: items are deleted as this class). Every virtual function is
// inline: the first copies of the defaults are in jackmain/cardmenu.cpp (fn_80062104/08/0C) and
// jackmain/unk_8009247C.cpp (the others); frontend.cpp's vtables use its own copies. The
// constructor is an ordinary function that other files call (frontend.cpp defines it inline for
// itself).
class Class_80098D7C {
public:
    Class_80098D7C();  // jackmain/pausemenu.cpp
    virtual void fn_800616B8() = 0;  // draws it
    virtual void fn_80062104() {}    // every frame
    virtual void fn_80092ED4() {}    // left
    virtual void fn_80092ED8() {}    // right
    virtual void fn_80092EDC() {}    // chosen
    virtual void fn_80062108() {}    // back to the default
    virtual void fn_80092EE4() {}    // reloads its textures
    virtual int fn_8006210C() { return 0; }  // shows the select button

    int unk0;              // selected
    Struct_80078F5C unk4;  // position
};

// A page of a menu
class Class_8009301C {
public:
    Class_8009301C();
    void fn_8009247C();  // frees its items
    void fn_800924E4(Class_80098D7C* item);  // adds an item
    void fn_8009263C();  // draws the title
    void fn_80092894();  // draws it
    int fn_80093054();  // every frame
    void fn_800930DC(int i);   // selects an item (-1: the current one)
    void fn_8009314C(float x, float top, float bottom);  // spreads the items between top and bottom
    void fn_80093218(float x, float y, float step);  // puts the items step apart
    void fn_800932B4();  // resets the items and selects the first
    void fn_80093328();        // reloads its items' textures
    void fn_80093390(const char* title);  // sets the title from the "frontend" string table
    void fn_8009345C(const char* title, int arg);  // the same, formatted with arg
    void fn_80093524(const Struct_80078F5C& pos);  // the title's position

    int (*unk0)(Class_8009301C* page);  // called every frame
    int unk4;  // the page to go back to (-1: none)
    int unk8;  // shows the back button
    Class_8008D2AC<0x100> unkC;  // the title
    std::vector<Class_80098D7C*> unk10C;  // the items
    int unk11C;  // the selection
    Struct_80078F5C unk120;  // the title's position
};

// A menu
class Class_80092EF0 {
public:
    Class_80092EF0();
    // User-declared (savegamemenu.cpp's static destruction inlines it; an implicit one is over the
    // size limit of synthesized functions). An inline ~Class_8009301C() {} does the same.
    ~Class_80092EF0() {}
    int fn_80092F44();  // adds a page
    void fn_80092F5C();  // resets the pages
    Class_8009301C* fn_80092FAC(int i);  // a page
    void fn_80092FBC();  // frees the pages

    int unk0;  // pages
    Class_8009301C unk4[20];
};

// Moves through a page with the pad (jackmain/pausemenu.cpp)
void fn_80099880(Class_8009301C* page);  // chooses
void fn_800998D0(Class_8009301C* page);  // backs out
void fn_800998FC(Class_8009301C* page);
void fn_80099940(Class_8009301C* page);
void fn_80099984(Class_8009301C* page);
void fn_800999E4(Class_8009301C* page);

#endif

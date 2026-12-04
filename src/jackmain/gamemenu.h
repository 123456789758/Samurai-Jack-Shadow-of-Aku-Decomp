#ifndef JACKMAIN_GAMEMENU_H
#define JACKMAIN_GAMEMENU_H
// The file name is made up (the original's isn't known).
// The menus (jackmain/gamemenu.cpp): a menu of pages, each a list of items, and the items' base
// (jackmain/pausemenu.cpp). Only what other files use is declared so far. The names are made up,
// and the unmatched functions keep their address names.
#include "elem/fixedstring.h"
#include "jackmain/screenpoint.h"
#include <vector>

// An item's position (GameMenuItem::unk4) is a screen point: with its user-written copy
// constructor, assignments are word copies (the save menu's loading animations assign it as a
// temporary) and the spreading functions stay too big to inline
typedef ScreenPoint Struct_8009314C;

// A menu item (no virtual destructor: items are deleted as this class). Every virtual function is
// inline: the first copies of the defaults are in jackmain/cardmenu.cpp (onFrame/08/0C) and
// jackmain/gamemenu.cpp (the others); frontend.cpp's vtables use its own copies. The
// constructor is an ordinary function that other files call (frontend.cpp defines it inline for
// itself).
class GameMenuItem {
public:
    GameMenuItem();  // jackmain/pausemenu.cpp
    virtual void fn_800616B8() = 0;  // draws it
    // 0x80062104 (the first copy)
    virtual void onFrame() {}    // every frame
    // 0x80092ED4
    virtual void onLeft() {}
    // 0x80092ED8
    virtual void onRight() {}
    // 0x80092EDC
    virtual void onChoose() {}    // chosen
    // 0x80062108 (the first copy)
    virtual void resetDefault() {}    // back to the default
    // 0x80092EE4
    virtual void reloadTextures() {}
    // 0x8006210C (the first copy)
    virtual int showsSelectButton() { return 0; }

    /* 0x00 */ int mSelected;
    /* 0x04 */ ScreenPoint mPosition;
};

// A page of a menu
class GameMenuPage {
public:
    GameMenuPage();
    void freeItems();  // frees its items
    void addItem(GameMenuItem* item);
    void fn_8009263C();  // draws the title
    void fn_80092894();  // draws it
    int updateItems();  // every frame
    void select(int i);   // selects an item (-1: the current one)
    void spreadItems(float x, float top, float bottom);  // spreads the items between top and bottom
    void spaceItems(float x, float y, float step);  // puts the items step apart
    void reset();  // resets the items and selects the first
    void reloadItemTextures();
    void setTitle(const char* title);  // sets the title from the "frontend" string table
    void setTitleFormatted(const char* title, int arg);  // the same, formatted with arg
    void setTitleAt(ScreenPoint pos);  // the title's position

    /* 0x000 */ int (*unk0)(GameMenuPage* page);  // called every frame
    /* 0x004 */ int mBackPage;  // the page to go back to (-1: none)
    /* 0x008 */ int mShowBack;  // shows the back button
    /* 0x00C */ FixedString<0x100> mTitle;
    /* 0x10C */ std::vector<GameMenuItem*> mItems;
    /* 0x11C */ int mSelection;
    /* 0x120 */ ScreenPoint mTitleAt;  // the title's position
};

// A menu
class GameMenu {
public:
    GameMenu();
    // User-declared (savegamemenu.cpp's static destruction inlines it; an implicit one is over the
    // size limit of synthesized functions). An inline ~GameMenuPage() {} does the same.
    ~GameMenu() {}
    int addPage();
    void resetPages();
    GameMenuPage* getPage(int i);
    void fn_80092FBC();  // frees the pages

    /* 0x00 */ int mPages;
    /* 0x04 */ GameMenuPage unk4[20];
};

// Moves through a page with the pad (jackmain/pausemenu.cpp)
void pauseChoose(GameMenuPage* page);  // chooses
void pauseBack(GameMenuPage* page);  // backs out
void pauseLeft(GameMenuPage* page);
void pauseRight(GameMenuPage* page);
void pauseUp(GameMenuPage* page);
void pauseDown(GameMenuPage* page);

#endif

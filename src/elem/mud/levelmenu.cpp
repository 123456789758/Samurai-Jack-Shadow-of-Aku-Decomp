#line 2 "c:/ad/jack/src/elem/mud/levelmenu.cpp"
// The file name is made up (the original's isn't known).
// The "Change level..." debug menu: one item per level in levellist.res.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include "elem/mud/menus.h"
#include "elem/bent/scratch.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('m', 'i', 'n', 'f'), 1, 8);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

struct LevelPath {
    LevelPath() { mText[0] = 0; }
    void set(const char* text)
    {
        if (text) {
            strlcpy(mText, text, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }

    /* 0x000 */ char mText[0x104];
};

// The level to load next: a movie scene, or a level and its start spot
struct LevelRequest {
    /* 0x000 */ LevelPath mScene;
    /* 0x104 */ LevelPath mLevel;
    /* 0x208 */ LevelPath mStartSpot;
};

struct Struct_803C020C_DC {
    /* 0x00 */ char unk0[0x10];
    /* 0x10 */ LevelRequest* unk10;
};

struct Struct_803C020C {
    /* 0x00 */ char unk0[0xDC];
    /* 0xDC */ Struct_803C020C_DC* unkDC;
};

extern Struct_803C020C* g_sim;

void stopMusic(float a);
void addPermanentFile(const char* name);
class ResourceSet;
inline void* findMinfResource(const char* name, ResourceSet* fileSet);  // defined at the end
void* findNextOfType(char* list, int type, char* from);     // the next entry of a type

// 0x80107440
// Chooses a level: the item's name is its path
void chooseLevel(MenuItem* item, int unused)
{
    // NON-MATCHING: the file's code is right, but its last functions come out as the lookup's
    // copy, _._14Class_80107B24 and then _M_deallocate; the original instantiates _M_deallocate
    // one round earlier at the end of the file (before the vtable walk emits RefCounted's)
    const char* name = item->mName.mText;
    static LevelRequest request;
    if (strncmp(name, "movies/scenes/", 14) == 0) {
        request.mScene.set(name);
        request.mLevel.set(0);
        request.mStartSpot.set(0);
    } else {
        request.mScene.mText[0] = 0;
        request.mLevel.set(name);
        request.mStartSpot.set("startspot");
    }
    g_sim->unkDC->unk10 = &request;
    MenuPage* root = item->getRootPage();
    root->mStack->closePage(CountedRef<MenuPage>(root));
}

class ChangeLevelMenu : public MenuItem {
public:
    ChangeLevelMenu();
    // 0x80107894
    virtual ~ChangeLevelMenu() {}
    virtual int setOpen(int open);  // the key method
};

// 0x80107980
ChangeLevelMenu::ChangeLevelMenu()
{
    setName("Change level...");
    mData = 0;
    mCallback = toggleSubmenu;
}

// 0x801079E4
int ChangeLevelMenu::setOpen(int open)
{
    if (open) {
        stopMusic(0.0f);
        addPermanentFile("levellist.res");
        char* list = (char*)findMinfResource("levellist", 0);
        if (list) {
            for (char* entry = (char*)findNextOfType(list, FOURCC('l', 'e', 'v', 'l'), 0); entry; entry = (char*)findNextOfType(list, FOURCC('l', 'e', 'v', 'l'), entry)) {
                MenuItem* item = new MenuItem((const char*)entry + *(int*)entry);
                item->mCallback = chooseLevel;
                item->mData = 0;
                addItem(item);
            }
        } else {
            addItem(new MenuItem("Couldn't get level list resource."));
        }
    } else {
        clearItems();
        setName("Change level...");
    }
    return open;
}

// 0x80107B58
// Defined after its use, so setOpen keeps the call (to the first copy, game/charpreviewitem.cpp's) and
// this copy is emitted at the end of the file
void* findResource(const char* name, unsigned long tag, ResourceSet* fileSet);
inline void* findMinfResource(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('m', 'i', 'n', 'f'), fileSet);
}

#include "elem/unk_static88.h"

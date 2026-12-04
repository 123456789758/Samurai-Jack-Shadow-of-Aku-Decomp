#ifndef JACKMAIN_SAVEGAMEMENU_H
#define JACKMAIN_SAVEGAMEMENU_H
// The file name is made up (the original's isn't known).
// The save menu (jackmain/savegamemenu.cpp): the "save?" question and the memory card problems, one
// page each. The names are made up, and the unmatched functions keep their address names.
#include "jackmain/gamemenu.h"

class SaveMenu : public GameMenu {
public:
    SaveMenu();
    void save(int check);  // saves
    void fn_800C7334(int fromMenu);  // opens it
    void draw();
    int fn_800C8E20();  // moves through it with the pad; nonzero: closed
    void setPage(int page);
    void reloadMenuTextures();  // reloads its textures
    void close();  // closes it

    /* 0x1724 */ int m_fromMenu;  // opened from a menu
    /* 0x1728 */ int m_controllerPulled;  // the controller was pulled
    /* 0x172C */ int m_page;  // the page shown (2: closed)
    /* 0x1730 */ int m_pages;  // pages
    /* 0x1734 */ int m_bAlreadyInitted;
    /* 0x1738 */ int unk1738;
};

extern SaveMenu g_saveMenu;

#endif

#ifndef JACKMAIN_PAUSEMENU_H
#define JACKMAIN_PAUSEMENU_H
// The file name is made up (the original's isn't known).
// The pause menu (jackmain/pausemenu.cpp). The names are made up; the functions whose purpose is
// unknown keep their address names.
#include "jackmain/gamemenu.h"

class PauseMenu : public GameMenu {
public:
    PauseMenu();
    void reloadMenuTextures();  // reloads the textures
    void open();  // opens it
    int handlePad();  // moves through it with the pad
    void close();  // closes it
    void draw();
    void backToMain();  // back to the main page

    /* 0x1724 */ int m_bAlreadyInitted;
    /* 0x1728 */ GameMenuPage* mMainPage;
    /* 0x172C */ GameMenuPage* mOptionsPage;  // the options
    /* 0x1730 */ GameMenuPage* mQuitPage;  // "quit?"
};

extern int g_pauseChoice;  // what was chosen: 0 resume, 1 stats, 2 quit, 3 nothing yet

#endif

#ifndef JACKMAIN_PAUSEMENU_H
#define JACKMAIN_PAUSEMENU_H
// The pause menu (jackmain/pausemenu.cpp). All names are placeholders (see CLAUDE.md).
#include "jackmain/unk_8009247C.h"

class Class_800996E4 : public Class_80092EF0 {
public:
    Class_800996E4();
    void fn_80097744();  // reloads the textures
    void fn_8009786C();  // opens it
    int fn_800985BC();  // moves through it with the pad
    void fn_8009971C();  // closes it
    void fn_80099770();  // draws it
    void fn_80099A54();  // back to the main page

    int m_bAlreadyInitted;
    Class_8009301C* unk1728;  // the main page
    Class_8009301C* unk172C;  // the options
    Class_8009301C* unk1730;  // "quit?"
};

extern int lbl_803BFDC8;  // what was chosen: 0 resume, 1 stats, 2 quit, 3 nothing yet

#endif

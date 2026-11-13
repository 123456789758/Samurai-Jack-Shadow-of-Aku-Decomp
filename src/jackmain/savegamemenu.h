#ifndef JACKMAIN_SAVEGAMEMENU_H
#define JACKMAIN_SAVEGAMEMENU_H
// The save menu (jackmain/savegamemenu.cpp): the "save?" question and the memory card problems,
// one page each. All names are placeholders (see CLAUDE.md).
#include "jackmain/unk_8009247C.h"

class Class_800C9990 : public Class_80092EF0 {
public:
    Class_800C9990();
    void fn_800C7154(int check);  // saves
    void fn_800C7334(int fromMenu);  // opens it
    void fn_800C8CCC();  // draws it
    int fn_800C8E20();  // moves through it with the pad; nonzero: closed
    void fn_800C9700(int page);
    void fn_800C99CC();  // reloads its textures
    void fn_800C9A90();  // closes it

    int unk1724;  // opened from a menu
    int unk1728;  // the controller was pulled
    int unk172C;  // the page shown (2: closed)
    int unk1730;  // pages
    int m_bAlreadyInitted;
    int unk1738;
};

extern Class_800C9990 lbl_80357554;

#endif

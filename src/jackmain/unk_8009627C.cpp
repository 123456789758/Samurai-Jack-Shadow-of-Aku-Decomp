#line 2 "c:/ad/jack/src/jackmain/unk_8009627C.cpp"
// The movies: the names in the "movies" table ("movie0000" ...), read when the game starts.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <stdio.h>
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/configtable.h"

// A movie's name
struct Struct_8009627C {
    Struct_8009627C(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, 0x400);
        } else {
            unk0[0] = 0;
        }
    }
    Struct_8009627C(const Struct_8009627C& o)
    {
        const char* s = o.unk0;
        if (s) {
            fn_80191BC0(unk0, s, 0x400);
        } else {
            unk0[0] = 0;
        }
    }
    ~Struct_8009627C() {}

    char unk0[0x400];
};

std::vector<Struct_8009627C> lbl_802D0EF0;

int fn_8009627C()
{
    Class_800FBE84 t("movies");
    int n = t.fn_800FBE84_inline("numMovies", 0);
    for (int i = 0; i < n; i++) {
        char key[56];
        sprintf(key, "movie%.4d", i);
        Struct_8009627C m(t.fn_800FC2A4(key, 0));
        lbl_802D0EF0.push_back(m);
    }
    return 1;
}

const char* fn_800967D8(int i)
{
    return lbl_802D0EF0[i].unk0;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE9B8 = 0;
int lbl_803BE9BC = 0;
int lbl_803BE9C0 = 0;

#include "elem/unk_static88.h"

#line 2 "c:/ad/jack/src/jackmain/movies.cpp"
// The file name is made up (the original's isn't known).
// The movies: the names in the "movies" table ("movie0000" ...), read when the game starts. The
// names are made up; the functions whose purpose is unknown keep their address names.
#include <new>
#include <vector>
#include <stdio.h>
#include "elem/bent/scratch.h"
#include "elem/mud/configtable.h"

// A movie's name
struct MovieName {
    MovieName(const char* name)
    {
        if (name) {
            strlcpy(mText, name, 0x400);
        } else {
            mText[0] = 0;
        }
    }
    MovieName(const MovieName& other)
    {
        const char* name = other.mText;
        if (name) {
            strlcpy(mText, name, 0x400);
        } else {
            mText[0] = 0;
        }
    }
    ~MovieName() {}

    /* 0x00 */ char mText[0x400];
};

std::vector<MovieName> g_movieNames;

// 0x8009627C
int fn_8009627C()
{
    ConfigTable table("movies");
    int count = table.getInt("numMovies", 0);
    for (int i = 0; i < count; i++) {
        char key[56];
        sprintf(key, "movie%.4d", i);
        MovieName movieName(table.getString(key, 0));
        g_movieNames.push_back(movieName);
    }
    return 1;
}

// 0x800967D8
const char* fn_800967D8(int i)
{
    return g_movieNames[i].mText;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE9B8 = 0;
int lbl_803BE9BC = 0;
int lbl_803BE9C0 = 0;

#include "elem/unk_static88.h"

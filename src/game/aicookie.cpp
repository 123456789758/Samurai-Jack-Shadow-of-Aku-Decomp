#line 2 "c:/ad/jack/src/game/aicookie.cpp"
// The file name is made up (the original's isn't known).
// The AI cookies (game/aicookie.h). The names are made up, and the unmatched functions keep
// their address names.
// NON-MATCHING: 2 of 23 functions still differ (each has a note).
#include <new>
#include <set>
#include <string.h>
#include "elem/bent/scratch.h"
#include "game/aicookie.h"

extern "C" int strcasecmp(const char* a, const char* b);
extern "C" int strncasecmp(const char* a, const char* b, unsigned int n);

// 0x800EB5EC
void deleteCookieSet(Set_800EC88C* set_800EC88C)
{
    delete set_800EC88C;
}

// 0x800EB670
void removeCookie(Set_800EC88C* set_800EC88C, AICookie* aICookie)
{
    set_800EC88C->erase(aICookie);
    delete aICookie;
}

int fn_800EB83C(Set_800EC88C* s, int flags, ScratchVector<AICookie*>& out)
{
    // NON-MATCHING: 18 of 110 instructions differ (ours has 1 fewer), starting before the call to
    // ScratchBlock::resizeBytes.
    out.clear();
    for (Set_800EC88C::iterator it = s->begin(); it != s->end(); ++it) {
        if ((*it)->mFlags == flags) {
            out.push_back(*it);
        }
    }
    return out.size();
}

int fn_800EB9F4(const char* names)
{
    // NON-MATCHING: largely different code; 60 of 74 instructions differ (ours has 2 fewer),
    // starting before the call to strlcpy.
    if (!names || !*names) {
        return 0;
    }
    char buf[0x104];
    strlcpy(buf, names, 0x104);
    int flags = 0;
    for (const char* tok = strtok(buf, ";"); tok; tok = strtok(0, ";")) {
        const char* all[19] = {
            "boss",   "spawn",  "escape", "path00", "path01", "path02", "path03",
            "path04", "path05", "path06", "path07", "path08", "path09", "path10",
            "path11", "path12", "path13", "path14", "path15",
        };
        int bit = 0;
        for (int i = 0; i < 19; i++) {
            if (!strcasecmp(tok, (*(all + i)))) {
                bit = 1 << i;
                break;
            }
        }
        flags |= bit;
    }
    return flags;
}

static int s_cookiePrefixLength = strlen("AICookie/");

// 0x800EC7F0
void moveCookie(AICookie* aICookie, const Vec& pos)
{
    aICookie->setBounds(AABox(pos, pos));
}

// 0x800EC844
void fn_800EC844()
{
}

// 0x800EC848
int isCookieName(const char* name)
{
    return name && !strncasecmp(name, "AICookie/", s_cookiePrefixLength);
}

// 0x800EC88C
Set_800EC88C* newCookieSet()
{
    return new Set_800EC88C;
}

// 0x800EC8B4
AICookie* addCookie(Set_800EC88C* set_800EC88C, const char* name, int data)
{
    AICookie* aICookie = new AICookie;
    aICookie->mFlags = fn_800EB9F4(name + s_cookiePrefixLength);
    aICookie->mSource = data;
    set_800EC88C->insert(aICookie);
    return aICookie;
}

// 0x800EC954
int findCookies(Set_800EC88C* set_800EC88C, const char* names, ScratchVector<AICookie*>& out)
{
    return fn_800EB83C(set_800EC88C, fn_800EB9F4(names), out);
}

#include "elem/unk_static88.h"

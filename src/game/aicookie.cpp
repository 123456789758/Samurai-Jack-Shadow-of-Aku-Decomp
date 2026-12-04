#line 2 "c:/ad/jack/src/game/aicookie.cpp"
// The file name is made up (the original's isn't known).
// The AI cookies (game/aicookie.h). The names are made up; the functions whose purpose is unknown
// keep their address names.
// NON-MATCHING: 2 of 23 functions still differ (each has a note).
#include <new>
#include <set>
#include <string.h>
#include "elem/bent/scratch.h"
#include "game/aicookie.h"

extern "C" int strcasecmp(const char* a, const char* b);
extern "C" int strncasecmp(const char* a, const char* b, size_t n);

// 0x800EB5EC
void deleteCookieSet(AICookieSet* set)
{
    delete set;
}

// 0x800EB670
void removeCookie(AICookieSet* set, AICookie* cookie)
{
    set->erase(cookie);
    delete cookie;
}

// 0x800EB83C
int fn_800EB83C(AICookieSet* set, int flags, ScratchVector<AICookie*>& out)
{
    // NON-MATCHING: 18 of 110 instructions differ (ours has 1 fewer), starting before the call to
    // ScratchBlock::resizeBytes.
    out.clear();
    for (AICookieSet::iterator it = set->begin(); it != set->end(); ++it) {
        if ((*it)->mFlags == flags) {
            out.push_back(*it);
        }
    }
    return out.size();
}

// 0x800EB9F4
int parseFlags(const char* names)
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
void moveCookie(AICookie* cookie, const Vec& pos)
{
    cookie->setBounds(AABox(pos, pos));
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
AICookieSet* newCookieSet()
{
    return new AICookieSet;
}

// 0x800EC8B4
AICookie* addCookie(AICookieSet* set, const char* name, int data)
{
    AICookie* cookie = new AICookie;
    cookie->mFlags = parseFlags(name + s_cookiePrefixLength);
    cookie->mSource = data;
    set->insert(cookie);
    return cookie;
}

// 0x800EC954
int findCookies(AICookieSet* set, const char* names, ScratchVector<AICookie*>& out)
{
    return fn_800EB83C(set, parseFlags(names), out);
}

#include "elem/unk_static88.h"

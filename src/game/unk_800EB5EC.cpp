#line 2 "c:/ad/jack/src/game/unk_800EB5EC.cpp"
// The AI cookies (game/unk_800EB5EC.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 2 of 23 functions still differ (each has a note).
#include <new>
#include <set>
#include <string.h>
#include "elem/bent/unk_80191A1C.h"
#include "game/unk_800EB5EC.h"

extern "C" int strcasecmp(const char* a, const char* b);
extern "C" int strncasecmp(const char* a, const char* b, unsigned int n);

void fn_800EB5EC(Set_800EC88C* s)
{
    delete s;
}

void fn_800EB670(Set_800EC88C* s, Class_800EC8B4* c)
{
    s->erase(c);
    delete c;
}

int fn_800EB83C(Set_800EC88C* s, int flags, ScratchVector<Class_800EC8B4*>& out)
{
    // NON-MATCHING: 18 of 110 instructions differ (ours has 1 fewer), starting before the call to
    // ScratchBlock::resizeBytes.
    out.clear();
    for (Set_800EC88C::iterator it = s->begin(); it != s->end(); ++it) {
        if ((*it)->unk58 == flags) {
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

static int lbl_803BFFEC = strlen("AICookie/");

void fn_800EC7F0(Class_800EC8B4* c, const Vec& p)
{
    c->setBounds(AABox(p, p));
}

void fn_800EC844()
{
}

int fn_800EC848(const char* name)
{
    return name && !strncasecmp(name, "AICookie/", lbl_803BFFEC);
}

Set_800EC88C* fn_800EC88C()
{
    return new Set_800EC88C;
}

Class_800EC8B4* fn_800EC8B4(Set_800EC88C* s, const char* name, int data)
{
    Class_800EC8B4* c = new Class_800EC8B4;
    c->unk58 = fn_800EB9F4(name + lbl_803BFFEC);
    c->unk5C = data;
    s->insert(c);
    return c;
}

int fn_800EC954(Set_800EC88C* s, const char* names, ScratchVector<Class_800EC8B4*>& out)
{
    return fn_800EB83C(s, fn_800EB9F4(names), out);
}

#include "elem/unk_static88.h"

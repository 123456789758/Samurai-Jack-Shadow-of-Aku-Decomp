#ifndef GAME_AICOOKIE_H
#define GAME_AICOOKIE_H
// The file name is made up (the original's isn't known).
// The AI cookies (game/aicookie.cpp): points of the level named "AICookie/<flags>" (flags
// "boss", "spawn", "escape", "path00"-"path15", separated by ';'), kept as box tree leaves in a set
// (the sim's unk100) that the AI queries by flags. The names are made up, and the unmatched
// functions keep their address names.
#include <set>
#include "elem/bent/boxtree.h"

class AICookie : public BoxTreeLeaf {
public:
    ~AICookie() {}
    /* 0x58 */ int mFlags;
    /* 0x5C */ int mSource;  // what it was made for (the critter generator's point)
};

// A set with no constructor of its own: its synthesized one is out of line
class AICookieSet : public std::set<AICookie*> {
    // 0x800ECAA4: the implicit constructor
};
typedef AICookieSet Set_800EC88C;

void deleteCookieSet(Set_800EC88C* s);  // deletes the set
void removeCookie(Set_800EC88C* s, AICookie* c);  // removes and deletes one
int fn_800EB83C(Set_800EC88C* s, int flags, ScratchVector<AICookie*>& out);  // those flags
int fn_800EB9F4(const char* names);  // the flags of "name;name;..."
void moveCookie(AICookie* c, const Vec& p);  // moves one
void fn_800EC844();
int isCookieName(const char* name);  // whether it names a cookie
Set_800EC88C* newCookieSet();  // a new set
AICookie* addCookie(Set_800EC88C* s, const char* name, int data);  // adds one
int findCookies(Set_800EC88C* s, const char* names, ScratchVector<AICookie*>& out);

#endif

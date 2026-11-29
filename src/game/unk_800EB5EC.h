#ifndef GAME_UNK_800EB5EC_H
#define GAME_UNK_800EB5EC_H
// The AI cookies (game/unk_800EB5EC.cpp): points of the level named "AICookie/<flags>" (flags
// "boss", "spawn", "escape", "path00"-"path15", separated by ';'), kept as box tree leaves in a
// set (the sim's unk100) that the AI queries by flags. All names are placeholders (see CLAUDE.md).
#include <set>
#include "elem/bent/unk_8017CF2C.h"

class Class_800EC8B4 : public Class_8017DEF8 {
public:
    ~Class_800EC8B4() {}
    int unk58;  // flags
    int unk5C;  // what it was made for (the critter generator's point)
};

// A set with no constructor of its own: its synthesized one is out of line
class Class_800ECAA4 : public std::set<Class_800EC8B4*> {
};
typedef Class_800ECAA4 Set_800EC88C;

void fn_800EB5EC(Set_800EC88C* s);  // deletes the set
void fn_800EB670(Set_800EC88C* s, Class_800EC8B4* c);  // removes and deletes one
int fn_800EB83C(Set_800EC88C* s, int flags, Class_80191A44_Vec<Class_800EC8B4*>& out);  // those flags
int fn_800EB9F4(const char* names);  // the flags of "name;name;..."
void fn_800EC7F0(Class_800EC8B4* c, const Vec& p);  // moves one
void fn_800EC844();
int fn_800EC848(const char* name);  // whether it names a cookie
Set_800EC88C* fn_800EC88C();  // a new set
Class_800EC8B4* fn_800EC8B4(Set_800EC88C* s, const char* name, int data);  // adds one
int fn_800EC954(Set_800EC88C* s, const char* names, Class_80191A44_Vec<Class_800EC8B4*>& out);

#endif

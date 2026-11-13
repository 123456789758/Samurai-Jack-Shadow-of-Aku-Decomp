#line 2 "c:/ad/jack/src/game/unk_800ECB38.cpp"
// The point sets by name (game/unk_800ECB38.h). All names are placeholders (see CLAUDE.md).
#include <new>
#include <map>
#include <string.h>
#include "game/unk_800ECB38.h"

struct Struct_800ECB38_Less {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) < 0; }
};

std::map<const char*, Class_800ECB38*, Struct_800ECB38_Less> lbl_8035A3EC;

void Class_800ECB38::fn_800ECB38(const char* name)
{
    lbl_8035A3EC[name] = this;
}

void Class_800ECB38::fn_800ECC20()
{
    std::map<const char*, Class_800ECB38*, Struct_800ECB38_Less>::iterator it;
    for (it = lbl_8035A3EC.begin(); it != lbl_8035A3EC.end(); ++it) {
        if (it->second == this) {
            lbl_8035A3EC.erase(it);
            return;
        }
    }
}

Class_800ECB38* fn_800ECCE8(const char* name)
{
    std::map<const char*, Class_800ECB38*, Struct_800ECB38_Less>::const_iterator it = lbl_8035A3EC.find(name);
    if (it == lbl_8035A3EC.end()) {
        return 0;
    }
    return it->second;
}

Class_800ECB38::~Class_800ECB38()
{
    fn_800ECC20();
}

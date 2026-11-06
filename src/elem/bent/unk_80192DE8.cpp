#line 2 "c:/ad/jack/src/elem/bent/unk_80192DE8.cpp"
// The timer/event manager singleton (the manager itself is elem/bent/unk_80190F58.cpp).
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <memory>

#include "elem/bent/unk_80190F58.h"

Class_80192DE8* fn_80192DE8()
{
    static std::auto_ptr<Class_80192DE8> lbl_803C03E4(new Class_80192DE8(1));
    return lbl_803C03E4.get();
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"

#line 2 "c:/ad/jack/src/elem/bent/unk_80192DE8.cpp"
// The global task manager (the class is in elem/bent/unk_80190F58.cpp).
#include <new>
#include <memory>

#include "elem/bent/unk_80190F58.h"

// 0x80192DE8
TaskManager* getTaskManager()
{
    static std::auto_ptr<TaskManager> manager(new TaskManager(1));
    return manager.get();
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"

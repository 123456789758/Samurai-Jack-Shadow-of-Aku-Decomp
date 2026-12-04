#line 2 "c:/ad/jack/src/elem/bent/globaltasks.cpp"
// The file name is made up (the original's isn't known).
// The global task manager (the class is in elem/bent/taskmanager.cpp).
#include <new>
#include <memory>

#include "elem/bent/taskmanager.h"

// 0x80192DE8
TaskManager* getTaskManager()
{
    static std::auto_ptr<TaskManager> manager(new TaskManager(1));
    return manager.get();
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"

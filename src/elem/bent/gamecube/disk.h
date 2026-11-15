#ifndef ELEM_BENT_GAMECUBE_DISK_H
#define ELEM_BENT_GAMECUBE_DISK_H
// Asynchronous file access (elem/bent/gamecube/disk.cpp). All names are placeholders (see
// CLAUDE.md).

// Completion callback; gets the result (a file descriptor, a length or the bytes read). The
// resource file's callbacks (elem/mud/ResourceFile.cpp) override it; the virtual is named after
// the first of them.
class Class_80196DB4_Callback {
public:
    virtual void fn_8013B0B0(int result);
};

void fn_801974F0(const char* path, Class_80196DB4_Callback* cb);  // opens a file
void fn_80196F34(int fd, Class_80196DB4_Callback* cb);  // closes it
void fn_80197670(int fd, int offset, void* buf, int size, Class_80196DB4_Callback* cb);  // reads

#endif

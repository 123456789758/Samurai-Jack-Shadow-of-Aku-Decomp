#ifndef ELEM_BENT_GAMECUBE_DISK_H
#define ELEM_BENT_GAMECUBE_DISK_H
// The file name is made up (the original's isn't known).
// Asynchronous file access (elem/bent/gamecube/disk.cpp).

// Completion callback; gets the result (a file descriptor, a length or the bytes read). The
// resource file's callbacks (elem/mud/ResourceFile.cpp) override it.
class DiskCallback {
public:
    virtual void onDone(int result);
};

void diskOpen(const char* path, DiskCallback* callback);  // the callback gets the descriptor, or -1
void diskClose(int fd, DiskCallback* callback);
void diskRead(int fd, int offset, void* buf, int size, DiskCallback* callback);  // gets the bytes read

#endif

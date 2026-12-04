#ifndef ELEM_MUD_RESOURCEMANAGER_H
#define ELEM_MUD_RESOURCEMANAGER_H
// The file name is made up (the original's isn't known).
// The resource manager's file names and the lookup of resources (elem/mud/resourcemanager.cpp)
#include <string.h>
#include <set>
#include "elem/bent/scratch.h"

class ResourceSet;

// A file name
class FileName {
public:
    FileName() { mText[0] = 0; }
    FileName(const char* text)
    {
        if (text) {
            strlcpy(mText, text, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }
    FileName(const FileName& other)
    {
        if (other.mText) {
            strlcpy(mText, other.mText, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }
    FileName& operator+=(const char* text)
    {
        if (text) {
            strlcat(mText, text, sizeof(mText));
        }
        return *this;
    }

    /* 0x000 */ char mText[0x104];
};

struct FileNameLess : public std::binary_function<FileName, FileName, bool> {
    bool operator()(const FileName& left, const FileName& right) const
    {
        return strcmp(left.mText, right.mText) < 0;
    }
};

typedef std::set<FileName, FileNameLess> FileNameSet;

void* findResource(const char* name, unsigned long type, ResourceSet* set);  // in every set without one
void setPermanentFiles(const FileNameSet& names, int wait);
int isLoading(ResourceSet* set);  // in every set without one
void packDefaultPool();  // elem/mud/ResourceFile.cpp

#endif

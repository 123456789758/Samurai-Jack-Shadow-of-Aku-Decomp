#line 2 "c:/ad/jack/src/elem/mud/bodynode.cpp"
// The file name is made up (the original's isn't known).
// The "body" node (the registered type name, elem/mud/noderegistry.cpp): plays voice lines. One
// of eight names replaces "body" in its resource's name, and a talking model
// (elem/mud/talkingmodel.cpp) plays it.
#include "elem/macros.h"
#include <new>
#include <string>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/levelrequest.h"
#include "elem/mud/transform.h"
#include "elem/mud/relativearray.h"
#include "elem/mud/inplacevector.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
void* findResource(const char* name, unsigned long type, ResourceSet* fileSet);  // a resource
inline void* findSound(const char* name, ResourceSet* fileSet);  // a sound (defined at the end)
void formatFilePath(char* buf, const char* fmt, ...);
CellList getNodeCells(Node* node);  // the node's cells

// The talking model (elem/mud/talkingmodel.cpp), as far as this file uses it: its virtual
// destructor is reached through the base at 0x58 (the renderable), whose vtable pointer is at
// 0x14 in it.
struct TalkingModelSimPart {
    /* 0x00 */ char unk0[0x58];
};

class TalkingModelRenderPart {
    /* 0x00 */ char unk0[0x14];
    /* 0x14 vtable */

public:
    virtual ~TalkingModelRenderPart();
};

class TalkingModel : public TalkingModelSimPart, public TalkingModelRenderPart {
public:
    TalkingModel();
    virtual ~TalkingModel();
    void loadModel(const char* name);
    void setPlacement(const Mat& matrix, const CellList& cells);
    void playAnimation(const char* name, int flags);  // a line
    void unloadModel();
    void stopAnimation();

    /* 0x70 */ char unk70[0x118];  // the rest (0x188 bytes in all)
};

class BodyNode : public FollowerNode {
public:
    BodyNode();
    virtual ~BodyNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void saveState(std::vector<char>& out);
    virtual int loadState(ReadCursor& in);
    virtual void updateNode(unsigned long flags);
    virtual void fn_v23();

    void playLine();  // the one attribute 6 picks
    void updateActive();  // unused: the same as updateNode's

    /* 0x24 */ const char* mResourceName;
    /* 0x28 */ const char* mLineNames[8];
    /* 0x48 */ TalkingModel* mTalkingModel;
    /* 0x4C */ int unk4C;
    /* 0x50 */ void* mSound;  // "<resource>_sfx"
    /* 0x54 */ int mActive;  // attribute 4 set and the scale nonzero
    /* 0x58 */ int mEnabled;  // saved
};

// The body node's part of its NodeDef
struct BodyNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ int mResourceName;  // self-relative
    /* 0x2C */ RelativeArray mLineNames;  // self-relative offsets
};

// 0x80153C68
int BodyNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const BodyNodeDef* def = (const BodyNodeDef*)mDef;
    const int* name = &def->mResourceName;
    mResourceName = (const char*)name + *name;
    if (!mResourceName) {
        return 0;
    }
    const RelativeArray* lines = &def->mLineNames;
    for (int i = 0; i < ARRAY_SIZE(mLineNames); i++) {
        const int* offsets = lines->begin();
        mLineNames[i] = (const char*)&offsets[i] + offsets[i];
    }
    mTalkingModel = new TalkingModel;
    PathBuffer sfx;
    formatFilePath(sfx.mText, "%s_sfx", mResourceName);
    mSound = findSound(sfx.mText, 0);
    return 1;
}

// 0x80153D40
void BodyNode::playLine()
{
    // std::max/std::min: their reference temporaries keep line in memory
    int line = (int)(mAttributes[6] - 1.0f);
    line = std::max(0, line);
    line = std::min(7, line);
    mTalkingModel->stopAnimation();
    std::string path(mResourceName);
    path = path.substr(0, path.rfind("body"));
    path += mLineNames[line];
    mTalkingModel->playAnimation(path.c_str(), mAttributes[8] != 0.0f ? 2 : 4);
}

// 0x801542BC
void BodyNode::updateNode(unsigned long flags)
{
    if (!mEnabled) {
        return;
    }
    if (flags & 0x40000000) {
        mTalkingModel->setPlacement(getFollowedMatrix(), getNodeCells(this));
    }
    if (flags & 0x11) {
        int active = 0;
        if (mAttributes[4] != 0.0f) {
            active = getWorldScale() != 0.0f;
        }
        int changed = mActive != active;
        mActive = active;
        if (changed) {
            if (active) {
                mTalkingModel->loadModel(mResourceName);
                if (!mSound) {
                    char sfx[0x104];
                    sfx[0] = 0;
                    formatFilePath(sfx, "%s_sfx", mResourceName);
                    mSound = findSound(sfx, 0);
                }
            } else {
                mTalkingModel->unloadModel();
            }
        }
    }
    if (flags & 0x40) {
        playLine();
    }
}

// 0x80154454
void BodyNode::saveState(std::vector<char>& out)
{
    FollowerNode::saveState(out);
    out.insert(out.end(), (char*)&mEnabled, (char*)(&mEnabled + 1));
}

// 0x80154CF4
void fn_80154CF4()
{
}

// 0x80154CF8
void BodyNode::fn_v23()
{
}

// 0x80154CFC
BodyNode::BodyNode() : mResourceName(0), mTalkingModel(0), mActive(0), mEnabled(1)
{
}

// 0x80154D50
BodyNode::~BodyNode()
{
    if (mTalkingModel) {
        delete mTalkingModel;
    }
}

// 0x80154DC0
// Formats into a 0x104-byte path (unused)
static void formatPath(char* path, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(path, 0x104, fmt, args);
    path[0x103] = 0;
}

// 0x80154E74
int BodyNode::postInit(NodeInitContext* ctx)
{
    if (!FollowerNode::postInit(ctx)) {
        return 0;
    }
    return 1;
}

// 0x80154EA4
void BodyNode::updateActive()
{
    int active = 0;
    if (mAttributes[4] != 0.0f) {
        active = getWorldScale() != 0.0f;
    }
    int changed = mActive != active;
    mActive = active;
    if (changed) {
        if (active) {
            mTalkingModel->loadModel(mResourceName);
            if (!mSound) {
                PathBuffer sfx;
                formatFilePath(sfx.mText, "%s_sfx", mResourceName);
                mSound = findSound(sfx.mText, 0);
            }
        } else {
            mTalkingModel->unloadModel();
        }
    }
}

// 0x80154F80
// Two empty functions nothing calls (the original has them here, global)
extern "C" void fn_80154F80()
{
}

// 0x80154F84
extern "C" void fn_80154F84()
{
}

// Reads up to size bytes and returns how many it read (elem/mud/nodegraph.cpp has a copy)
static inline unsigned long readBytes(ReadCursor& in, void* dest, unsigned long size)
{
    unsigned long count = size;
    if (count > (unsigned long)(in.mEnd - in.mPos)) {
        count = in.mEnd - in.mPos;
    }
    char* out = (char*)dest;
    const char* end = in.mPos + count;
    while (in.mPos < end) {
        *out++ = *in.mPos++;
    }
    return count;
}

// 0x80154F88
int BodyNode::loadState(ReadCursor& in)
{
    int loaded = FollowerNode::loadState(in);
    return readBytes(in, &mEnabled, 4) == 4 && loaded;
}

// 0x80155048
// The 'wave' lookup; this copy is unreferenced (calls go to the first one)
inline void* findSound(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), fileSet);
}

#include "elem/unk_static88.h"

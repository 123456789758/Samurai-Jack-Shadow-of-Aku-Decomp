#line 2 "c:/ad/jack/src/elem/mud/effecthandle.cpp"
// The file name is made up (the original's isn't known).
// A handle to a running effect graph and its sound ("<name>_sfx", elem/mud/effecthandle.h).
#include "elem/macros.h"
#include <new>
#include <stdarg.h>
#include "elem/mud/levelrequest.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

struct Struct_803C020C {
    /* 0x00 */ char unk0[0xB0];
    /* 0xB0 */ TaskManager* unkB0;
    /* 0xB4 */ char unkB4[0x4];
    /* 0xB8 */ void* unkB8;
    /* 0xBC */ void* unkBC;
};

extern Struct_803C020C* g_sim;

void playSoundOnce(void* sound, int a, int b, const Vec& pos);
class ResourceSet;
void* findSound(const char* name, ResourceSet* a);
void* findNodeResource(const char* name, ResourceSet* a);
void formatFilePath(char* buf, const char* fmt, ...);
void* findResource(const char* name, unsigned long tag, ResourceSet* a);

// 0x800FDB24
// Plays the sound at the matrix (or the parent's) and starts the graph
void EffectHandle::start(void* res, void* sound, const CellList* cells,
                         unsigned long flags, EffectHost* parent, const Mat* matrix,
                         TaskManager* manager, int priority)
{
    release();
    if (!res && !sound) {
        return;
    }
    if (sound) {
        if (parent || matrix) {
            Mat at;
            if (matrix) {
                at = *matrix;
            } else {
                at = g_identity;
                parent->getMatrix(at);
            }
            playSoundOnce(sound, 0x20, 0, *(const Vec*)at.mValues[3]);
        } else {
            playSoundOnce(sound, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    if (res) {
        void* scene = flags & 8 ? g_sim->unkB8 : g_sim->unkBC;
        EffectGraph* effect = new EffectGraph(manager, priority);
        if (effect && effect->initEffect(res, cells, parent, scene, matrix)) {
            mFlags = flags;
            Ref::operator=(effect);
            if (flags & 4) {
                effect->setFlags(4);
            }
        }
    }
}

inline EffectGraph* EffectHandle::graph()
{
    return static_cast<EffectGraph*>(get());
}

// 0x800FDDC8
void EffectHandle::release()
{
    if (!graph()) {
        return;
    }
    if (mFlags & 1) {
        graph()->stop(0);
    }
    if (mFlags & 2) {
        graph()->setParent(0);
    }
    Ref::operator=(0);
    mFlags = 0;
}

// 0x800FE1A0
EffectHandle::EffectHandle()
{
    mFlags = 0;
}

// 0x800FE1B8
EffectHandle::~EffectHandle()
{
    release();
}

void EffectHandle::fn_800FE22C(const char* name, const CellList* cells,
                                 unsigned long flags, EffectHost* parent, const Mat* m,
                                 TaskManager* mgr, int priority)
{
    if (name && *name) {
        PathBuffer buf;
        formatFilePath(buf.mText, "%s_sfx", name);
        void* sound = findSound(buf.mText, 0);
        start(findNodeResource(name, 0), sound, cells, flags, parent, m, mgr, priority);
    }
}

void EffectHandle::fn_800FE2E8(const char* name, const CellList* cells,
                                 unsigned long flags, EffectHost* parent, const Mat* m,
                                 int priority)
{
    if (priority == -1) {
        priority = 9;
    }
    TaskManager* mgr = g_sim->unkB0;
    if (name && *name) {
        PathBuffer buf;
        formatFilePath(buf.mText, "%s_sfx", name);
        void* sound = findSound(buf.mText, 0);
        start(findNodeResource(name, 0), sound, cells, flags, parent, m, mgr, priority);
    }
}

// 0x800FE3B8
void EffectHandle::stop(int now)
{
    if (graph()) {
        graph()->stop(now);
    }
}

// 0x800FE404
void EffectHandle::detach()
{
    if (graph()) {
        graph()->setParent(0);
    }
}

// 0x800FE454
void EffectHandle::setMatrix(const Mat& matrix)
{
    if (graph()) {
        graph()->setMatrix(matrix);
    }
}

// 0x800FE4A0
void EffectHandle::setCells(const CellList& cells)
{
    if (graph()) {
        graph()->fn_8015710C(cells);
    }
}

// 0x800FE4EC
void EffectHandle::setParentBone(const char* bone)
{
    if (graph()) {
        graph()->setParentBone(bone);
    }
}

// 0x800FE538
Node* EffectHandle::findNamedNode(const char* name)
{
    if (graph()) {
        return graph()->findNamedNode(name);
    }
    return 0;
}

// 0x800FE58C
Node* EffectHandle::findTransformNode(const char* name)
{
    if (graph()) {
        return (Node*)graph()->findTransformNode(name);
    }
    return 0;
}

// 0x800FE5E0
bool EffectHandle::isEmpty()
{
    return graph() == 0;
}

// 0x800FE600
EffectGraph* EffectHandle::getEffectGraph()
{
    return graph();
}

// 0x800FE61C
// Formats into a 0x104-byte path (unreferenced)
void formatResourcePath(char* path, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(path, 0x104, fmt, args);
    path[0x103] = 0;
}

// 0x800FE6D0
// The resource lookups (unreferenced copies)
void* lookupWave(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), fileSet);
}

// 0x800FE6FC
void* lookupNodeGraph(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), fileSet);
}

#include "elem/unk_static48.h"
#include "elem/unk_static88.h"

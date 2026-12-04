#ifndef ELEM_MUD_EFFECTHANDLE_H
#define ELEM_MUD_EFFECTHANDLE_H
// The file name is made up (the original's isn't known).
// A handle to a running effect graph (elem/mud/effecthandle.cpp): it is in the graph's list of
// handles, which clears it when the graph goes away.
#include "elem/mud/effecthost.h"
#include "elem/bent/vecmath.h"
#include "elem/weakref.h"

// Not the node graph or effect graph headers: elem/mud/animatedmodel.cpp, which uses the handle,
// has no "NULL" from elem/mud/nodegraph.h in .rodata. The other files include them in front.
class Node;
class NodeGraph;
class EffectGraph;

class EffectHandle : public WeakRef<NodeGraph> {
public:
    typedef WeakRef<NodeGraph> Ref;

    EffectHandle();
    ~EffectHandle();
    EffectGraph* graph();  // inline (elem/mud/effecthandle.cpp)

    void start(void* res, void* sound, const CellList* cells, unsigned long flags,
               EffectHost* parent, const Mat* matrix, TaskManager* manager, int priority);
    void release();  // with what mFlags asks for
    void startNamed(const char* name, const CellList* cells, unsigned long flags,  // starts one by name
                     EffectHost* parent, const Mat* matrix, TaskManager* manager, int priority);
    void startNamedSim(const char* name, const CellList* cells, unsigned long flags,  // on the sim's scheduler
                     EffectHost* parent, const Mat* matrix, int priority);
    void stop(int now);
    void detach();  // from its parent
    void setMatrix(const Mat& matrix);
    void setCells(const CellList& cells);
    void setParentBone(const char* bone);
    Node* findNamedNode(const char* name);
    Node* findTransformNode(const char* name);
    bool isEmpty();
    EffectGraph* getEffectGraph();

    // (0x00 WeakRef)
    /* 0x08 */ unsigned long mFlags;  // 1 stop on release, 2 detach on release, 4 stop with the
                                     // parent, 8 the other allocator
};

#endif

#ifndef ELEM_MUD_ATTACHEDEFFECT_H
#define ELEM_MUD_ATTACHEDEFFECT_H
// The file name is made up (the original's isn't known).
// An effect attached to a parent object (at one of its bones) or placed in the world
// (elem/mud/attachedeffect.cpp). It is its effect graph's parent.
#include "elem/mud/effecthandle.h"
#include "elem/mud/cellposition.h"

// A link to a parent object (its list of children is at its start)
class ParentLink : public RefLink {
public:
    ParentLink()
    {
        mList = 0;
        mNext = 0;
    }
    ~ParentLink()
    {
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
    }
    EffectHost* get() { return (EffectHost*)mList; }
    void set(EffectHost* parent)  // moves it to the parent's list (or to none)
    {
        RefList* list = parent ? &parent->mChildren : 0;
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
        if (list) {
            mList = list;
            mNext = list->mFirst;
            list->mFirst = this;
        } else {
            mList = 0;
            mNext = 0;
        }
    }
};

class AttachedEffect : public EffectHost {
public:
    // 0x801088B0: the implicit destructor
    AttachedEffect();
    virtual void getMatrix(Mat& matrix);  // the parent's bone's
    virtual void fn_v02(CellList& out);  // the cells
    virtual int findBone(const char* name);  // the graph's transform nodes are its bones
    virtual void getBone(int bone, BoneInfo* out);

    void placeInWorld(const char* name, const CellPosition* at, unsigned long flags);  // places it
    void attach(const char* name, EffectHost* parent, const char* bone, unsigned long flags);
    CellPosition getNodePosition(const char* name);  // a transform node's position, and its cell
    bool isFinished();
    EffectGraph* getEffectGraph();
    Node* findTransformNode(const char* name);
    void setPosition(float x, float y, float z);
    void fn_80108A54();  // empty
    void stop();

    // (0x00 EffectHost, its vtable at 0x04)
    /* 0x08 */ EffectHandle mEffect;
    /* 0x14 */ ParentLink mParent;
    /* 0x1C */ int mParentBone;
    /* 0x20 */ CellId mCell;
};

#endif

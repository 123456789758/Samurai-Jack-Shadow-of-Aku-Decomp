#line 2 "c:/ad/jack/src/elem/unk_801592AC.cpp"
// A set of models ('body') by id, each optionally attached to a bone of another one; the list is
// kept in an order where a model comes after the one it is attached to. Most functions pass a
// call on to one model or to all of them (AnimatedModel::mModels, a model per animation channel,
// elem/mud/unk_8012E958.cpp). The names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"
#include "elem/mud/unk_800FD99C.h"
#include "game/unk_800F0768.h"
#include "elem/unk_8008D2AC.h"

ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class TaskManager;

struct ModelSetEntry : public CircularNode {
    ModelSetEntry(void* res, TaskManager* manager) : mModel(res, manager) {}

    /* 0x000 CircularNode */
    /* 0x008 */ Class_800F0F28 mModel;
    /* 0x1BC */ ModelSetEntry* mParent;  // the one it is attached to
    /* 0x1C0 */ int mId;
    /* 0x1C4 */ int mParentId;  // the id of the one it is attached to, or -1
    /* 0x1C8 */ char mBone[0x40];  // the joint or attachment point it is attached to
    /* 0x208 */ int mBoneIndex;  // in the parent
};

class ModelSet : public ListHead {
public:
    ModelSet(TaskManager* manager);
    ~ModelSet();
    void fn_801592AC();  // reorders and reattaches the models
    Vec getAttachPointPos(const char* bone);
    void fn_801594D8(const Vec4& a, const Vec4& b);
    void fn_80159560(float t);
    int addModel(int id, void* res, int parent, const char* bone);
    int removeModel(int id);
    ModelSetEntry* findEntry(int id);
    void* findAttachPoint(const char* bone);
    float getAnimTime(int id);
    float getAnimProgress(int id);
    int getAnimFlags(int id);
    void playAnim(int id, void* anim, int flags);
    void playAnim(void* anim, int flags);
    void fn_801599E8(float time);
    void setAnimSpeed(float speed, int id);
    void setAnimSpeed(float speed);
    void setAnimTime(float time, int id);
    void setAnimTime(float time);
    void setMarker(float time, int id);
    void setMarker(float time);
    void setAnimProgress(float fraction, int id);
    void setAnimProgress(float fraction);
    void setMarkerProgress(float fraction, int id);
    void setMarkerProgress(float fraction);
    void setBlendTime(float time, int id);
    void setBlendTime(float time);
    void setMirrored(int mirrored);
    void fn_80159EF4();
    void draw(int renderable, int pass, int keep, float alpha, float lod);
    void fn_80159FF4();
    void setMeshMaterial(int id, int material);
    Class_800F0F28* getModel(int id);
    const Class_800F0F28* getModel(int id) const;
    int getParentId(int id);
    const char* getAttachBone(int id);

    /* 0x0 ListHead */
    /* 0x8 */ TaskManager* mManager;
    /* 0xC */ int mMirrored;  // given to each model
};

ModelSetEntry* findModelEntry(ListHead* list, int id);  // defined at the end: the original doesn't inline it

void ModelSet::fn_801592AC()
{
    CircularNode tmp;
    if (next != this) {
        CircularNode* first = next;
        unlinkNode(this);
        insertRingAfter(tmp.prev, first);
    }
    while (tmp.next != &tmp) {
        ModelSetEntry* e;
        CircularNode* n = tmp.next;
        if (n->empty()) {
            e = 0;
        } else {
            unlinkNode(n);
            e = static_cast<ModelSetEntry*>(n);
        }
        moveToBack(this, e);
        e->mParent = 0;
        while (e->mParentId != -1 && !e->mParent) {
            ModelSetEntry* p = findEntry(e->mParentId);
            if (p) {
                e->mParent = p;
                e->mBoneIndex = p->mModel.fn_800F0768(e->mBone);
                break;
            }
            p = findModelEntry((ListHead*)&tmp, e->mParentId);
            if (!p) {
                break;
            }
            e->mParent = p;
            e->mBoneIndex = p->mModel.fn_800F0768(e->mBone);
            moveToBack(e, p);
            e = p;
        }
    }
}

// 0x80159430
Vec ModelSet::getAttachPointPos(const char* bone)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        if (static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F4A60(bone)) {
            return static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F52B8(bone);
        }
    }
    return Vec(0.0f, 0.0f, 0.0f);
}

void ModelSet::fn_801594D8(const Vec4& a, const Vec4& b)
{
    // NON-MATCHING: 22 of 34 instructions differ.
    for (ListIterator it = begin(); it != end(); ++it) {
        ModelSetEntry* e = static_cast<ModelSetEntry*>(&*it);
        e->mModel.unk5C = a;
        e->mModel.unk6C = b;
    }
}

void ModelSet::fn_80159560(float t)
{
    // NON-MATCHING: 13 of 48 instructions differ, starting before the call to
    // Class_800F0F28::fn_800F40F0.
    for (ListIterator it = begin(); it != end(); ++it) {
        BoneInfo b;
        const Mat* m = &g_identity;
        if (static_cast<ModelSetEntry*>(&*it)->mParent) {
            static_cast<ModelSetEntry*>(&*it)->mParent->mModel.fn_800F40F0(static_cast<ModelSetEntry*>(&*it)->mBoneIndex, &b);
            if (b.mHasMatrix) {
                m = &b.mMatrix;
            }
        }
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F1F80(t, *m);
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F2A58();
    }
}

// 0x80159690
ModelSet::ModelSet(TaskManager* manager) : mManager(manager), mMirrored(0) {}

// Copies a name into a 0x40-byte buffer (none: empty)
static inline void copyBoneName(char* dst, const char* src)
{
    if (src) {
        strlcpy(dst, src, 0x40);
    } else {
        dst[0] = 0;
    }
}

// 0x801596AC
int ModelSet::addModel(int id, void* res, int parent, const char* bone)
{
    removeModel(id);
    ModelSetEntry* entry = new ModelSetEntry(res, mManager);
    entry->mId = id;
    entry->mParentId = parent;
    copyBoneName(entry->mBone, bone);
    if (entry) {
        Class_800F0F28& model = entry->mModel;
        model.unk1B0_f.b31 = mMirrored;
        moveToBack(this, entry);
        fn_801592AC();
        return 1;
    }
    return 0;
}

// 0x80159770
int ModelSet::removeModel(int id)
{
    ModelSetEntry* entry = findEntry(id);
    if (entry) {
        delete entry;
        fn_801592AC();
        return 1;
    }
    return 0;
}

// 0x801597E4
ModelSetEntry* ModelSet::findEntry(int id)
{
    return findModelEntry(this, id);
}

// 0x80159804
void* ModelSet::findAttachPoint(const char* bone)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        void* point = static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F4A60(bone);
        if (point) {
            return point;
        }
    }
    return 0;
}

// 0x8015987C
float ModelSet::getAnimTime(int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        return entry->mModel.fn_800F4F54();
    }
    return 0.0f;
}

// 0x801598B8
float ModelSet::getAnimProgress(int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        return entry->mModel.fn_800F4FBC();
    }
    return 0.0f;
}

// 0x801598F4
int ModelSet::getAnimFlags(int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        return entry->mModel.fn_800F4F2C();
    }
    return 0;
}

// 0x8015992C
void ModelSet::playAnim(int id, void* anim, int flags)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.fn_800F13A0((int)anim, flags);
    }
}

// 0x80159974
void ModelSet::playAnim(void* anim, int flags)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F13A0((int)anim, flags);
    }
}

// 0x801599E8
void ModelSet::fn_801599E8(float time)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F4ED8(time, 0);
    }
}

// 0x80159A60
void ModelSet::setAnimSpeed(float speed, int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.fn_800F4E98(speed);
    }
}

// 0x80159AA0
void ModelSet::setAnimSpeed(float speed)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F4E98(speed);
    }
}

// 0x80159B14
void ModelSet::setAnimTime(float time, int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.fn_800F4F40(time);
    }
}

// 0x80159B54
void ModelSet::setAnimTime(float time)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F4F40(time);
    }
}

// 0x80159BC8
void ModelSet::setMarker(float time, int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.fn_800F4F7C(time);
    }
}

// 0x80159C08
void ModelSet::setMarker(float time)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F4F7C(time);
    }
}

// 0x80159C7C
void ModelSet::setAnimProgress(float fraction, int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.fn_800F4F40(fraction * entry->mModel.fn_800F4FF4());
    }
}

// 0x80159CD0
void ModelSet::setAnimProgress(float fraction)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        ModelSetEntry* entry = static_cast<ModelSetEntry*>(&*it);
        entry->mModel.fn_800F4F40(fraction * entry->mModel.fn_800F4FF4());
    }
}

// 0x80159D50
void ModelSet::setMarkerProgress(float fraction, int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.fn_800F4F7C(fraction * entry->mModel.fn_800F4FF4());
    }
}

// 0x80159DA4
void ModelSet::setMarkerProgress(float fraction)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        ModelSetEntry* entry = static_cast<ModelSetEntry*>(&*it);
        entry->mModel.fn_800F4F7C(fraction * entry->mModel.fn_800F4FF4());
    }
}

// 0x80159E24
void ModelSet::setBlendTime(float time, int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.unk54 = time;
    }
}

// 0x80159E5C
void ModelSet::setBlendTime(float time)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.unk54 = time;
    }
}

// 0x80159EA0
void ModelSet::setMirrored(int mirrored)
{
    mMirrored = mirrored;
    for (ListIterator it = begin(); it != end(); ++it) {
        Class_800F0F28& model = static_cast<ModelSetEntry*>(&*it)->mModel;
        model.unk1B0_f.b31 = mirrored;
    }
}

// 0x80159EF4
void ModelSet::fn_80159EF4()
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F5384();
    }
}

// 0x80159F58
void ModelSet::draw(int renderable, int pass, int keep, float alpha, float lod)
{
    for (ListIterator it = begin(); it != end(); ++it) {
        static_cast<ModelSetEntry*>(&*it)->mModel.fn_800F2F94((Renderable*)renderable, pass, keep, alpha, lod);
    }
}

// 0x80159FF4
void ModelSet::fn_80159FF4()
{
    for (ListIterator it = begin(); it != end(); ++it) {
    }
}

// 0x8015A030
void ModelSet::setMeshMaterial(int id, int material)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        entry->mModel.fn_800F53CC(0, (void*)material);
    }
}

// 0x8015A074
ModelSet::~ModelSet()
{
    while (next != this) {
        ModelSetEntry* entry;
        CircularNode* node = next;
        if (node->empty()) {
            entry = 0;
        } else {
            unlinkNode(node);
            entry = static_cast<ModelSetEntry*>(node);
        }
        if (entry) {
            entry->mModel.~Class_800F0F28();
            entry->prev->next = entry->next;
            entry->next->prev = entry->prev;
            delete (char*)entry;
        }
    }
}

// 0x8015A12C
Class_800F0F28* ModelSet::getModel(int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    Class_800F0F28* model = 0;
    if (entry) {
        model = &entry->mModel;
    }
    return model;
}

// 0x8015A160
const Class_800F0F28* ModelSet::getModel(int id) const
{
    ModelSetEntry* entry = findModelEntry((ListHead*)this, id);
    const Class_800F0F28* model = 0;
    if (entry) {
        model = &entry->mModel;
    }
    return model;
}

// 0x8015A194
int ModelSet::getParentId(int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    int parent = -1;
    if (entry) {
        parent = entry->mParentId;
    }
    return parent;
}

// 0x8015A1C8
const char* ModelSet::getAttachBone(int id)
{
    ModelSetEntry* entry = findModelEntry(this, id);
    if (entry) {
        return entry->mBone;
    }
    return "";
}

// 0x801593E0
ModelSetEntry* findModelEntry(ListHead* list, int id)
{
    for (ListIterator it = list->begin(); it != list->end(); ++it) {
        if (static_cast<ModelSetEntry&>(*it).mId == id) {
            return static_cast<ModelSetEntry*>(&*it);
        }
    }
    return 0;
}

#include "elem/unk_static48.h"
#include "elem/unk_static88.h"

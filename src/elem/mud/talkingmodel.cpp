#line 2 "c:/ad/jack/src/elem/mud/talkingmodel.cpp"
// The file name is made up (the original's isn't known).
// A talking model: a simulated, renderable object that loads "<name>/body" and plays its
// animations ('body', 'banm'), for the body node (elem/mud/bodynode.cpp).
#include "elem/macros.h"
#include <new>
#include <string>
#include <string.h>
#include "elem/thing.h"
#include "elem/mud/renderable.h"
#include "elem/renderthing.h"
#include "elem/mud/sim.h"
#include "elem/mud/inplacevector.h"
#include "elem/bent/box.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('m', 'i', 'n', 'f'), 1, 8);

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* fileSet);

// A model (game/animplayer.h)
class AnimPlayer {
public:
    AnimPlayer(void* res, TaskManager* mgr);
    ~AnimPlayer();
    void playAnim(int anim, int flags);
    void updatePose(float t, const Mat& m);
    void posePoints();
    void draw(Renderable* renderable, int pass, int keep, float alpha, float lod);
    void updateChannelTimes();

    /* 0x000 */ char unk0[0x1B4];
};

class ResourceSet;
void* findBodyResource(const char* name, ResourceSet* fileSet);  // a 'body' resource (jackmain/playercontroller.cpp)
void* findAnimation(const char* name, int a);
void setModelMatrix(const Mat& m, int a);
LevelCell* getCellZone(Sim* sim, const CellId* cell);
void placeThing(Thing* obj, const Vec& pos, LevelCell* cell);

class TalkingModel : public RenderableThing {
public:
    TalkingModel();
    virtual ~TalkingModel();
    virtual void update();
    virtual void drawItem(int what, const void* arg);
    virtual const AABox* getRenderBounds();
    virtual int isReflection();
    virtual void fn_v22(Mat& m);

    void updateBounds();  // updates the bounds
    int loadModel(const char* name);
    void setPlacement(const Mat& matrix, const CellList& cells);
    int playAnimation(const char* name, int flags);  // 0 without a model
    void unloadModel();
    void stopAnimation();
    AnimPlayer* getModel();

    /* 0x128 */ Mat mPlacement;
    /* 0x168 */ AnimPlayer* mModel;
    /* 0x16C */ AABox mBounds;  // around the position
};

// 0x80155148
TalkingModel::TalkingModel() : mPlacement(g_identity), mModel(0)
{
    start();
    Renderable::mRenderFlags = 5;
}

static inline void growBox(AABox& box, Vec delta)  // grows it by delta on each side
{
    box.mMin -= delta;
    box.mMax += delta;
}

// 0x80155254
void TalkingModel::updateBounds()
{
    // NON-MATCHING: the original's `+=` reads d's y and z through the address register of its
    // constructor, its `-=` at frame offsets; here both read the frame
    mBounds.makeEmpty();
    mBounds.addPoint(Thing::mPosition);  // the position
    growBox(mBounds, Vec(2.0f, 2.0f, 2.0f));
}

// 0x80155330
// The model of the "<name>/body" resource's directory
int TalkingModel::loadModel(const char* name)
{
    unloadModel();
    std::string path(name);
    path = path.substr(0, path.rfind("/body"));
    void* res = findBodyResource(path.c_str(), 0);
    if (!res) {
        return 0;
    }
    mModel = new AnimPlayer(res, g_sim->scheduler);
    mModel->updatePose(0.0f, g_identity);
    updateBounds();
    return 1;
}

// 0x801556E0
// Every frame
void TalkingModel::update()
{
    mModel->updateChannelTimes();
    mModel->updatePose(0.0f, g_identity);
    mModel->posePoints();
    updateBounds();
    scheduleNextFrame(this);
}

// 0x80155EE0
AnimPlayer* TalkingModel::getModel()
{
    return mModel;
}

// 0x80155EE8
const AABox* TalkingModel::getRenderBounds()
{
    return &mBounds;
}

// 0x80155EF0
int TalkingModel::isReflection()
{
    return 1;
}

// 0x80155EF8
TalkingModel::~TalkingModel()
{
    unloadModel();
}

// Its position (as in platform.cpp): a `Vec` built at the frame base by an inline returning it is
// filled frame-relative, where a local constructed in place goes through `this`
static inline Vec positionOf(const Mat& matrix)
{
    return Vec(matrix.mValues[3][0], matrix.mValues[3][1], matrix.mValues[3][2]);
}

// 0x80155F4C
// In its first cell's zone
void TalkingModel::setPlacement(const Mat& matrix, const CellList& cells)
{
    mPlacement = matrix;
    Vec pos = positionOf(mPlacement);
    CellId cell;
    if (cells.mData == cells.mEnd) {
        cell = g_noCell;
    } else {
        cell = cells.mData[0];
    }
    placeThing(this, pos, getCellZone(g_sim, &cell));
    updateBounds();
}

// 0x80156040
int TalkingModel::playAnimation(const char* name, int flags)
{
    void* anim = findAnimation(name, 0);
    if (!anim) {
        return 0;
    }
    if (!mModel) {
        return 0;
    }
    mModel->playAnim((int)anim, flags);
    return 1;
}

// 0x801560A4
void TalkingModel::unloadModel()
{
    stopAnimation();
    delete mModel;
    mModel = 0;
}

// 0x801560EC
void TalkingModel::stopAnimation()
{
    if (mModel) {
        mModel->playAnim(0, 0);
    }
}

// 0x80156120
void TalkingModel::drawItem(int what, const void* arg)
{
    if (!mModel) {
        return;
    }
    Mat matrix;
    fn_v22(matrix);
    float alpha = 1.0f;
    float lod = 0.0f;
    if (what & 1) {
        setModelMatrix(matrix, 0);
        mModel->draw(this, 0, 0, alpha, lod);
    }
    if (what & 4) {
        setModelMatrix(matrix, 0);
        mModel->draw(this, 1, 0, alpha, lod);
    }
}

// 0x801561F4
void TalkingModel::fn_v22(Mat& matrix)
{
    matrix = mPlacement;
}

// 0x80156314
// The resource lookups (unreferenced copies)
void* fn_80156314(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('b', 'o', 'd', 'y'), fileSet);
}

// 0x80156340
void* fn_80156340(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('b', 'a', 'n', 'm'), fileSet);
}

#include "elem/unk_static88.h"

#ifndef ELEM_MUD_GAMESHADER_H
#define ELEM_MUD_GAMESHADER_H
#pragma interface
// The file name is made up (the original's isn't known).
// The game's materials (elem/mud/gameshader.cpp): a material description (a type and up to four
// texture layers) turned into a TEV setup, and the shadows drawn on what uses it. The small
// members are ordinary functions defined first in gameshader.cpp (other files call them, and
// gameshader.cpp's large functions inline them). GameShader follows the file name; renderQuad and
// the settings' names are real, the rest made up. The material types are in elem/mud/material.h,
// outside this #pragma interface header: gameshader.cpp doesn't emit copies of their inlines.
#include "elem/bent/vecmath.h"
#include "elem/mud/inplacevector.h"
#include "elem/tev.h"
#include "elem/settings.h"
#include "elem/mud/shadow.h"
#include "elem/mud/material.h"
#include "elem/rancid/meshbatch.h"

extern "C" void PSMTX44Identity(float matrix[4][4]);
void makeTranslation(Mat& matrix, const Vec& offset);  // elem/bent/vecmath.cpp
void preRotate(Mat& matrix, const Vec& axis, float angle);
void scaleRows(Mat& matrix, const Vec& scale);
int matricesEqual(const Mat& first, const Mat& second);

void fn_80166508(const MeshBatch* batch);  // draws it
void setModelMatrix(const Mat& matrix, int unused);  // loads the model matrix
void* getScreenTexture();
void* getDistortionTexture();          // the screen texture, for distortion
float* getScreenSizeFloats();         // the screen size
class ResourceSet;
void* findTexture(const char* name, ResourceSet* fileSet);  // a texture by name (jackmain/cardmenu.cpp)
void* findResource(void* fileSet, unsigned long type, const char* name);  // a resource (Renderer.h)

// An entry of the shadow lists: a mesh a shadow falls on
struct ShadowMeshEntry {
    /* 0x00 */ ShadowMeshEntry* mNext;
    /* 0x04 */ MeshBatch* mMesh;
};

extern float g_shaderTime;
extern float g_frameTime;  // the last frame's length
extern int g_fallbackPass;  // drawing the fallback pass
extern int g_freeShadowEntries;  // of g_shadowEntries, used from the end
extern Shadow* g_drawnShadows;  // the shadows drawn this frame
extern ShadowMeshEntry g_shadowEntries[0x800];
extern SettingHandle g_renderShadows;  // render/shadows/render shadows
extern SettingHandle g_forceFallback;  // render/shadows/force fallback mode

class GameShader {
public:
    static void advanceTime(float dt);
    static float getTime();
    GameShader();
    void setAlpha(float alpha);
    void setFade(float fade);  // another factor of the alpha
    // Whether it is translucent, given its first n layers
    void updateTranslucency(int n);
    int fn_80104B60();
    // The TEV blend mode for a description's
    int blendModeFor(int mode);
    void setupLayerStage(int stage, int layer);
    void clearStage(int stage);
    void fn_80104C1C();
    void setupType16();  // type 16
    Vec4 setFirstColor(const Vec& color);  // returns the old one
    Vec4 setThirdColor(const Vec& color);
    Vec4 setSecondColor(const Vec& color);
    int isTranslucent();  // sets it up first
    static void queueShadow(Shadow* shadow, MeshBatch* mesh);  // for this frame's shadow pass
    void fn_80104FA4();
    void fn_80104FA8(MeshBatch* m);  // queues the shadows that need a pass of their own
    void resetSetup();
    bool sameDef(const MaterialDef* def);  // compares its stored layers too
    void checkMoving();  // whether a layer scrolls or turns
    static void* findSurface(void* fileSet, const char* name);

    void updateColors();  // the TEV colors from the description's
    void fn_80100640(int stage, const MaterialLayer* l);  // sets up a stage for a layer
    void fn_80100964();  // types 10, 11
    void setupType18();  // 18
    void setupType12();  // 12
    void fn_80100F44();  // 21, 22
    void fn_80101124(int a);  // 0, 1, 4
    void fn_801013BC();  // 6
    void fn_80101684();  // 8
    void fn_80101914();  // 20
    void fn_80101B40();  // 14
    void fn_80101D94();  // 15
    void fn_80102070();  // 19
    void fn_801024E4();  // 23, 25
    void fn_801027CC();  // 17
    void fn_80102C7C();  // 3
    void fn_80102ED4();  // 24
    void fn_801030D4();  // 13
    void fn_80103334();  // 9
    void fn_80103608(const Vec4& c);  // a plain color
    void setUp();  // if it isn't already
    static void fn_80103A90();  // starts a frame
    static void fn_80103B38();  // draws the shadows
    void fn_80103CE0(MeshBatch* m, int a);
    void fn_80103ECC(MeshBatch* m, int a);  // draws m
    void fn_8010406C(MeshBatch* m, int a);  // draws m again
    void setDef(MaterialDef* def, Renderable* renderable);  // and the renderable's lights and shadows
    void fn_8010432C();  // adds the shadows' stages

    /* 0x000 */ Mat mTexMatrices[4];
    /* 0x100 */ MaterialDef* mDef;
    /* 0x104 */ float mAlpha;
    /* 0x108 */ float mFade;
    /* 0x10C */ int mSetUp;
    /* 0x110 */ int unk110;
    /* 0x114 */ int unk114;
    /* 0x118 */ InPlaceVector<Shadow*, 10> mShadows;  // the renderable's
    /* 0x144 */ int unk144;
    /* 0x148 */ unsigned long mShadowPassMask;  // the shadows that need a pass of their own
    /* 0x14C */ int mStageCount;  // its texture stages
    /* 0x150 */ int mOpCount;  // its TEV operations
    /* 0x154 */ int unk154;
    /* 0x158 */ RenderMaterial mTev;
    /* 0x458 */ int mTranslucent;
    /* 0x45C */ int mFadeBelowOne;  // the fade is below 1
    /* 0x460 */ int unk460;
    /* 0x464 */ Vec unk464;
};

#endif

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

void drawMesh(const MeshBatch* batch);  // elem/rancid/gamecube/rancid.cpp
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
    static void advanceTime(float timeStep);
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
    void queueShadowPasses(MeshBatch* mesh);  // the shadows that need a pass of their own
    void resetSetup();
    bool sameDef(const MaterialDef* def);  // compares its stored layers too
    void checkMoving();  // whether a layer scrolls or turns
    static void* findSurface(void* fileSet, const char* name);

    void updateColors();  // the TEV colors from the description's
    void setupStage(int stage, const MaterialLayer* layer);
    void setupType10();  // and 11
    void setupType18();
    void setupType12();
    void setupType21();  // and 22
    void setupType0(int type1);  // and 1, 4
    void setupType6();
    void setupType8();
    void setupType20();
    void setupType14();
    void setupType15();
    void setupType19();
    void setupType23();  // and 25
    void setupType17();
    void setupType3();
    void setupType24();
    void setupType13();
    void setupType9();
    void setupPlainColor(const Vec4& color);  // the shadow casters' grey
    void setUp();  // if it isn't already
    static void beginFrame();
    static void drawShadows();  // the shadows queued for a pass of their own
    void drawType21(MeshBatch* mesh, int clip);  // without its shadows, then with them
    void drawBatch(MeshBatch* mesh, int clip);
    void drawBatchAgain(MeshBatch* mesh, int clip);  // set up already
    void setDef(MaterialDef* def, Renderable* renderable);  // and the renderable's lights and shadows
    void addShadowStages();  // for the shadows that fit

    /* 0x000 */ Mat mTexMatrices[4];
    /* 0x100 */ MaterialDef* mDef;
    /* 0x104 */ float mAlpha;
    /* 0x108 */ float mFade;
    /* 0x10C */ int mSetUp;
    /* 0x110 */ int mPlainColor;  // set up as a plain colour (setupPlainColor)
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

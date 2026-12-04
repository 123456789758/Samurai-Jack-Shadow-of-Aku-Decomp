#ifndef ELEM_MUD_UNK_80116DBC_H
#define ELEM_MUD_UNK_80116DBC_H
#pragma interface
// The engine's node types (elem/mud/unk_80116DBC.cpp implements this header, so it emits all
// the inline functions, in this order): transforms, lod, maths, lights, sequencers, cameras, the
// particle system and its component nodes, game state and the rest. elem/mud/unk_801055C0.cpp
// registers them by type name. The type names in quotes are real, and each class is named after
// its type ("transform" -> TransformNode); the other names are made up.
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_8009FC00.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_8018F7D0.h"
#include "elem/bent/circular.h"
#include "elem/mud/relativearray.h"
#include "elem/mud/shared.h"

class ParticleComponent;  // a particle component (elem/mud/unk_8011FDF4.h)
struct BoneInfo;

// The pSystem node's part of its NodeDef
struct PSystemNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ int unk28;
    /* 0x2C */ int mRenderer;  // the particle renderer node, or -1
    /* 0x30 */ int unk30;
    /* 0x34 */ RelativeArray mComponents;  // the particle component nodes
};

// The context a transform's expressions read (the node's own matrix, its parent's, the camera's
// and the player's)
class TransformContext {
public:
    virtual void getWorldMatrix(Mat& out) = 0;  // the world matrix
    virtual void getParentScale(Vec& out) = 0;
    virtual void getCameraPosition(Vec& out) = 0;  // the camera's position
    virtual void getCameraRotation(Quat& out) = 0;  // the camera's rotation
    virtual void getPlayerPosition(Vec& out) = 0;  // the player's position
    virtual void getPlayerRotation(Quat& out) = 0;  // the player's rotation
    // 0x8011E688
    virtual ~TransformContext() {}
};

// A transform node ("transform"): a node that follows a transform and is one
class TransformNode : public FollowerNode, public Transform, public TransformContext {
public:
    // 0x8011B494
    void emptyHook() {}
    TransformNode();
    // 0x8011B498
    virtual ~TransformNode() {}
    // 0x8011B4E0
    Mat* getLocalMatrix() { return &mLocalMatrix; }
    // 0x8011B4E8
    const Mat& getParentMatrix() { return getFollowedMatrix(); }
    // 0x8011B508
    virtual TransformNode* asTransformNode() { return this; }
    // 0x8011B50C
    const char* getTransformName() { return getName(); }
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual int findFollower();
    virtual void buildMatrix(void* out);
    virtual Vec getScaleVector() const;
    virtual int fn_800FD490();
    virtual void getWorldMatrix(Mat& out);
    virtual void getParentScale(Vec& out);
    virtual void getCameraPosition(Vec& out);
    virtual void getCameraRotation(Quat& out);
    virtual void getPlayerPosition(Vec& out);
    virtual void getPlayerRotation(Quat& out);

    int isFindable();  // whether its type has flag 0x52
    void saveBone(BoneInfo* out);  // saves its state
    void restoreBone(const BoneInfo* in);  // restores it
    void setLocalMatrix(const Mat& matrix);
    void setAbsoluteMatrix(const Mat& matrix);  // and marks it absolute
    void fn_8011BD8C();  // updates its transform

    /* 0x74 */ int mHasLocalMatrix;  // its local matrix is set
    /* 0x78 */ int mHasInputs;  // its position, rotation or scale has inputs
    /* 0x7C */ int mAbsolute;  // absolute
    /* 0x80 */ Mat mLocalMatrix;  // its local matrix
};

// A joint ("joint")
class JointNode : public TransformNode {
public:
    // 0x8011B52C: the implicit destructor
    virtual void updateNode(unsigned long flags);
    virtual void buildMatrix(void* out);
};

// A level of detail switch ("lod")
class LodNode : public TransformNode {
public:
    // 0x8011B574: the implicit destructor
    LodNode();
    // 0x8011B5BC
    virtual int asLod() { return (int)this; }
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0xC0 */ Vec mCenter;
    /* 0xCC */ float mLevel;  // the current level
    /* 0xD0 */ float mLastDistance;  // the last distance
};

// A combiner ("combiner")
class CombinerNode : public Node {
public:
    // 0x8011B5C0: the implicit destructor
    virtual void updateNode(unsigned long flags);
};

// A maths node ("mathNode")
class MathNode : public Node {
public:
    // 0x8011B5E0: the implicit destructor
    virtual void updateNode(unsigned long flags);
};

// A toggle ("toggle")
class ToggleNode : public Node {
public:
    // 0x8011B600: the implicit destructor
    virtual void updateNode(unsigned long flags);
};

// A latch ("latch"): follows a shared variable
class LatchNode : public Node, public SharedVarListener {
public:
    // 0x8011B620
    LatchNode() : mVariable(0) {}
    // 0x8011B670
    virtual int asLatch() { return (int)this; }
    // 0x8011B674
    SharedVar* getVariable() { return mVariable; }
    virtual ~LatchNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual void onChanged();
    virtual void onReleased();

    /* 0x20 */ SharedVar* mVariable;
};

class Light;  // a light (elem/unk_8015EC1C.cpp)

// A light ("light")
class LightNode : public LocatorNode {
public:
    // 0x8011B67C
    Light* getLight() { return mLight; }
    // 0x8011B684
    virtual int asLight() { return (int)this; }
    LightNode();
    virtual ~LightNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ Light* mLight;
};

#include "game/unk_800F0344.h"  // the audio shader's volume controls

// The audio bus manipulator ("audioBusManipulator")
class AudioBusManipulatorNode : public Node {
public:
    // 0x8011B688: the implicit destructor
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ Class_800F05D8 mBuses[5];
};

class Class_800F5DFC;  // a camera (game/unk_800F5AE0.h)

// A camera ("camera")
class CameraNode : public LocatorNode {
public:
    // 0x8011B6F0
    virtual int asCamera() { return (int)this; }
    CameraNode();
    virtual ~CameraNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual void setCells(const void* arg);

    /* 0x24 */ Class_800F5DFC* mCamera;
};

// A timer ("timer")
class TimerNode : public Node {
public:
    // 0x8011B6F4: the implicit destructor
    // 0x8011B714
    virtual int asTimer() { return (int)this; }
    virtual void updateNode(unsigned long flags);
};

// A damper ("damper")
class DamperNode : public Node {
public:
    // 0x8011B718: the implicit destructor
    virtual void updateNode(unsigned long flags);
};

// A node with a particle component
class ParticleComponentNode : public LocatorNode {
public:
    // 0x8011B738: the implicit destructor
    // 0x8011B758
    ParticleComponent* getComponent() { return getParticlePart(); }
    virtual ParticleComponent* getParticlePart() = 0;
};

// The player's start ("playerLocation")
class PlayerLocationNode : public LocatorNode {
public:
    // 0x8011B78C: the implicit destructor
    // 0x8011B7AC
    PlayerLocationNode() : mDelay(0) {}
    // 0x8011B7F0
    virtual int asPlayerLocation() { return (int)this; }
    // 0x8011B7F4
    const char* getLocationName() { return getName(); }
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual void fn_v23();  // puts the player there

    /* 0x24 */ int mDelay;  // frames until it does
};

// A level switch ("levelSwitch")
class LevelSwitchNode : public Node {
public:
    // 0x8011B814: the implicit destructor
    // 0x8011B834
    LevelSwitchNode() : mDelay(0) {}
    virtual void updateNode(unsigned long flags);

    void switchLevel();  // switches
    const char* getCutScene();
    const char* getTargetLevel();
    const char* getTargetLocation();

    /* 0x1C */ int mDelay;  // frames until it does
};

// A random number ("randomNumber")
class RandomNumberNode : public Node {
public:
    // 0x8011B878: the implicit destructor
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ float mNext;  // the next value
    /* 0x20 */ float mLast;  // the last one
    /* 0x24 */ float mElapsed;  // the time since it changed
};

// A weighted blend ("blendWeighted")
class BlendWeightedNode : public Node {
public:
    // 0x8011B898: the implicit destructor
    BlendWeightedNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ int mInputCount;  // number of inputs
};

// A save control ("gameSaveControl")
struct SaveId {
    /* 0x00 */ unsigned short mId;
};

class GameSaveControlNode : public LocatorNode {
public:
    // 0x8011B8B8: the implicit destructor
    // 0x8011B8D8
    char* getLevelName() { return mLevelName; }
    // 0x8011B8E0
    SaveId getSaveId() const
    {
        SaveId id;
        id.mId = mSaveId;
        return id;
    }
    // 0x8011B8F0
    virtual int asGameSaveControl() { return (int)this; }
    GameSaveControlNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ unsigned short mSaveId;
    /* 0x26 */ char mLevelName[0x52];  // the level name
    /* 0x78 */ int unk78;
};

// The game state ("gameState"): ten shared variables
class GameStateNode : public Node, public SharedVarListener {
public:
    // 0x8011B8F4
    virtual int asGameState() { return (int)this; }
    GameStateNode();
    virtual ~GameStateNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual void onChanged();
    virtual void onReleased();

    SharedVar* getVariable(unsigned long i);

    /* 0x20 */ SharedVar* mVariables[10];
};

// A world locator ("worldLocator")
class WorldLocatorNode : public LocatorNode {
public:
    // 0x8011B8F8: the implicit destructor
    virtual void updateNode(unsigned long flags);
};

// Rumble ("rumble")
class RumbleNode : public LocatorNode {
public:
    // 0x8011B918: the implicit destructor
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ RumbleSource mRumble;
};

// A puppet master ("puppetMaster"): on the sim's list while it is on
class PuppetMasterNode : public LocatorNode {
public:
    // 0x8011B95C: the implicit destructor
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ CircularNode mSimLink;
    /* 0x2C */ Vec mPosition;  // its position
};

Vec pointThroughMatrix(const Mat& matrix, const Vec& point);  // a point through a matrix

#endif

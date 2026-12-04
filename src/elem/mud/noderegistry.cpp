#line 2 "c:/ad/jack/src/elem/mud/noderegistry.cpp"
// The file name is made up (the original's isn't known).
// The engine's node types: registers each type name (real: the resource's names) with a function
// that allocates and constructs its node (elem/mud/nodegraph.cpp creates the nodes by type name).
// The node classes' declarations here only give the base, the size and what the constructor sets;
// most are in elem/mud/nodes.h.
#include "elem/macros.h"
#include <new>
#include <vector>
#include "elem/mud/transform.h"
#include "elem/mud/shared.h"
#include "elem/bent/rumble.h"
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

typedef Node* (*NodeCreateFunc)(const NodeDef* def, NodeAllocator* allocator);
void registerNodeType(const char* name, NodeCreateFunc create);  // elem/mud/nodegraph.cpp

// A locator: a node that follows a transform and does nothing else. All its virtual functions
// (and its implicit destructor) are inline: jackmain/pignodes.cpp has the first copies (and the
// vtable that the code here uses), this file has unused ones, so the class comes from a header that
// pignodes.cpp includes too.
class LocatorNode : public FollowerNode {
public:
    virtual void updateNode(unsigned long flags) {}
    virtual int asLocator() {}
};

// Nodes with constructors of their own
class BodyNode : public FollowerNode {  // elem/mud/bodynode.cpp
public:
    BodyNode();
    virtual void updateNode(unsigned long flags);
    /* 0x24 */ char unk24[0x38];
};

class BlendWeightedNode : public Node {
public:
    BlendWeightedNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char mInputCount[0x4];
};

class CameraNode : public Node {
public:
    CameraNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class EffectControlNode : public Node {  // elem/mud/effectnode.cpp
public:
    EffectControlNode();
    virtual void updateNode(unsigned long flags);
};

class EffectNode : public FollowerNode {  // elem/mud/effectnode.cpp
public:
    EffectNode();
    virtual void updateNode(unsigned long flags);
    /* 0x24 */ char unk24[0x34];
};

class ExpressionNode : public Node {  // elem/expressionnode.cpp
public:
    ExpressionNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x4];
};

class GameSaveControlNode : public Node {
public:
    GameSaveControlNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x60];
};

class GameStateNode : public Node {
public:
    GameStateNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x2C];
};

class HelpNode : public Node {
public:
    HelpNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x8];
};

class LodNode : public Node {
public:
    LodNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xB8];
};

class LightNode : public Node {
public:
    LightNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class LuaScriptNode : public Node {  // elem/mud/luanodes.cpp
public:
    LuaScriptNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x8];
};

class PAcceleratorNode : public Node {
public:
    PAcceleratorNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PBodyEmitterNode : public Node {
public:
    PBodyEmitterNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PBoxSinkNode : public Node {
public:
    PBoxSinkNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x10];
};

class PBurstEmitterNode : public Node {
public:
    PBurstEmitterNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PEmitterNode : public Node {
public:
    PEmitterNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PGravityNode : public Node {
public:
    PGravityNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PNullNode : public Node {
public:
    PNullNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PPlaneDeflectorNode : public Node {
public:
    PPlaneDeflectorNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PRendererBNode : public Node {
public:
    PRendererBNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x4];
};

class PRendererNode : public Node {
public:
    PRendererNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x4];
};

class PSinkNode : public Node {
public:
    PSinkNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x10];
};

class PSphereDeflectorNode : public Node {
public:
    PSphereDeflectorNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PSystemNode : public Node {
public:
    PSystemNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PVortexNode : public Node {
public:
    PVortexNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class PlatformNode : public FollowerNode {  // elem/mud/platformnode.cpp
public:
    PlatformNode();
    virtual void updateNode(unsigned long flags);
    /* 0x24 */ char unk24[0x3C];
};

class PolyTrailNode : public Node {
public:
    PolyTrailNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0xC];
};

class ShaderNode : public Node {  // elem/mud/shadernode.cpp
public:
    ShaderNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x4];
};

class SndfxNode : public Node {
public:
    SndfxNode();
    virtual void updateNode(unsigned long flags);
    /* 0x1C */ char unk1C[0x24];
};

// A transform's base at 0x70 (the transform overrides all of it)
class TransformContext {
public:
    virtual void getWorldMatrix() = 0;
    virtual void getParentScale() = 0;
    virtual void getCameraPosition() = 0;
    virtual void getCameraRotation() = 0;
    virtual void getPlayerPosition() = 0;
    virtual void getPlayerRotation() = 0;
    virtual ~TransformContext() {}
};

// A transform node: a node that follows a transform and is one
class TransformNode : public FollowerNode, public Transform, public TransformContext {
public:
    TransformNode();
    virtual void updateNode(unsigned long flags);
    virtual Vec getScaleVector() const;
    virtual int getFollowedNode();
    virtual void getWorldMatrix();
    virtual void getParentScale();
    virtual void getCameraPosition();
    virtual void getCameraRotation();
    virtual void getPlayerPosition();
    virtual void getPlayerRotation();

    /* 0x74 */ int mHasLocalMatrix;
    /* 0x78 */ int mHasInputs;
    /* 0x7C */ int mAbsolute;
    /* 0x80 */ char mLocalMatrix[0x40];
};

// Nodes whose constructors are inline
class CombinerNode : public Node {
public:
    virtual ~CombinerNode();
    virtual void updateNode(unsigned long flags);
};

class DamperNode : public Node {
public:
    virtual ~DamperNode();
    virtual void updateNode(unsigned long flags);
};

class JointNode : public TransformNode {
public:
    virtual ~JointNode();
    virtual void updateNode(unsigned long flags);
};

class LatchNode : public Node, public SharedVarListener {
public:
    LatchNode() : mVariable(0) {}
    virtual ~LatchNode();
    virtual void updateNode(unsigned long flags);
    virtual void onChanged();
    virtual void onReleased();

    /* 0x20 */ int mVariable;
};

class LevelSwitchNode : public Node {
public:
    LevelSwitchNode() : mDelay(0) {}
    virtual ~LevelSwitchNode();
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ int mDelay;
};

class MathNode : public Node {
public:
    virtual ~MathNode();
    virtual void updateNode(unsigned long flags);
};

class PlayerLocationNode : public LocatorNode {
public:
    PlayerLocationNode() : mDelay(0) {}
    virtual ~PlayerLocationNode();
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ int mDelay;
};

// The projector (elem/mud/nodes.cpp)
class ProjectorNode : public FollowerNode {
public:
    virtual ~ProjectorNode();
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ void* unk24;
    /* 0x28 */ int unk28;
    /* 0x2C */ void* unk2C;
    /* 0x30 */ std::vector<unsigned short> mCells;
};

// An empty circular list node (CircularNode, elem/bent/circular.h)
struct ListLink {
    ListLink() : next(this), prev(this) {}

    /* 0x00 */ ListLink* next;
    /* 0x04 */ ListLink* prev;
};

class PuppetMasterNode : public LocatorNode {
public:
    virtual ~PuppetMasterNode();
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ ListLink mPathLink;  // with the position, an ActivePath (elem/mud/nodes.h)
    /* 0x2C */ char mPosition[0xC];
};

class RandomNumberNode : public Node {
public:
    virtual ~RandomNumberNode();
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ char mNext[0xC];
};

class RumbleNode : public LocatorNode {
public:
    virtual ~RumbleNode();
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ RumbleSource mRumble;
};

class SequencerNode : public Node {  // elem/mud/sequencer.cpp
public:
    virtual void updateNode(unsigned long flags);
};

#include "game/soundbus.h"  // the volume controls

class AudioBusManipulatorNode : public Node {
public:
    virtual ~AudioBusManipulatorNode();
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ VolumeControl mBuses[5];
};

class TimerNode : public Node {
public:
    virtual ~TimerNode();
    virtual void updateNode(unsigned long flags);
};

class ToggleNode : public Node {
public:
    virtual ~ToggleNode();
    virtual void updateNode(unsigned long flags);
};

class WorldLocatorNode : public LocatorNode {
public:
    virtual ~WorldLocatorNode();
    virtual void updateNode(unsigned long flags);
};

// Allocates and constructs a node (a copy per type from 0x80106344, after the create functions)
template <class T>
Node* allocNode(NodeAllocator* allocator)
{
    void* memory = allocator->fn_v01(sizeof(T));
    if (memory) {
        return new (memory) T;
    }
    return 0;
}

// The node types' create functions, named after the type names
// 0x80105C84
Node* createBody(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<BodyNode>(allocator);
}

// 0x80105CA8
Node* createBlendWeighted(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<BlendWeightedNode>(allocator);
}

// 0x80105CCC
Node* createCamera(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<CameraNode>(allocator);
}

// 0x80105CF0
Node* createCombiner(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<CombinerNode>(allocator);
}

// 0x80105D14
Node* createDamper(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<DamperNode>(allocator);
}

// 0x80105D38
Node* createEffectControl(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<EffectControlNode>(allocator);
}

// 0x80105D5C
Node* createEffect(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<EffectNode>(allocator);
}

// 0x80105D80
Node* createExpression(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<ExpressionNode>(allocator);
}

// 0x80105DA4
Node* createGameSaveControl(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<GameSaveControlNode>(allocator);
}

// 0x80105DC8
Node* createGameState(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<GameStateNode>(allocator);
}

// 0x80105DEC
Node* createHelpnode(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<HelpNode>(allocator);
}

// 0x80105E10
Node* createJoint(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<JointNode>(allocator);
}

// 0x80105E34
Node* createLod(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<LodNode>(allocator);
}

// 0x80105E58
Node* createLatch(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<LatchNode>(allocator);
}

// 0x80105E7C
Node* createLevelSwitch(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<LevelSwitchNode>(allocator);
}

// 0x80105EA0
Node* createLight(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<LightNode>(allocator);
}

// 0x80105EC4
Node* createLocator(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<LocatorNode>(allocator);
}

// 0x80105EE8
Node* createLuaScript(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<LuaScriptNode>(allocator);
}

// 0x80105F0C
Node* createMathNode(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<MathNode>(allocator);
}

// 0x80105F30
Node* createPAccelerator(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PAcceleratorNode>(allocator);
}

// 0x80105F54
Node* createPBodyEmitter(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PBodyEmitterNode>(allocator);
}

// 0x80105F78
Node* createPBoxSink(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PBoxSinkNode>(allocator);
}

// 0x80105F9C
Node* createPBurstEmitter(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PBurstEmitterNode>(allocator);
}

// 0x80105FC0
Node* createPEmitter(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PEmitterNode>(allocator);
}

// 0x80105FE4
Node* createPGravity(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PGravityNode>(allocator);
}

// 0x80106008
Node* createPNull(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PNullNode>(allocator);
}

// 0x8010602C
Node* createPPlaneDeflector(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PPlaneDeflectorNode>(allocator);
}

// 0x80106050
Node* createPRendererB(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PRendererBNode>(allocator);
}

// 0x80106074
Node* createPRenderer(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PRendererNode>(allocator);
}

// 0x80106098
Node* createPSink(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PSinkNode>(allocator);
}

// 0x801060BC
Node* createPSphereDeflector(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PSphereDeflectorNode>(allocator);
}

// 0x801060E0
Node* createPSystem(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PSystemNode>(allocator);
}

// 0x80106104
Node* createPVortex(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PVortexNode>(allocator);
}

// 0x80106128
Node* createPlatform(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PlatformNode>(allocator);
}

// 0x8010614C
Node* createPlayerLocation(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PlayerLocationNode>(allocator);
}

// 0x80106170
Node* createPolyTrail(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PolyTrailNode>(allocator);
}

// 0x80106194
Node* createProjector(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<ProjectorNode>(allocator);
}

// 0x801061B8
Node* createPuppetMaster(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<PuppetMasterNode>(allocator);
}

// 0x801061DC
Node* createRandomNumber(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<RandomNumberNode>(allocator);
}

// 0x80106200
Node* createRumble(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<RumbleNode>(allocator);
}

// 0x80106224
Node* createSequencer(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<SequencerNode>(allocator);
}

// 0x80106248
Node* createShader(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<ShaderNode>(allocator);
}

// 0x8010626C
Node* createSndfx(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<SndfxNode>(allocator);
}

// 0x80106290
Node* createAudioBusManipulator(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<AudioBusManipulatorNode>(allocator);
}

// 0x801062B4
Node* createTimer(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<TimerNode>(allocator);
}

// 0x801062D8
Node* createToggle(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<ToggleNode>(allocator);
}

// 0x801062FC
Node* createTransform(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<TransformNode>(allocator);
}

// 0x80106320
Node* createWorldLocator(const NodeDef* def, NodeAllocator* allocator)
{
    return allocNode<WorldLocatorNode>(allocator);
}

// 0x801055C0 (jackmain/pignodes.cpp calls it, then registers the game's own)
void registerNodeTypes()
{
    registerNodeType("body", createBody);
    registerNodeType("blendWeighted", createBlendWeighted);
    registerNodeType("camera", createCamera);
    registerNodeType("combiner", createCombiner);
    registerNodeType("damper", createDamper);
    registerNodeType("effectControl", createEffectControl);
    registerNodeType("effect", createEffect);
    registerNodeType("expression", createExpression);
    registerNodeType("gameSaveControl", createGameSaveControl);
    registerNodeType("gameState", createGameState);
    registerNodeType("helpnode", createHelpnode);
    registerNodeType("joint", createJoint);
    registerNodeType("lod", createLod);
    registerNodeType("latch", createLatch);
    registerNodeType("levelSwitch", createLevelSwitch);
    registerNodeType("light", createLight);
    registerNodeType("locator", createLocator);
    registerNodeType("luaScript", createLuaScript);
    registerNodeType("mathNode", createMathNode);
    registerNodeType("pAccelerator", createPAccelerator);
    registerNodeType("pBodyEmitter", createPBodyEmitter);
    registerNodeType("pBoxSink", createPBoxSink);
    registerNodeType("pBurstEmitter", createPBurstEmitter);
    registerNodeType("pEmitter", createPEmitter);
    registerNodeType("pGravity", createPGravity);
    registerNodeType("pNull", createPNull);
    registerNodeType("pPlaneDeflector", createPPlaneDeflector);
    registerNodeType("pRendererB", createPRendererB);
    registerNodeType("pRenderer", createPRenderer);
    registerNodeType("pSink", createPSink);
    registerNodeType("pSphereDeflector", createPSphereDeflector);
    registerNodeType("pSystem", createPSystem);
    registerNodeType("pVortex", createPVortex);
    registerNodeType("platform", createPlatform);
    registerNodeType("playerLocation", createPlayerLocation);
    registerNodeType("polyTrail", createPolyTrail);
    registerNodeType("projector", createProjector);
    registerNodeType("puppetMaster", createPuppetMaster);
    registerNodeType("randomNumber", createRandomNumber);
    registerNodeType("rumble", createRumble);
    registerNodeType("sequencer", createSequencer);
    registerNodeType("shader", createShader);
    registerNodeType("sndfx", createSndfx);
    registerNodeType("audioBusManipulator", createAudioBusManipulator);
    registerNodeType("timer", createTimer);
    registerNodeType("toggle", createToggle);
    registerNodeType("transform", createTransform);
    registerNodeType("worldLocator", createWorldLocator);
}

#include "elem/unk_static48.h"

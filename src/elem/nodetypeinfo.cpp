#line 2 "c:/ad/jack/src/elem/nodetypeinfo.cpp"
// The file name is made up (the original's isn't known).
// The node types of the scene graph: each has a name, a parent type and a table of attributes
// (an id, a name, a type and a default) that adds to the parent's; some repeat their last
// attributes. The types register themselves in a list sorted by name. The type names in the
// strings are real; the globals are named after them, the rest made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <vector>
#include <algorithm>
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

extern "C" {
void free(void* p);
}

// An attribute
struct NodeAttributeInfo {
    /* 0x0 */ int mId;
    /* 0x4 */ const char* mName;
    /* 0x8 */ int mType;  // flags: 0x100 saved
    /* 0xC */ float mDefault;
};

// A node type
class NodeTypeInfo {
public:
    NodeTypeInfo(const NodeTypeInfo* parent, const char* name, int count, int repeat,
                   const NodeAttributeInfo* attrs, int copy = 0);
    ~NodeTypeInfo();
    const char* getName() const;
    const NodeAttributeInfo* getAttribute(int index) const;  // the parent's too
    const NodeAttributeInfo* findAttribute(const char* name) const;

    /* 0x00 */ const NodeTypeInfo* mParent;
    /* 0x04 */ const char* mName;
    /* 0x08 */ int mFirstAttribute;  // the parent's count
    /* 0x0C */ int mAttributeCount;  // the parent's included
    /* 0x10 */ int mRepeatCount;  // how many of the last ones repeat
    /* 0x14 */ const NodeAttributeInfo* mAttributes;  // its own
    /* 0x18 */ int mOwnsCopies;  // of the names and attributes
};

struct NodeTypeInfoLess {
    bool operator()(const NodeTypeInfo* first, const NodeTypeInfo* second) const
    {
        return strcmp(first->getName(), second->getName()) < 0;
    }
    bool operator()(const NodeTypeInfo* type, const char* name) const { return strcmp(type->getName(), name) < 0; }
    bool operator()(const char* name, const NodeTypeInfo* type) const { return strcmp(name, type->getName()) < 0; }
};

// Adds a type to a list sorted by name (the original instantiates its search before the vector's
// destructor and the search by name, so this was defined first)
static inline void addNodeTypeInfo(std::vector<NodeTypeInfo*>& types, NodeTypeInfo* type)
{
    types.insert(std::lower_bound(types.begin(), types.end(), type, NodeTypeInfoLess()), type);
}

// The types, sorted by name
static inline std::vector<NodeTypeInfo*>& getNodeTypeInfos()
{
    static std::vector<NodeTypeInfo*> types;
    return types;
}

// 0x801708C0
// A type by name
const NodeTypeInfo* findNodeTypeInfo(const char* name)
{
    std::vector<NodeTypeInfo*>& types = getNodeTypeInfos();
    const char* key = name;
    std::vector<NodeTypeInfo*>::iterator it = std::lower_bound(types.begin(), types.end(), key, NodeTypeInfoLess());
    if (it != types.end() && !NodeTypeInfoLess()(key, *it)) {
        return *it;
    }
    return 0;
}

// 0x80170984
NodeTypeInfo::NodeTypeInfo(const NodeTypeInfo* parent, const char* name, int count, int repeat,
                               const NodeAttributeInfo* attrs, int copy)
{
    mName = name;
    mAttributeCount = count;
    mRepeatCount = repeat;
    mParent = parent;
    mAttributes = attrs;
    mOwnsCopies = copy;
    if (parent != 0) {
        mFirstAttribute = parent->mAttributeCount;
    } else {
        mFirstAttribute = 0;
    }
    if (copy) {
        mName = strdup(mName);
        int count = mAttributeCount - mFirstAttribute;
        NodeAttributeInfo* own = new NodeAttributeInfo[count];
        for (int i = 0; i < count; i++) {
            own[i] = attrs[i];
            own[i].mName = strdup(own[i].mName);
        }
        mAttributes = own;
    }
    addNodeTypeInfo(getNodeTypeInfos(), this);
}

// 0x80170C64
NodeTypeInfo::~NodeTypeInfo()
{
    std::vector<NodeTypeInfo*>& types = getNodeTypeInfos();
    types.erase(std::lower_bound(types.begin(), types.end(), this, NodeTypeInfoLess()));
    if (mOwnsCopies) {
        free((void*)mName);
        int count = mAttributeCount - mFirstAttribute;
        for (int i = 0; i < count; i++) {
            free((void*)mAttributes[i].mName);
        }
        delete[] (NodeAttributeInfo*)mAttributes;
    }
}

// 0x80171CFC
const char* NodeTypeInfo::getName() const
{
    return mName;
}

// 0x80171D04
const NodeAttributeInfo* NodeTypeInfo::getAttribute(int index) const
{
    if (index < mFirstAttribute) {
        return mParent->getAttribute(index);
    }
    if (index < mAttributeCount) {
        return &mAttributes[index - mFirstAttribute];
    }
    int repeat = mRepeatCount;
    return &mAttributes[(mAttributeCount - repeat) + (index - mAttributeCount) % repeat];
}

// 0x80171D68
const NodeAttributeInfo* NodeTypeInfo::findAttribute(const char* name) const
{
    for (int i = 0; i < mAttributeCount - mFirstAttribute; i++) {
        if (!strcmp(mAttributes[i].mName, name)) {
            return &mAttributes[i];
        }
    }
    if (mParent) {
        return mParent->findAttribute(name);
    }
    return 0;
}

// The attribute tables
static const NodeAttributeInfo s_nodeAttributes[] = {
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_dagAttributes[] = {
    {0, "lodVisibility", 5, 1.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_transformAttributes[] = {
    {1, "translateX", 1, 0.0f},
    {2, "translateY", 1, 0.0f},
    {3, "translateZ", 1, 0.0f},
    {4, "rotateX", 2, 0.0f},
    {5, "rotateY", 2, 0.0f},
    {6, "rotateZ", 2, 0.0f},
    {7, "scaleX", 3, 1.0f},
    {8, "scaleY", 3, 1.0f},
    {9, "scaleZ", 3, 1.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_jointAttributes[] = {
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_lodAttributes[] = {
    {10, "cameraDistance", 1, 0.0f},
    {11, "output[0]", 4, 0.0f},
    {12, "output[1]", 4, 0.0f},
    {13, "output[2]", 4, 0.0f},
    {14, "output[3]", 4, 0.0f},
    {15, "output[4]", 4, 0.0f},
    {16, "output[5]", 4, 0.0f},
    {17, "output[6]", 4, 0.0f},
    {18, "output[7]", 4, 0.0f},
    {19, "output[8]", 4, 0.0f},
    {20, "output[9]", 4, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_locatorAttributes[] = {
    {1, "localPositionX", 1, 0.0f},
    {2, "localPositionY", 1, 0.0f},
    {3, "localPositionZ", 1, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_lightAttributes[] = {
    {4, "colorR", 4, 0.0f},
    {5, "colorG", 4, 0.0f},
    {6, "colorB", 4, 0.0f},
    {7, "intensity", 3, 0.0f},
    {8, "coneAngle", 2, 0.0f},
    {9, "penumbraAngle", 2, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_platformAttributes[] = {
    {1, "touch", 21, 0.0f},
    {2, "whack", 21, 0.0f},
    {3, "actionButton", 21, 0.0f},
    {4, "actionButtonPressure", 20, 0.0f},
    {5, "joystickEnable", 13, 0.0f},
    {6, "joystickOn", 21, 0.0f},
    {7, "joystickX", 20, 0.0f},
    {8, "joystickY", 20, 0.0f},
    {9, "gameVisible", 12, 1.0f},
    {10, "gameSolid", 13, 1.0f},
    {11, "gameInW", 11, 0.0f},
    {12, "gameInX", 11, 0.0f},
    {13, "gameInY", 11, 0.0f},
    {14, "gameInZ", 11, 0.0f},
    {15, "gameOutW", 19, 0.0f},
    {16, "gameOutX", 19, 0.0f},
    {17, "gameOutY", 19, 0.0f},
    {18, "gameOutZ", 19, 0.0f},
    {19, "slippery", 13, 0.0f},
    {20, "pushEnable", 13, 0.0f},
    {21, "pushX", 11, 0.0f},
    {22, "pushY", 11, 0.0f},
    {23, "pushZ", 11, 0.0f},
    {24, "pushRadial", 11, 0.0f},
    {25, "MeshOffset", 11, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_sndfxAttributes[] = {
    {4, "enable", 5, 0.0f},
    {5, "volume", 4, 0.0f},
    {6, "pan", 3, 0.0f},
    {7, "pitchAdjust", 3, 0.0f},
    {8, "maxDistance", 1, 1000.0f},
    {9, "minDistance", 1, 1.0f},
    {10, "attack", 0, 0.0f},
    {11, "decay", 0, 0.0f},
    {12, "sustain", 3, 0.0f},
    {13, "release", 0, 0.0f},
    {14, "isPlaying", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_audioBusManipulatorAttributes[] = {
    {0, "masterVolume", 3, 0.0f},
    {1, "masterPitch", 3, 0.0f},
    {2, "sfxVolume", 3, 0.0f},
    {3, "sfxPitch", 3, 0.0f},
    {4, "dialogVolume", 3, 0.0f},
    {5, "dialogPitch", 3, 0.0f},
    {6, "musicVolume", 3, 0.0f},
    {7, "musicPitch", 3, 0.0f},
    {8, "backgroundVolume", 3, 0.0f},
    {9, "backgroundPitch", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_playerLocationAttributes[] = {
    {4, "teleport", 5, 0.0f},
    {5, "teleported", 261, 0.0f},
    {6, "clearTeleported", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_levelSwitchAttributes[] = {
    {0, "activate", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_cameraAttributes[] = {
    {4, "enable", 5, 0.0f},
    {5, "freezePlayer", 5, 1.0f},
    {6, "followPlayer", 5, 0.0f},
    {7, "fov", 2, 90.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_combinerAttributes[] = {
    {0, "inputs[0]", 35, 0.0f},
    {1, "inputs[1]", 35, 0.0f},
    {2, "inputs[2]", 35, 0.0f},
    {3, "inputs[3]", 35, 0.0f},
    {4, "inputs[4]", 35, 0.0f},
    {5, "inputs[5]", 35, 0.0f},
    {6, "inputs[6]", 35, 0.0f},
    {7, "inputs[7]", 35, 0.0f},
    {8, "inputs[8]", 35, 0.0f},
    {9, "inputs[9]", 35, 0.0f},
    {10, "inputs[10]", 35, 0.0f},
    {11, "inputs[11]", 35, 0.0f},
    {12, "inputs[12]", 35, 0.0f},
    {13, "inputs[13]", 35, 0.0f},
    {14, "inputs[14]", 35, 0.0f},
    {15, "inputs[15]", 35, 0.0f},
    {16, "index", 259, 0.0f},
    {17, "output", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_mathNodeAttributes[] = {
    {0, "function", 3, 0.0f},
    {1, "in0X", 3, 0.0f},
    {2, "in0Y", 3, 0.0f},
    {3, "in0Z", 3, 0.0f},
    {4, "in1X", 3, 0.0f},
    {5, "in1Y", 3, 0.0f},
    {6, "in1Z", 3, 0.0f},
    {7, "out0X", 259, 0.0f},
    {8, "out0Y", 259, 0.0f},
    {9, "out0Z", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_toggleAttributes[] = {
    {0, "pause", 5, 0.0f},
    {1, "turnOn", 5, 0.0f},
    {2, "turnOff", 5, 0.0f},
    {3, "toggle", 5, 0.0f},
    {4, "lock", 5, 0.0f},
    {5, "onTime", 0, 0.0f},
    {6, "offTime", 0, 0.0f},
    {7, "output", 260, 0.0f},
    {8, "goal", 261, 0.0f},
    {9, "state", 261, 0.0f},
    {10, "stable", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_timerAttributes[] = {
    {0, "startTime", 0, 0.0f},
    {1, "stopTime", 0, 0.0f},
    {2, "rate", 3, 0.0f},
    {3, "enable", 5, 0.0f},
    {4, "repeat", 5, 0.0f},
    {5, "reset", 5, 0.0f},
    {6, "currentTime", 256, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_sequencerAttributes[] = {
    {0, "enable", 5, 0.0f},
    {1, "rate", 3, 0.0f},
    {2, "currentSeg", 259, 0.0f},
    {3, "currentTime", 256, 0.0f},
    {4, "Active", 261, 0.0f},
    {5, "Enable", 5, 0.0f},
    {6, "Start", 0, 0.0f},
    {7, "End", 0, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_damperAttributes[] = {
    {0, "enable", 5, 0.0f},
    {1, "goal", 3, 0.0f},
    {2, "rate", 3, 0.0f},
    {3, "acceleration", 3, 0.0f},
    {4, "output", 259, 0.0f},
    {5, "distance", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pSystemAttributes[] = {
    {4, "enable", 5, 0.0f},
    {5, "emitRate", 3, 0.0f},
    {6, "updateRate", 3, 0.0f},
    {7, "sortOffset", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pRendererAttributes[] = {
    {0, "enable", 5, 0.0f},
    {1, "useZWrites", 5, 0.0f},
    {2, "useLighting", 5, 0.0f},
    {3, "useDepthSort", 5, 0.0f},
    {4, "perParticleAge1", 3, 0.0f},
    {5, "perParticleAge2", 3, 0.0f},
    {6, "color1R", 3, 0.0f},
    {7, "color1G", 3, 0.0f},
    {8, "color1B", 3, 0.0f},
    {9, "color2R", 3, 0.0f},
    {10, "color2G", 3, 0.0f},
    {11, "color2B", 3, 0.0f},
    {12, "alpha1", 3, 0.0f},
    {13, "alpha2", 3, 0.0f},
    {14, "size1", 3, 0.0f},
    {15, "size2", 3, 0.0f},
    {16, "maxSizeMode", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pRendererBAttributes[] = {
    {0, "enable", 5, 0.0f},
    {1, "useZWrites", 5, 0.0f},
    {2, "useLighting", 5, 0.0f},
    {3, "useDepthSort", 5, 0.0f},
    {4, "blendMode", 3, 0.0f},
    {5, "color1R", 3, 0.0f},
    {6, "color1G", 3, 0.0f},
    {7, "color1B", 3, 0.0f},
    {8, "color2R", 3, 0.0f},
    {9, "color2G", 3, 0.0f},
    {10, "color2B", 3, 0.0f},
    {11, "colorAge1", 3, 0.0f},
    {12, "colorAge2", 3, 0.0f},
    {13, "alpha1", 3, 0.0f},
    {14, "alpha2", 3, 0.0f},
    {15, "alphaAge1", 3, 0.0f},
    {16, "alphaAge2", 3, 0.0f},
    {17, "size1", 3, 0.0f},
    {18, "size2", 3, 0.0f},
    {19, "sizeAge1", 3, 0.0f},
    {20, "sizeAge2", 3, 0.0f},
    {21, "maxSizeMode", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pComponentAttributes[] = {
    {4, "enable", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pEmitterAttributes[] = {
    {5, "emitRate", 3, 0.0f},
    {6, "positionVarianceX", 3, 0.0f},
    {7, "positionVarianceY", 3, 0.0f},
    {8, "positionVarianceZ", 3, 0.0f},
    {9, "velocityBaseX", 3, 0.0f},
    {10, "velocityBaseY", 3, 0.0f},
    {11, "velocityBaseZ", 3, 0.0f},
    {12, "velocityVarianceX", 3, 0.0f},
    {13, "velocityVarianceY", 3, 0.0f},
    {14, "velocityVarianceZ", 3, 0.0f},
    {15, "scaleRangeMin", 3, 1.0f},
    {16, "scaleRangeMax", 3, 1.0f},
    {17, "localVelocityFactor", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pBodyEmitterAttributes[] = {
    {5, "emitRate", 3, 0.0f},
    {6, "positionVarianceX", 3, 0.0f},
    {7, "positionVarianceY", 3, 0.0f},
    {8, "positionVarianceZ", 3, 0.0f},
    {9, "velocityBaseX", 3, 0.0f},
    {10, "velocityBaseY", 3, 0.0f},
    {11, "velocityBaseZ", 3, 0.0f},
    {12, "velocityVarianceX", 3, 0.0f},
    {13, "velocityVarianceY", 3, 0.0f},
    {14, "velocityVarianceZ", 3, 0.0f},
    {15, "scaleRangeMin", 3, 1.0f},
    {16, "scaleRangeMax", 3, 1.0f},
    {17, "localVelocityFactor", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pBurstEmitterAttributes[] = {
    {5, "emitRate", 3, 0.0f},
    {6, "spacing", 3, 0.0f},
    {7, "maxCount", 3, 0.0f},
    {8, "velocityBaseX", 3, 0.0f},
    {9, "velocityBaseY", 3, 0.0f},
    {10, "velocityBaseZ", 3, 0.0f},
    {11, "velocityVarianceX", 3, 0.0f},
    {12, "velocityVarianceY", 3, 0.0f},
    {13, "velocityVarianceZ", 3, 0.0f},
    {14, "kinkCountMin", 3, 0.0f},
    {15, "kinkCountMax", 3, 0.0f},
    {16, "kinkRadialOffsetMin", 3, 0.0f},
    {17, "kinkRadialOffsetMax", 3, 0.0f},
    {18, "kinkAxialOffsetMin", 3, 0.0f},
    {19, "kinkAxialOffsetMax", 3, 0.0f},
    {20, "kinkSmoothnessMin", 3, 0.0f},
    {21, "kinkSmoothnessMax", 3, 0.0f},
    {22, "branchLevelMin", 3, 0.0f},
    {23, "branchLevelMax", 3, 0.0f},
    {24, "splitCountMin", 3, 0.0f},
    {25, "splitCountMax", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pAcceleratorAttributes[] = {
    {5, "nearMagnitude", 3, 0.0f},
    {6, "farMagnitude", 3, 0.0f},
    {7, "maxDistance", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pGravityAttributes[] = {
    {5, "magnitude", 3, 0.0f},
    {6, "maxDistance", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pVortexAttributes[] = {
    {5, "radius", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pPlaneDeflectorAttributes[] = {
    {5, "normalFactor", 3, 0.0f},
    {6, "tangentalFactor", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pSphereDeflectorAttributes[] = {
    {5, "normalFactor", 3, 0.0f},
    {6, "tangentalFactor", 3, 0.0f},
    {7, "radius", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pSinkAttributes[] = {
    {5, "maxAge", 3, 0.0f},
    {6, "maxDistance", 3, 0.0f},
    {7, "justSunk", 3, 0.0f},
    {8, "totalSunk", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pBoxSinkAttributes[] = {
    {5, "sizeX", 3, 0.0f},
    {6, "sizeY", 3, 0.0f},
    {7, "sizeZ", 3, 0.0f},
    {8, "justSunk", 3, 0.0f},
    {9, "totalSunk", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_pNullAttributes[] = {
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_critterGeneratorAttributes[] = {
    {4, "g2g", 5, 0.0f},
    {5, "playAnimIndex", 3, 1.0f},
    {6, "numGenerated", 259, 0.0f},
    {7, "numAlive", 259, 0.0f},
    {8, "numDead", 259, 0.0f},
    {9, "maxGenerated", 3, 1.0f},
    {10, "maxAlive", 3, 0.0f},
    {11, "critterRange", 1, 0.0f},
    {12, "emitDelay", 0, 0.0f},
    {13, "enable", 5, 1.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_randomNumberAttributes[] = {
    {0, "enable", 5, 0.0f},
    {1, "minNumber", 3, 0.0f},
    {2, "maxNumber", 3, 0.0f},
    {3, "updateTime", 0, 0.0f},
    {4, "smoothTransition", 5, 0.0f},
    {5, "output", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_blendWeightedAttributes[] = {
    {0, "input[0]", 3, 0.0f},
    {1, "input[1]", 3, 0.0f},
    {2, "input[2]", 3, 0.0f},
    {3, "input[3]", 3, 0.0f},
    {4, "input[4]", 3, 0.0f},
    {5, "input[5]", 3, 0.0f},
    {6, "input[6]", 3, 0.0f},
    {7, "input[7]", 3, 0.0f},
    {8, "input[8]", 3, 0.0f},
    {9, "input[9]", 3, 0.0f},
    {10, "weight[0]", 3, 1.0f},
    {11, "weight[1]", 3, 1.0f},
    {12, "weight[2]", 3, 1.0f},
    {13, "weight[3]", 3, 1.0f},
    {14, "weight[4]", 3, 1.0f},
    {15, "weight[5]", 3, 1.0f},
    {16, "weight[6]", 3, 1.0f},
    {17, "weight[7]", 3, 1.0f},
    {18, "weight[8]", 3, 1.0f},
    {19, "weight[9]", 3, 1.0f},
    {20, "output", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_effectControlAttributes[] = {
    {0, "autoUnload", 5, 0.0f},
    {1, "requestUnload", 261, 0.0f},
    {2, "forceUnload", 5, 0.0f},
    {3, "detachEffect", 5, 0.0f},
    {4, "fxIn[0]", 259, 0.0f},
    {5, "fxIn[1]", 259, 0.0f},
    {6, "fxIn[2]", 259, 0.0f},
    {7, "fxIn[3]", 259, 0.0f},
    {8, "fxIn[4]", 259, 0.0f},
    {9, "fxIn[5]", 259, 0.0f},
    {10, "fxIn[6]", 259, 0.0f},
    {11, "fxIn[7]", 259, 0.0f},
    {12, "fxIn[8]", 259, 0.0f},
    {13, "fxIn[9]", 259, 0.0f},
    {14, "fxOut[0]", 259, 0.0f},
    {15, "fxOut[1]", 259, 0.0f},
    {16, "fxOut[2]", 259, 0.0f},
    {17, "fxOut[3]", 259, 0.0f},
    {18, "fxOut[4]", 259, 0.0f},
    {19, "fxOut[5]", 259, 0.0f},
    {20, "fxOut[6]", 259, 0.0f},
    {21, "fxOut[7]", 259, 0.0f},
    {22, "fxOut[8]", 259, 0.0f},
    {23, "fxOut[9]", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_effectAttributes[] = {
    {4, "loadEffect", 5, 0.0f},
    {5, "stopEffect", 5, 0.0f},
    {6, "detachEffect", 5, 0.0f},
    {7, "fxTotal", 259, 0.0f},
    {8, "fxActive", 3, 0.0f},
    {9, "autoStop", 5, 1.0f},
    {10, "autoDetach", 5, 0.0f},
    {11, "fxIn[0]", 3, 0.0f},
    {12, "fxIn[1]", 3, 0.0f},
    {13, "fxIn[2]", 3, 0.0f},
    {14, "fxIn[3]", 3, 0.0f},
    {15, "fxIn[4]", 3, 0.0f},
    {16, "fxIn[5]", 3, 0.0f},
    {17, "fxIn[6]", 3, 0.0f},
    {18, "fxIn[7]", 3, 0.0f},
    {19, "fxIn[8]", 3, 0.0f},
    {20, "fxIn[9]", 3, 0.0f},
    {21, "fxOut[0]", 259, 0.0f},
    {22, "fxOut[1]", 259, 0.0f},
    {23, "fxOut[2]", 259, 0.0f},
    {24, "fxOut[3]", 259, 0.0f},
    {25, "fxOut[4]", 259, 0.0f},
    {26, "fxOut[5]", 259, 0.0f},
    {27, "fxOut[6]", 259, 0.0f},
    {28, "fxOut[7]", 259, 0.0f},
    {29, "fxOut[8]", 259, 0.0f},
    {30, "fxOut[9]", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_expressionAttributes[] = {
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_shaderAttributes[] = {
    {0, "texture1CurrentFrame", 3, 0.0f},
    {1, "texture1FrameRate", 3, 0.0f},
    {2, "texture1Scale", 3, 0.0f},
    {3, "texture1Rotation", 3, 0.0f},
    {4, "texture1TranslateU", 3, 0.0f},
    {5, "texture1TranslateV", 3, 0.0f},
    {6, "texture1URate", 3, 0.0f},
    {7, "texture1URate", 3, 0.0f},
    {8, "texture2CurrentFrame", 3, 0.0f},
    {9, "texture2FrameRate", 3, 0.0f},
    {10, "texture2Scale", 3, 0.0f},
    {11, "texture2Rotation", 3, 0.0f},
    {12, "texture2TranslateU", 3, 0.0f},
    {13, "texture2TranslateV", 3, 0.0f},
    {14, "texture2URate", 3, 0.0f},
    {15, "texture2URate", 3, 0.0f},
    {16, "texture3CurrentFrame", 3, 0.0f},
    {17, "texture3FrameRate", 3, 0.0f},
    {18, "texture3Scale", 3, 0.0f},
    {19, "texture3Rotation", 3, 0.0f},
    {20, "texture3TranslateU", 3, 0.0f},
    {21, "texture3TranslateV", 3, 0.0f},
    {22, "texture3URate", 3, 0.0f},
    {23, "texture3URate", 3, 0.0f},
    {24, "texture4CurrentFrame", 3, 0.0f},
    {25, "texture4FrameRate", 3, 0.0f},
    {26, "texture4Scale", 3, 0.0f},
    {27, "texture4Rotation", 3, 0.0f},
    {28, "texture4TranslateU", 3, 0.0f},
    {29, "texture4TranslateV", 3, 0.0f},
    {30, "texture4URate", 3, 0.0f},
    {31, "texture4URate", 3, 0.0f},
    {32, "enableLighting", 5, 0.0f},
    {33, "diffuseRed", 4, 0.0f},
    {34, "diffuseGreen", 4, 0.0f},
    {35, "diffuseBlue", 4, 0.0f},
    {36, "ambientRed", 4, 0.0f},
    {37, "ambientGreen", 4, 0.0f},
    {38, "ambientBlue", 4, 0.0f},
    {39, "specularRed", 4, 0.0f},
    {40, "specularGreen", 4, 0.0f},
    {41, "specularBlue", 4, 0.0f},
    {42, "emissiveRed", 4, 0.0f},
    {43, "emissiveGreen", 4, 0.0f},
    {44, "emissiveBlue", 4, 0.0f},
    {45, "power", 3, 0.0f},
    {46, "ShaderAlpha", 4, 0.0f},
    {47, "alphaRef", 4, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_gameSaveControlAttributes[] = {
    {4, "doSave", 5, 0.0f},
    {5, "active", 261, 0.0f},
    {6, "restored", 261, 0.0f},
    {7, "clearRestored", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_gameStateAttributes[] = {
    {0, "value0", 259, 0.0f},
    {1, "value1", 259, 0.0f},
    {2, "value2", 259, 0.0f},
    {3, "value3", 259, 0.0f},
    {4, "value4", 259, 0.0f},
    {5, "value5", 259, 0.0f},
    {6, "value6", 259, 0.0f},
    {7, "value7", 259, 0.0f},
    {8, "value8", 259, 0.0f},
    {9, "value9", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_polyTrailAttributes[] = {
    {1, "enable", 5, 0.0f},
    {2, "lineLength", 1, 0.0f},
    {3, "maxDistance", 1, 0.0f},
    {4, "maxAge", 0, 0.0f},
    {5, "startColorR", 3, 0.0f},
    {6, "startColorG", 3, 0.0f},
    {7, "startColorB", 3, 0.0f},
    {8, "endColorR", 3, 0.0f},
    {9, "endColorG", 3, 0.0f},
    {10, "endColorB", 3, 0.0f},
    {11, "subdivisions", 3, 0.0f},
    {12, "billboard", 5, 0.0f},
    {13, "paramMode", 3, 6.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_worldLocatorAttributes[] = {
    {4, "worldPosX", 1, 0.0f},
    {5, "worldPosY", 1, 0.0f},
    {6, "worldPosZ", 1, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_rumbleAttributes[] = {
    {4, "rumbleScale", 3, 0.0f},
    {5, "bigRumble", 3, 0.0f},
    {6, "littleRumble", 3, 0.0f},
    {7, "shakeVertical", 2, 0.0f},
    {8, "shakeHorizontal", 2, 0.0f},
    {9, "distanceAttenuation", 5, 0.0f},
    {10, "innerDistance", 1, 0.0f},
    {11, "outerDistance", 1, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_latchAttributes[] = {
    {0, "input", 3, 0.0f},
    {1, "update", 5, 0.0f},
    {2, "output", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_helpnodeAttributes[] = {
    {0, "activate", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_puppetMasterAttributes[] = {
    {4, "walkThisWay", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_projectorAttributes[] = {
    {1, "textureFrame", 3, 0.0f},
    {2, "textureAlpha", 4, 1.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_luaScriptAttributes[] = {
    {0, "run", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const NodeAttributeInfo s_bodyAttributes[] = {
    {4, "loadBody", 5, 1.0f},
    {5, "gameVisible", 12, 1.0f},
    {6, "activeAnim", 3, 1.0f},
    {7, "playAnim", 5, 0.0f},
    {8, "loopAnim", 5, 0.0f},
    {9, "animPlaying", 5, 0.0f},
    {10, "updateSpeed", 4, 1.0f},
    {0, 0, 0, 0.0f},
};

// The types
NodeTypeInfo g_nodeType(0, "node", 0, 0, s_nodeAttributes);
NodeTypeInfo g_combinerType(&g_nodeType, "combiner", 18, 0, s_combinerAttributes);
NodeTypeInfo g_mathNodeType(&g_nodeType, "mathNode", 10, 0, s_mathNodeAttributes);
NodeTypeInfo g_toggleType(&g_nodeType, "toggle", 11, 0, s_toggleAttributes);
NodeTypeInfo g_dagType(&g_nodeType, "dag", 1, 0, s_dagAttributes);
NodeTypeInfo g_transformType(&g_dagType, "transform", 10, 0, s_transformAttributes);
NodeTypeInfo g_jointType(&g_transformType, "joint", 10, 0, s_jointAttributes);
NodeTypeInfo g_lodType(&g_transformType, "lod", 21, 0, s_lodAttributes);
NodeTypeInfo g_locatorType(&g_dagType, "locator", 4, 0, s_locatorAttributes);
NodeTypeInfo g_lightType(&g_locatorType, "light", 10, 0, s_lightAttributes);
NodeTypeInfo g_platformType(&g_dagType, "platform", 26, 0, s_platformAttributes);
NodeTypeInfo g_sndfxType(&g_locatorType, "sndfx", 15, 0, s_sndfxAttributes);
NodeTypeInfo g_audioBusManipulatorType(&g_nodeType, "audioBusManipulator", 10, 0, s_audioBusManipulatorAttributes);
NodeTypeInfo g_playerLocationType(&g_locatorType, "playerLocation", 7, 0, s_playerLocationAttributes);
NodeTypeInfo g_levelSwitchType(&g_nodeType, "levelSwitch", 1, 0, s_levelSwitchAttributes);
NodeTypeInfo g_cameraType(&g_locatorType, "camera", 8, 0, s_cameraAttributes);
NodeTypeInfo g_timerType(&g_nodeType, "timer", 7, 0, s_timerAttributes);
NodeTypeInfo g_sequencerType(&g_nodeType, "sequencer", 8, 4, s_sequencerAttributes);
NodeTypeInfo g_damperType(&g_nodeType, "damper", 6, 0, s_damperAttributes);
NodeTypeInfo g_pSystemType(&g_locatorType, "pSystem", 8, 0, s_pSystemAttributes);
NodeTypeInfo g_pRendererType(&g_nodeType, "pRenderer", 17, 0, s_pRendererAttributes);
NodeTypeInfo g_pRendererBType(&g_nodeType, "pRendererB", 22, 0, s_pRendererBAttributes);
NodeTypeInfo g_pComponentType(&g_locatorType, "pComponent", 5, 0, s_pComponentAttributes);
NodeTypeInfo g_pEmitterType(&g_pComponentType, "pEmitter", 18, 0, s_pEmitterAttributes);
NodeTypeInfo g_pBodyEmitterType(&g_pComponentType, "pBodyEmitter", 18, 0, s_pBodyEmitterAttributes);
NodeTypeInfo g_pBurstEmitterType(&g_pComponentType, "pBurstEmitter", 26, 0, s_pBurstEmitterAttributes);
NodeTypeInfo g_pAcceleratorType(&g_pComponentType, "pAccelerator", 8, 0, s_pAcceleratorAttributes);
NodeTypeInfo g_pGravityType(&g_pComponentType, "pGravity", 7, 0, s_pGravityAttributes);
NodeTypeInfo g_pVortexType(&g_pComponentType, "pVortex", 6, 0, s_pVortexAttributes);
NodeTypeInfo g_pPlaneDeflectorType(&g_pComponentType, "pPlaneDeflector", 7, 0, s_pPlaneDeflectorAttributes);
NodeTypeInfo g_pSphereDeflectorType(&g_pComponentType, "pSphereDeflector", 8, 0, s_pSphereDeflectorAttributes);
NodeTypeInfo g_pSinkType(&g_pComponentType, "pSink", 9, 0, s_pSinkAttributes);
NodeTypeInfo g_pBoxSinkType(&g_pComponentType, "pBoxSink", 10, 0, s_pBoxSinkAttributes);
NodeTypeInfo g_pNullType(&g_pComponentType, "pNull", 5, 0, s_pNullAttributes);
NodeTypeInfo g_critterGeneratorType(&g_locatorType, "critterGenerator", 14, 0, s_critterGeneratorAttributes);
NodeTypeInfo g_randomNumberType(&g_nodeType, "randomNumber", 6, 0, s_randomNumberAttributes);
NodeTypeInfo g_blendWeightedType(&g_nodeType, "blendWeighted", 21, 0, s_blendWeightedAttributes);
NodeTypeInfo g_effectControlType(&g_nodeType, "effectControl", 24, 0, s_effectControlAttributes);
NodeTypeInfo g_effectType(&g_locatorType, "effect", 31, 0, s_effectAttributes);
NodeTypeInfo g_expressionType(&g_nodeType, "expression", 0, 0, s_expressionAttributes);
NodeTypeInfo g_shaderType(&g_nodeType, "shader", 48, 0, s_shaderAttributes);
NodeTypeInfo g_gameSaveControlType(&g_locatorType, "gameSaveControl", 8, 0, s_gameSaveControlAttributes);
NodeTypeInfo g_gameStateType(&g_nodeType, "gameState", 10, 0, s_gameStateAttributes);
NodeTypeInfo g_polyTrailType(&g_dagType, "polyTrail", 14, 0, s_polyTrailAttributes);
NodeTypeInfo g_worldLocatorType(&g_locatorType, "worldLocator", 7, 0, s_worldLocatorAttributes);
NodeTypeInfo g_rumbleType(&g_locatorType, "rumble", 12, 0, s_rumbleAttributes);
NodeTypeInfo g_latchType(&g_nodeType, "latch", 3, 0, s_latchAttributes);
NodeTypeInfo g_helpnodeType(&g_nodeType, "helpnode", 1, 0, s_helpnodeAttributes);
NodeTypeInfo g_puppetMasterType(&g_locatorType, "puppetMaster", 5, 0, s_puppetMasterAttributes);
NodeTypeInfo g_projectorType(&g_dagType, "projector", 3, 0, s_projectorAttributes);
NodeTypeInfo g_luaScriptType(&g_nodeType, "luaScript", 1, 0, s_luaScriptAttributes);
NodeTypeInfo g_bodyType(&g_locatorType, "body", 11, 0, s_bodyAttributes);

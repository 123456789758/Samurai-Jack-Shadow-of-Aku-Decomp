#line 2 "c:/ad/jack/src/elem/unk_801708C0.cpp"
// The node types of the scene graph: each has a name, a parent type and a table of attributes
// (an id, a name, a type and a default) that adds to the parent's; some repeat their last
// attributes. The types register themselves in a list sorted by name. All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <string.h>
#include <vector>
#include <algorithm>
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

extern "C" {
void free(void* p);
char* fn_801B8D8C(const char* s);  // a copy of the string (malloc)
}

// An attribute
struct Struct_80170984_Attr {
    int unk0;          // id
    const char* unk4;  // name
    int unk8;          // type
    float unkC;        // default
};

// A node type
class Class_80170984 {
public:
    Class_80170984(const Class_80170984* parent, const char* name, int count, int repeat,
                   const Struct_80170984_Attr* attrs, int copy = 0);
    ~Class_80170984();
    inline const char* fn_80171CFC() const;  // name
    const Struct_80170984_Attr* fn_80171D04(int i) const;  // an attribute by index
    const Struct_80170984_Attr* fn_80171D68(const char* name) const;  // by name

    const Class_80170984* unk0;  // parent
    const char* unk4;            // name
    int unk8;                    // first attribute (the parent's count)
    int unkC;                    // number of attributes, the parent's included
    int unk10;                   // how many of the last ones repeat
    const Struct_80170984_Attr* unk14;  // own attributes
    int unk18;                   // owns copies of the names and attributes
};

struct Struct_80170984_Less {
        // NON-MATCHING: first draft
    bool operator()(const Class_80170984* a, const Class_80170984* b) const
    {
        return strcmp(a->fn_80171CFC(), b->fn_80171CFC()) < 0;
    }
    bool operator()(const Class_80170984* a, const char* b) const { return strcmp(a->fn_80171CFC(), b) < 0; }
    bool operator()(const char* a, const Class_80170984* b) const { return strcmp(a, b->fn_80171CFC()) < 0; }
};

// The types, sorted by name
static inline std::vector<Class_80170984*>& fn_80170984_inline()
{
    static std::vector<Class_80170984*> types;
    return types;
}

// A type by name
const Class_80170984* fn_801708C0(const char* name)
{
    // NON-MATCHING: first draft
    std::vector<Class_80170984*>& v = fn_80170984_inline();
    std::vector<Class_80170984*>::iterator it = std::lower_bound(v.begin(), v.end(), name, Struct_80170984_Less());
    if (it != v.end() && !Struct_80170984_Less()(name, *it)) {
        return *it;
    }
    return 0;
}

Class_80170984::Class_80170984(const Class_80170984* parent, const char* name, int count, int repeat,
                               const Struct_80170984_Attr* attrs, int copy)
{
    // NON-MATCHING: first draft
    unk4 = name;
    unkC = count;
    unk10 = repeat;
    unk0 = parent;
    unk14 = attrs;
    unk18 = copy;
    if (parent == 0) {
        unk8 = 0;
    } else {
        unk8 = parent->unkC;
    }
    if (copy) {
        unk4 = fn_801B8D8C(unk4);
        int n = unkC - unk8;
        Struct_80170984_Attr* a = new Struct_80170984_Attr[n];
        Struct_80170984_Attr* p = a;
        for (int i = n; i > 0; i--) {
            *p = *attrs++;
            p->unk4 = fn_801B8D8C(p->unk4);
            p++;
        }
        unk14 = a;
    }
    std::vector<Class_80170984*>& v = fn_80170984_inline();
    v.insert(std::lower_bound(v.begin(), v.end(), this, Struct_80170984_Less()), this);
}

Class_80170984::~Class_80170984()
{
    // NON-MATCHING: first draft
    std::vector<Class_80170984*>& v = fn_80170984_inline();
    v.erase(std::lower_bound(v.begin(), v.end(), this, Struct_80170984_Less()));
    if (unk18) {
        free((void*)unk4);
        for (int i = 0; i < unkC - unk8; i++) {
            free((void*)unk14[i].unk4);
        }
        delete[] (Struct_80170984_Attr*)unk14;
    }
}

inline const char* Class_80170984::fn_80171CFC() const
{
    return unk4;
}

const Struct_80170984_Attr* Class_80170984::fn_80171D04(int i) const
{
    // NON-MATCHING: first draft
    const Class_80170984* t = this;
    while (i < t->unk8) {
        t = t->unk0;
    }
    if (i >= t->unkC) {
        int r = t->unk10;
        return &t->unk14[(t->unkC - r) + (i - t->unkC) % r];
    }
    return &t->unk14[i - t->unk8];
}

const Struct_80170984_Attr* Class_80170984::fn_80171D68(const char* name) const
{
    // NON-MATCHING: first draft
    const Class_80170984* t = this;
    do {
        for (int i = 0; i < t->unkC - t->unk8; i++) {
            if (!strcmp(t->unk14[i].unk4, name)) {
                return &t->unk14[i];
            }
        }
        t = t->unk0;
    } while (t);
    return 0;
}

// The attribute tables
static const Struct_80170984_Attr lbl_8023EDC4[] = {
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023EDE4[] = {
    {0, "lodVisibility", 5, 1.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023EE58[] = {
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

static const Struct_80170984_Attr lbl_8023EEF8[] = {
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023EF90[] = {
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

static const Struct_80170984_Attr lbl_8023F080[] = {
    {1, "localPositionX", 1, 0.0f},
    {2, "localPositionY", 1, 0.0f},
    {3, "localPositionZ", 1, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023F100[] = {
    {4, "colorR", 4, 0.0f},
    {5, "colorG", 4, 0.0f},
    {6, "colorB", 4, 0.0f},
    {7, "intensity", 3, 0.0f},
    {8, "coneAngle", 2, 0.0f},
    {9, "penumbraAngle", 2, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023F28C[] = {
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

static const Struct_80170984_Attr lbl_8023F490[] = {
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

static const Struct_80170984_Attr lbl_8023F5DC[] = {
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

static const Struct_80170984_Attr lbl_8023F6B4[] = {
    {4, "teleport", 5, 0.0f},
    {5, "teleported", 261, 0.0f},
    {6, "clearTeleported", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023F700[] = {
    {0, "activate", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023F744[] = {
    {4, "enable", 5, 0.0f},
    {5, "freezePlayer", 5, 1.0f},
    {6, "followPlayer", 5, 0.0f},
    {7, "fov", 2, 90.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023F864[] = {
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

static const Struct_80170984_Attr lbl_8023F9E8[] = {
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

static const Struct_80170984_Attr lbl_8023FAE0[] = {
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

static const Struct_80170984_Attr lbl_8023FBDC[] = {
    {0, "startTime", 0, 0.0f},
    {1, "stopTime", 0, 0.0f},
    {2, "rate", 3, 0.0f},
    {3, "enable", 5, 0.0f},
    {4, "repeat", 5, 0.0f},
    {5, "reset", 5, 0.0f},
    {6, "currentTime", 256, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023FC84[] = {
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

static const Struct_80170984_Attr lbl_8023FD30[] = {
    {0, "enable", 5, 0.0f},
    {1, "goal", 3, 0.0f},
    {2, "rate", 3, 0.0f},
    {3, "acceleration", 3, 0.0f},
    {4, "output", 259, 0.0f},
    {5, "distance", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023FDC4[] = {
    {4, "enable", 5, 0.0f},
    {5, "emitRate", 3, 0.0f},
    {6, "updateRate", 3, 0.0f},
    {7, "sortOffset", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_8023FEB8[] = {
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

static const Struct_80170984_Attr lbl_8024002C[] = {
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

static const Struct_80170984_Attr lbl_8024019C[] = {
    {4, "enable", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240298[] = {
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

static const Struct_80170984_Attr lbl_80240378[] = {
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

static const Struct_80170984_Attr lbl_80240544[] = {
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

static const Struct_80170984_Attr lbl_802406C4[] = {
    {5, "nearMagnitude", 3, 0.0f},
    {6, "farMagnitude", 3, 0.0f},
    {7, "maxDistance", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240710[] = {
    {5, "magnitude", 3, 0.0f},
    {6, "maxDistance", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240748[] = {
    {5, "radius", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240788[] = {
    {5, "normalFactor", 3, 0.0f},
    {6, "tangentalFactor", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_802407B8[] = {
    {5, "normalFactor", 3, 0.0f},
    {6, "tangentalFactor", 3, 0.0f},
    {7, "radius", 3, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240818[] = {
    {5, "maxAge", 3, 0.0f},
    {6, "maxDistance", 3, 0.0f},
    {7, "justSunk", 3, 0.0f},
    {8, "totalSunk", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240880[] = {
    {5, "sizeX", 3, 0.0f},
    {6, "sizeY", 3, 0.0f},
    {7, "sizeZ", 3, 0.0f},
    {8, "justSunk", 3, 0.0f},
    {9, "totalSunk", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_802408E0[] = {
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240960[] = {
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

static const Struct_80170984_Attr lbl_80240A48[] = {
    {0, "enable", 5, 0.0f},
    {1, "minNumber", 3, 0.0f},
    {2, "maxNumber", 3, 0.0f},
    {3, "updateTime", 0, 0.0f},
    {4, "smoothTransition", 5, 0.0f},
    {5, "output", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80240BA8[] = {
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

static const Struct_80170984_Attr lbl_80240E08[] = {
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

static const Struct_80170984_Attr lbl_80240FDC[] = {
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

static const Struct_80170984_Attr lbl_8024119C[] = {
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_802414A4[] = {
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

static const Struct_80170984_Attr lbl_802417E0[] = {
    {4, "doSave", 5, 0.0f},
    {5, "active", 261, 0.0f},
    {6, "restored", 261, 0.0f},
    {7, "clearRestored", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80241880[] = {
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

static const Struct_80170984_Attr lbl_802419AC[] = {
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

static const Struct_80170984_Attr lbl_80241AB0[] = {
    {4, "worldPosX", 1, 0.0f},
    {5, "worldPosY", 1, 0.0f},
    {6, "worldPosZ", 1, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80241B6C[] = {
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

static const Struct_80170984_Attr lbl_80241C0C[] = {
    {0, "input", 3, 0.0f},
    {1, "update", 5, 0.0f},
    {2, "output", 259, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80241C4C[] = {
    {0, "activate", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80241C78[] = {
    {4, "walkThisWay", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80241CB8[] = {
    {1, "textureFrame", 3, 0.0f},
    {2, "textureAlpha", 4, 1.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80241CEC[] = {
    {0, "run", 5, 0.0f},
    {0, 0, 0, 0.0f},
};

static const Struct_80170984_Attr lbl_80241D54[] = {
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
Class_80170984 lbl_80388B44(0, "node", 0, 0, lbl_8023EDC4);
Class_80170984 lbl_80388B60(&lbl_80388B44, "combiner", 18, 0, lbl_8023F864);
Class_80170984 lbl_80388B7C(&lbl_80388B44, "mathNode", 10, 0, lbl_8023F9E8);
Class_80170984 lbl_80388B98(&lbl_80388B44, "toggle", 11, 0, lbl_8023FAE0);
Class_80170984 lbl_80388BB4(&lbl_80388B44, "dag", 1, 0, lbl_8023EDE4);
Class_80170984 lbl_80388BD0(&lbl_80388BB4, "transform", 10, 0, lbl_8023EE58);
Class_80170984 lbl_80388BEC(&lbl_80388BD0, "joint", 10, 0, lbl_8023EEF8);
Class_80170984 lbl_80388C08(&lbl_80388BD0, "lod", 21, 0, lbl_8023EF90);
Class_80170984 lbl_80388C24(&lbl_80388BB4, "locator", 4, 0, lbl_8023F080);
Class_80170984 lbl_80388C40(&lbl_80388C24, "light", 10, 0, lbl_8023F100);
Class_80170984 lbl_80388C5C(&lbl_80388BB4, "platform", 26, 0, lbl_8023F28C);
Class_80170984 lbl_80388C78(&lbl_80388C24, "sndfx", 15, 0, lbl_8023F490);
Class_80170984 lbl_80388C94(&lbl_80388B44, "audioBusManipulator", 10, 0, lbl_8023F5DC);
Class_80170984 lbl_80388CB0(&lbl_80388C24, "playerLocation", 7, 0, lbl_8023F6B4);
Class_80170984 lbl_80388CCC(&lbl_80388B44, "levelSwitch", 1, 0, lbl_8023F700);
Class_80170984 lbl_80388CE8(&lbl_80388C24, "camera", 8, 0, lbl_8023F744);
Class_80170984 lbl_80388D04(&lbl_80388B44, "timer", 7, 0, lbl_8023FBDC);
Class_80170984 lbl_80388D20(&lbl_80388B44, "sequencer", 8, 4, lbl_8023FC84);
Class_80170984 lbl_80388D3C(&lbl_80388B44, "damper", 6, 0, lbl_8023FD30);
Class_80170984 lbl_80388D58(&lbl_80388C24, "pSystem", 8, 0, lbl_8023FDC4);
Class_80170984 lbl_80388D74(&lbl_80388B44, "pRenderer", 17, 0, lbl_8023FEB8);
Class_80170984 lbl_80388D90(&lbl_80388B44, "pRendererB", 22, 0, lbl_8024002C);
Class_80170984 lbl_80388DAC(&lbl_80388C24, "pComponent", 5, 0, lbl_8024019C);
Class_80170984 lbl_80388DC8(&lbl_80388DAC, "pEmitter", 18, 0, lbl_80240298);
Class_80170984 lbl_80388DE4(&lbl_80388DAC, "pBodyEmitter", 18, 0, lbl_80240378);
Class_80170984 lbl_80388E00(&lbl_80388DAC, "pBurstEmitter", 26, 0, lbl_80240544);
Class_80170984 lbl_80388E1C(&lbl_80388DAC, "pAccelerator", 8, 0, lbl_802406C4);
Class_80170984 lbl_80388E38(&lbl_80388DAC, "pGravity", 7, 0, lbl_80240710);
Class_80170984 lbl_80388E54(&lbl_80388DAC, "pVortex", 6, 0, lbl_80240748);
Class_80170984 lbl_80388E70(&lbl_80388DAC, "pPlaneDeflector", 7, 0, lbl_80240788);
Class_80170984 lbl_80388E8C(&lbl_80388DAC, "pSphereDeflector", 8, 0, lbl_802407B8);
Class_80170984 lbl_80388EA8(&lbl_80388DAC, "pSink", 9, 0, lbl_80240818);
Class_80170984 lbl_80388EC4(&lbl_80388DAC, "pBoxSink", 10, 0, lbl_80240880);
Class_80170984 lbl_80388EE0(&lbl_80388DAC, "pNull", 5, 0, lbl_802408E0);
Class_80170984 lbl_80388EFC(&lbl_80388C24, "critterGenerator", 14, 0, lbl_80240960);
Class_80170984 lbl_80388F18(&lbl_80388B44, "randomNumber", 6, 0, lbl_80240A48);
Class_80170984 lbl_80388F34(&lbl_80388B44, "blendWeighted", 21, 0, lbl_80240BA8);
Class_80170984 lbl_80388F50(&lbl_80388B44, "effectControl", 24, 0, lbl_80240E08);
Class_80170984 lbl_80388F6C(&lbl_80388C24, "effect", 31, 0, lbl_80240FDC);
Class_80170984 lbl_80388F88(&lbl_80388B44, "expression", 0, 0, lbl_8024119C);
Class_80170984 lbl_80388FA4(&lbl_80388B44, "shader", 48, 0, lbl_802414A4);
Class_80170984 lbl_80388FC0(&lbl_80388C24, "gameSaveControl", 8, 0, lbl_802417E0);
Class_80170984 lbl_80388FDC(&lbl_80388B44, "gameState", 10, 0, lbl_80241880);
Class_80170984 lbl_80388FF8(&lbl_80388BB4, "polyTrail", 14, 0, lbl_802419AC);
Class_80170984 lbl_80389014(&lbl_80388C24, "worldLocator", 7, 0, lbl_80241AB0);
Class_80170984 lbl_80389030(&lbl_80388C24, "rumble", 12, 0, lbl_80241B6C);
Class_80170984 lbl_8038904C(&lbl_80388B44, "latch", 3, 0, lbl_80241C0C);
Class_80170984 lbl_80389068(&lbl_80388B44, "helpnode", 1, 0, lbl_80241C4C);
Class_80170984 lbl_80389084(&lbl_80388C24, "puppetMaster", 5, 0, lbl_80241C78);
Class_80170984 lbl_803890A0(&lbl_80388BB4, "projector", 3, 0, lbl_80241CB8);
Class_80170984 lbl_803890BC(&lbl_80388B44, "luaScript", 1, 0, lbl_80241CEC);
Class_80170984 lbl_803890D8(&lbl_80388C24, "body", 11, 0, lbl_80241D54);

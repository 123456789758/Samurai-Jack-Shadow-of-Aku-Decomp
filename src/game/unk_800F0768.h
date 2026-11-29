#ifndef GAME_UNK_800F0768_H
#define GAME_UNK_800F0768_H
// The animation player (game/unk_800F0768.cpp): a model's joints and attachment points, posed by
// up to four blended animations, and drawn with a material per mesh. All names are placeholders
// (see CLAUDE.md).
#include <vector>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"

class Class_80192DE8;
class Class_80133938;
class Class_80039DD0;
class Class_801049C8;
struct Struct_800FDADC;
struct Struct_801049C8_Def;

// A pose: rotation (0-3), scale (4-6), position (8-10) and radius (11)
struct Struct_8016CC7C {
    float unk0[12];
};

// An attachment point of a skeleton (self-relative name at 0)
struct Struct_8016CA48 {
    int unk0;
    Struct_8016CC7C unk4;  // its rest pose
};

// A joint of a skeleton
struct Struct_8016CC7C_Joint {
    int unk0;    // name (self-relative)
    char unk4[4];
    short unk8;  // parent, or -1
    char unkA;   // its pose is taken from one animation, not blended
    char unkB;   // it scales with its parent
    char unkC[0x24];
    Struct_8016CC7C unk30;  // its rest pose
    float unk60[3][4];      // the inverse of its bind pose
    char unk90[0x10];
};

// An animation track (elem/unk_80171F9C.cpp)
struct Struct_80171F9C {
    int unk0;  // name (self-relative)
    short unk4;
    unsigned short unk6;  // flags: the component in bits 12-15
};

// An animation ('banm'): self-relative offsets
struct Struct_8016CA48_Anim {
    int unk0;   // number of joint tracks
    int unk4;   // the joint tracks (offsets, from unk4)
    int unk8;   // number of attachment point tracks
    int unkC;   // the attachment point tracks (offsets, from unkC)
    float unk10;  // length
};

// A mesh of a detail level
struct Struct_800F32A0_Mesh {
    int unk0;
    int unk4;   // number of joints
    int unk8;   // the joints (from unk8)
    int unkC;
    int unk10;  // (from unk10)
    int unk14;
    int unk18;  // (self-relative, 1 for none)
    char unk1C[0x8];
    int unk24;  // its material (self-relative, 1 for none)
};

// A detail level
struct Struct_800F32A0_Lod {
    const Struct_800F32A0_Mesh* fn_800F32A0_inline() const { return (const Struct_800F32A0_Mesh*)((const char*)&unk4 + unk4); }
    const Struct_800F32A0_Mesh& operator[](int i) const { return fn_800F32A0_inline()[i]; }

    int unk0;  // number of meshes
    int unk4;  // the meshes (from unk4)
    int unk8;
};

// A self-relative array: its number of elements and where they are
struct Struct_8016C984_Array {
    const char* fn_8016C984_inline() const { return (const char*)&unk4 + unk4; }  // the elements

    int unk0;  // number
    int unk4;  // the elements (self-relative)
};

// A skeleton ('body' resource): self-relative offsets
struct Struct_8016C984 {
    Struct_8016C984_Array unk0;   // the joints
    Struct_8016C984_Array unk8;   // the detail levels (offsets, 1 for none)
    Struct_8016C984_Array unk10;  // the attachment points
    int unk18;  // the root (an attachment point, 1 for none)
};

// A joint's state in an animation player
struct Struct_800F5360 {
    Struct_800F5360();  // game/unk_800F0768.cpp

    Mat unk0;   // relative to its parent
    Mat unk40;  // in the world (the position at 0x70)
    Struct_8016CC7C unk80;  // its pose
    const Struct_8016CC7C_Joint* unkB0;
    Struct_800F5360* unkB4;  // parent
    char unkB8;  // its matrix is up to date
    char unkB9;  // used
    char unkBA;  // used by name
    char unkBB;  // its scale changed
    char unkBC;  // its matrix is set from outside
};

// An attachment point's state
struct Struct_800F4A60 {
    Struct_800F4A60();  // game/unk_800F0768.cpp
    void fn_800F08D4(Class_80039DD0& box, Mat& m) const;  // its box and matrix

    const Struct_8016CA48* unk0;
    Struct_8016CC7C unk4;  // its pose (the alpha bone's value at 0x2C)
};

// A track's joint (or attachment point) and its key hint
struct Struct_800F1768 {
    Struct_800F1768() : unk0(-1), unk2(0) {}  // no joint

    short unk0;
    unsigned short unk2;
};

// An animation channel
struct Struct_800F0768_Channel {
    const Struct_8016CA48_Anim* unk0;
    unsigned long unk4;  // flags: 2 loops, 0x10 moved, 0x20 marker, 0x40 marker passed, 0x2000 fading in, 0x4000 out
    unsigned long unk8;  // the frame it was updated
    float unkC;   // time
    float unk10;  // how far it moved back
    float unk14;  // weight
    float unk18;  // target weight
    float unk1C;  // speed
    float unk20;  // marker
    std::vector<Struct_800F1768> unk24;  // per joint track
    std::vector<Struct_800F1768> unk34;  // per attachment point track
};

// A character's animation player
class Class_800F0F28 {
public:
    Class_800F0F28(void* model, Class_80192DE8* mgr);  // fn_800F0A04
    ~Class_800F0F28();  // fn_800F3FA4
    int fn_800F0768(const char* name);  // a joint (0x4000) or attachment point (0x8000) by name
    Vec fn_800F0F28(float t, const char* bone, int anim);  // a point's position at a time
    Vec fn_800F0FEC(float t, const Struct_800F4A60* a, int anim);
    void fn_800F109C(float t, Vec* move, Quat* turn, int a);  // its root motion
    void fn_800F13A0(int anim, int mode);  // plays an animation
    void fn_800F1768(Struct_800F0768_Channel* c);  // maps its tracks
    Vec fn_800F1A54(const Struct_800F4A60* a);  // an attachment point's position
    void fn_800F1B94(Struct_800F0768_Channel* c);  // updates a channel's time
    void fn_800F1D78();  // the joints the detail level uses
    void fn_800F1EB0();  // the rest pose
    void fn_800F1F80(float t, const Mat& m);  // poses it
    void fn_800F28D4();  // the joints' matrices
    void fn_800F2A58();  // poses the attachment points
    void fn_800F2F94(Class_80133938* r, int a, int b, float alpha, float lod);  // draws it
    void fn_800F32A0(float alpha, Class_80133938* r, const Struct_800F32A0_Lod* lod, int a, int b);
    void fn_800F36FC(Class_80133938* r, float alpha, const Struct_800F32A0_Lod* lod, int a, int b);
    int fn_800F3BB4(const Mat& m, float scale, const void* box, const Mat* mats, void* out);  // swept test
    void fn_800F3E54(float scale, Class_80039DD0& out);  // its bounds
    void fn_800F40F0(int bone, Struct_800FDADC* out);  // a bone
    Struct_800F4A60* fn_800F4A60(const char* bone);
    Struct_800F5360* fn_800F4AFC(const char* bone);
    void fn_800F4CA0(float t, const char* name, int anim, float* out, unsigned long lo, unsigned long hi);  // a point's channels
    void fn_800F4DA4(float t, const Struct_800F4A60* a, int anim, float* out, unsigned long lo, unsigned long hi);
    void fn_800F4E98(float speed);
    float fn_800F4EC4();
    void fn_800F4ED8(float t, int a);
    unsigned long fn_800F4F2C();  // flags
    void fn_800F4F40(float t);
    float fn_800F4F54();          // time
    float fn_800F4F68();
    void fn_800F4F7C(float t);    // a marker
    float fn_800F4FBC();          // time through the animation, 0 to 1
    float fn_800F4FF4();          // length
    int fn_800F5020(const char* name);  // a joint's index
    int fn_800F50DC(const char* name);  // an attachment point's index
    void fn_800F51A0(float s, int joint);  // scales a joint's rest pose
    void fn_800F51C0(const char* name, int on);  // hides a joint
    Vec fn_800F52B8(const char* bone);  // an attachment point's position
    int fn_800F5360();  // the number of joints
    int fn_800F536C();  // the number of attachment points
    int fn_800F5378();  // its number of detail levels
    void fn_800F5384();
    void fn_800F53CC(int i, void* a);  // a mesh's material description
    void fn_800F53DC();
    void* fn_800F5468(int i);  // a mesh's material description in use

    Mat unk0;  // where it is
    Struct_8016C984* unk40;  // its skeleton
    Class_80192DE8* unk44;   // its scheduler
    Struct_800F5360* unk48;  // the joints
    Struct_800F4A60* unk4C;  // the attachment points
    int unk50;    // the current channel
    float unk54;  // blend time
    int unk58;    // detail level
    Vec4 unk5C;  // colours
    Vec4 unk6C;
    unsigned long unk7C;  // the frame it was posed
    unsigned long unk80;  // the frame its attachment points were posed
    Struct_800F0768_Channel unk84[4];
    Class_801049C8* unk194;  // a material per mesh
    std::vector<Struct_801049C8_Def*> unk198;  // their descriptions, if set
    int* unk1A8;  // the mirrored joints
    int unk1AC;
    union {
        unsigned long unk1B0;  // flags (sign: mirrored, 0x40000000: faded)
        struct {
            unsigned long b31 : 1;  // mirrored
            unsigned long : 31;
        } unk1B0_f;
    };
};

#endif

#ifndef JACKMAIN_UNK_800D63C0_H
#define JACKMAIN_UNK_800D63C0_H
// A help text overlay (jackmain/unk_800D63C0.cpp): an entry of the Lua table "helptext.english"
// with pages of teletyped text (with tags: <page>, <pause n>, <br>, <settab n>, <tab>, <font name>,
// <color name>, <rate n>, <icon name>), a sequence of images and audio clips. Made by the
// overlays of jackmain/unk_800D46E4.h. All names are placeholders (see CLAUDE.md).
#include <string>
#include <vector>
#include "elem/bent/unk_80194800.h"
#include "jackmain/unk_80078F5C.h"

class Class_800FFE88;
struct Struct_801500D4_Data;
class Class_801452A8;

// Colors are Vec4s (red, green, blue, alpha): its copy constructor copies them as floats
typedef Vec4 Struct_800D63C0_Color;

// A run of text in one font and color
struct Struct_800D63C0_Line {
    std::string unk0;
    Class_800FFE88* unk10;  // font
    Struct_800D63C0_Color unk14;
    float unk24;  // characters per second (0: all at once)
    int unk28;  // where it starts (from the left of the text box)
    int unk2C;  // line breaks after it
    float unk30;  // the pause before it (seconds)
    int unk34;  // the characters shown
    int unk38;  // the tallest icon on its line
};

struct Struct_800D63C0_Icon {
    void* unk0;  // texture
    float unk4;  // x
    float unk8;  // y
    float unkC;  // width
    float unk10;  // height
    int unk14;  // the frame it appears in
};

struct Struct_800D63C0_Page {
    std::vector<Struct_800D63C0_Line> unk0;
    std::vector<Struct_800D63C0_Icon> unk10;
    int unk20;  // the frames its text takes
    int unk24;  // and with the end of page pause
};

class Class_800D63C0 {
public:
    Class_800D63C0();
    ~Class_800D63C0();
    void fn_800D6558();  // stops it
    void fn_800D6688(const char* image, class Class_800FBE84& t);  // loads the images
    void fn_800D6A98(std::string& text, Class_800FBE84& t, const char* name);  // the text and its pages
    void fn_800D7104(const char* audio, Class_800FBE84& t, const char* name);  // loads the audio
    int fn_800D7608(const char* name);  // loads it; zero: failed
    int fn_800D7CF0();  // the next audio clip; nonzero: there is none
    void fn_800D7E08();  // types the current page
    int fn_800D7FE8();  // update; returns whether it blocks
    void fn_800D838C();  // draws it
    void fn_800D879C(std::string& text);  // adds a page
    int fn_800DFB54();  // the next page; nonzero: there is none
    int fn_800DFBA0();  // the next image; nonzero: there is none

    int unk0;
    int unk4;  // canDisable
    int unk8;  // blocking
    int unkC;  // hideGui
    int unk10;  // the frame
    int unk14;  // allowClickThrough
    const char* unk18;  // its name
    int unk1C;  // sequenceStart
    int unk20;  // sequenceLength (-1: all)
    int unk24;  // how far it is in the sequence
    int unk28;  // done
    int unk2C;  // A ended it (B: 0); the done callback's argument
    std::vector<void*> unk30;  // images
    void** unk40;  // the current one
    Struct_80078F5C unk44;  // its rectangle: corner
    Struct_80078F5C unk4C;  // and size
    int unk54;  // streamingAudio
    std::vector<const Struct_801500D4_Data*> unk58;  // audio clips
    const Struct_801500D4_Data** unk68;  // the current one
    Class_801452A8* unk6C;  // playing
    int unk70;  // it is playing
    float unk74;  // the text box: left
    float unk78;  // top
    float unk7C;  // right
    float unk80;  // bottom
    Class_800FFE88* unk84;  // font
    Struct_800D63C0_Color unk88;  // color
    float unk98;  // teletypeRate
    int unk9C;  // tabStop
    int unkA0;  // frames it holds
    float unkA4;  // endOfPagePause
    std::vector<Struct_800D63C0_Page> unkA8;  // pages
    Struct_800D63C0_Page* unkB8;  // the current one
    int unkBC;  // it has a callback (B ends it too)
};

#endif

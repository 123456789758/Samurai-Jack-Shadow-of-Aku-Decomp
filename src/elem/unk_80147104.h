#ifndef ELEM_UNK_80147104_H
#define ELEM_UNK_80147104_H
// What the "Super-Deluxe Character Preview Tool" (elem/unk_80147104.cpp) works on. The names are
// made up.
#include <map>
#include <set>
#include "elem/unk_8008D2AC.h"

class AnimatedModel;  // an animated model (elem/mud/unk_8012E958.cpp)

typedef void (*PreviewCallback)(void* data);

struct ModelName {
    /* 0x00 */ char mText[0x40];
};

struct PointName {
    /* 0x00 */ char mText[0x40];
};

// The two maps have no constructors of their own: their synthesized ones are out of line
// 0x80148264: the synthesized constructor
class ModelNameMap : public std::map<int, ModelName> {
};

// 0x801482CC: the synthesized constructor
class PointNameMap : public std::map<int, PointName> {
};

struct CharacterPreview {
    CharacterPreview(AnimatedModel* model);

    /* 0x00 */ AnimatedModel* mModel;
    /* 0x04 */ PreviewCallback mOnChange;  // called when something changed
    /* 0x08 */ void* mChangeData;
    /* 0x0C */ ModelNameMap mModelNames;  // by id
    /* 0x1C */ PointNameMap mPointNames;  // the attachment points
    /* 0x2C */ int mAttachModel;  // the attachment target's model, or -1
    /* 0x30 */ FixedString<0x40> mAttachPoint;  // and its attachment point
    /* 0x70 */ std::set<int> mTargetChannels;  // the animation channels that are targets
};

#endif

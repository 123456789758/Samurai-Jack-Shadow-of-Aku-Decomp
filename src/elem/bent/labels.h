#ifndef ELEM_BENT_LABELS_H
#define ELEM_BENT_LABELS_H
// The file name is made up (the original's isn't known).
// Debug labels: text at 3D positions (elem/bent/labels.cpp).
#include <vector>
#include "elem/bent/vecmath.h"
#include "elem/bent/scratch.h"

class LabelColor {
public:
    LabelColor(float red, float green, float blue, float alpha)
    {
        mRed = red;
        mGreen = green;
        mBlue = blue;
        mAlpha = alpha;
    }
    LabelColor(const LabelColor& other)
    {
        mRed = other.mRed;
        mGreen = other.mGreen;
        mBlue = other.mBlue;
        mAlpha = other.mAlpha;
    }

    /* 0x00 */ float mRed;
    /* 0x04 */ float mGreen;
    /* 0x08 */ float mBlue;
    /* 0x0C */ float mAlpha;
};

class LabelText {
public:
    LabelText(const char* text)
    {
        if (text) {
            strlcpy(mText, text, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }
    LabelText(const LabelText& other)
    {
        if (other.mText) {
            strlcpy(mText, other.mText, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }

    ~LabelText() {}

    /* 0x00 */ char mText[80];
};

class Label {
public:
    Label(Vec position, LabelColor color, const char* text)
        : mPosition(position), mColor(color), mText(text)
    {
    }

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ LabelColor mColor;
    /* 0x1C */ LabelText mText;
};

void addLabel(std::vector<Label>& list, const Vec& position, const char* text, const LabelColor& color,
              const Mat& transform);
std::vector<Label>& getLabels();

#endif

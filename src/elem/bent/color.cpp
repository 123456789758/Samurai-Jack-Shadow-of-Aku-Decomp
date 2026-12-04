#line 2 "c:/ad/jack/src/elem/bent/color.cpp"
// The file name is made up (the original's isn't known).
// Float and byte RGBA colors, conversions between them, and the named color constants (white,
// black, red, green, blue, cyan, magenta, yellow, orange, dark and light gray) in both forms.
#include <new>

class Color8;

// Declared before the class is complete, so they don't get small-data (r13) addressing even
// though they end up in .sbss
extern const Color8 g_white;
extern const Color8 g_black;
extern const Color8 g_red;
extern const Color8 g_green;
extern const Color8 g_blue;
extern const Color8 g_cyan;
extern const Color8 g_magenta;
extern const Color8 g_yellow;
extern const Color8 g_orange;
extern const Color8 g_darkGray;
extern const Color8 g_lightGray;

static inline float clampValue(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

class ColorF {
public:
    ColorF(float red, float green, float blue, float alpha)
    {
        mRed = red;
        mGreen = green;
        mBlue = blue;
        mAlpha = alpha;
    }
    ColorF(const Color8& color);
    void clamp();  // to [0, 1]

    /* 0x00 */ float mRed;
    /* 0x04 */ float mGreen;
    /* 0x08 */ float mBlue;
    /* 0x0C */ float mAlpha;
};

class Color8 {
public:
    Color8(int red, int green, int blue, int alpha)
    {
        mRed = red;
        mGreen = green;
        mBlue = blue;
        mAlpha = alpha;
    }
    Color8(const ColorF& color);

    /* 0x00 */ unsigned char mRed;
    /* 0x01 */ unsigned char mGreen;
    /* 0x02 */ unsigned char mBlue;
    /* 0x03 */ unsigned char mAlpha;
};

extern const ColorF g_whiteF;
extern const ColorF g_blackF;
extern const ColorF g_redF;
extern const ColorF g_greenF;
extern const ColorF g_blueF;
extern const ColorF g_cyanF;
extern const ColorF g_magentaF;
extern const ColorF g_yellowF;
extern const ColorF g_orangeF;
extern const ColorF g_darkGrayF;
extern const ColorF g_lightGrayF;

// 0x8018246C
void ColorF::clamp()
{
    mRed = clampValue(mRed, 0.0f, 1.0f);
    mGreen = clampValue(mGreen, 0.0f, 1.0f);
    mBlue = clampValue(mBlue, 0.0f, 1.0f);
    mAlpha = clampValue(mAlpha, 0.0f, 1.0f);
}

// 0x80182548
Color8::Color8(const ColorF& color)
{
    mRed = (int)clampValue(color.mRed * 255.0f, 0.0f, 255.0f);
    mGreen = (int)clampValue(color.mGreen * 255.0f, 0.0f, 255.0f);
    mBlue = (int)clampValue(color.mBlue * 255.0f, 0.0f, 255.0f);
    mAlpha = (int)clampValue(color.mAlpha * 255.0f, 0.0f, 255.0f);
}

const ColorF g_whiteF(1.0f, 1.0f, 1.0f, 1.0f);
const ColorF g_blackF(0.0f, 0.0f, 0.0f, 1.0f);
const ColorF g_redF(1.0f, 0.0f, 0.0f, 1.0f);
const ColorF g_greenF(0.0f, 1.0f, 0.0f, 1.0f);
const ColorF g_blueF(0.0f, 0.0f, 1.0f, 1.0f);
const ColorF g_cyanF(0.0f, 1.0f, 1.0f, 1.0f);
const ColorF g_magentaF(1.0f, 0.0f, 1.0f, 1.0f);
const ColorF g_yellowF(1.0f, 1.0f, 0.0f, 1.0f);
const ColorF g_orangeF(1.0f, 0.5f, 0.0f, 1.0f);
const ColorF g_darkGrayF(0.3f, 0.3f, 0.3f, 1.0f);
const ColorF g_lightGrayF(0.7f, 0.7f, 0.7f, 1.0f);

const Color8 g_white(255, 255, 255, 255);
const Color8 g_black(0, 0, 0, 255);
const Color8 g_red(255, 0, 0, 255);
const Color8 g_green(0, 255, 0, 255);
const Color8 g_blue(0, 0, 255, 255);
const Color8 g_cyan(0, 255, 255, 255);
const Color8 g_magenta(255, 0, 255, 255);
const Color8 g_yellow(255, 255, 0, 255);
const Color8 g_orange(255, 128, 0, 255);
const Color8 g_darkGray(77, 77, 77, 255);
const Color8 g_lightGray(179, 179, 179, 255);

// 0x80182914
ColorF::ColorF(const Color8& color)
{
    float red = color.mRed * (1.0f / 255.0f);
    float green = color.mGreen * (1.0f / 255.0f);
    float blue = color.mBlue * (1.0f / 255.0f);
    float alpha = color.mAlpha * (1.0f / 255.0f);
    mRed = red;
    mGreen = green;
    mBlue = blue;
    mAlpha = alpha;
}

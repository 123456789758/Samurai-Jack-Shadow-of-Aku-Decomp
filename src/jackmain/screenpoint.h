#ifndef JACKMAIN_SCREENPOINT_H
#define JACKMAIN_SCREENPOINT_H
// The file name is made up (the original's isn't known).
// A point on the screen, as the text template drawText (first copies in jackmain/frontend.cpp)
// takes and returns it. The names are made up, and the unmatched functions keep their address
// names.

struct ScreenPoint {
    ScreenPoint() {}
    ScreenPoint(float x, float y) : unk0(x), unk4(y) {}
    // a user-written copy constructor makes it BLKmode: assignments are word copies (as in the
    // original); the original's constructors that take one by reference still copy it as words
    ScreenPoint(const ScreenPoint& o) : unk0(o.unk0), unk4(o.unk4) {}
    ScreenPoint& operator+=(const ScreenPoint& o)
    {
        unk0 += o.unk0;
        unk4 += o.unk4;
        return *this;
    }

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// A screen point moved by another
static inline ScreenPoint operator+(const ScreenPoint& a, const ScreenPoint& b)
{
    return ScreenPoint(a.unk0 + b.unk0, a.unk4 + b.unk4);
}

#endif

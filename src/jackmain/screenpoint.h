#ifndef JACKMAIN_SCREENPOINT_H
#define JACKMAIN_SCREENPOINT_H
// The file name is made up (the original's isn't known).
// A point on the screen, as the text template drawText (first copies in jackmain/frontend.cpp)
// takes and returns it. The names are made up.

struct ScreenPoint {
    ScreenPoint() {}
    ScreenPoint(float posX, float posY) : mX(posX), mY(posY) {}
    // a user-written copy constructor makes it BLKmode: assignments are word copies (as in the
    // original); the original's constructors that take one by reference still copy it as words
    ScreenPoint(const ScreenPoint& other) : mX(other.mX), mY(other.mY) {}
    ScreenPoint& operator+=(const ScreenPoint& other)
    {
        mX += other.mX;
        mY += other.mY;
        return *this;
    }

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
};

// A screen point moved by another
static inline ScreenPoint operator+(const ScreenPoint& left, const ScreenPoint& right)
{
    return ScreenPoint(left.mX + right.mX, left.mY + right.mY);
}

#endif

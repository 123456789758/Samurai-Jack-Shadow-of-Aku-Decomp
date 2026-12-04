#ifndef ELEM_SCREEN_H
#define ELEM_SCREEN_H
// The file name is made up (the original's isn't known).
// Screen-space drawing (elem/screen.cpp). The names are made up.

// Two floats with a user-written copy constructor: callers pass the result's address as an
// ordinary argument (a plain struct would get a crclr), and getScreenSize builds it in place.
// Also used for text sizes.
struct Size2D {
    Size2D() {}
    Size2D(float width, float height) : mWidth(width), mHeight(height) {}
    Size2D(const Size2D& other) : mWidth(other.mWidth), mHeight(other.mHeight) {}

    /* 0x00 */ float mWidth;
    /* 0x04 */ float mHeight;
};

Size2D getScreenSize();  // the viewport's
void fn_8014BA38(unsigned long align, const Size2D& scale);  // sets up 2D drawing (align: 0xF horizontal, 0xF0 vertical)

#endif

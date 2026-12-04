#line 2 "c:/ad/jack/src/elem/bent/strformat.cpp"
// The file name is made up (the original's isn't known).
// printf-style formatting into STLport strings, and case conversion.
#include <new>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <string>

void stringAppendv(std::string& str, const char* fmt, va_list args);

// 0x801920F4
// Replaces str with the formatted text
void stringPrintf(std::string& str, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    str.erase();
    stringAppendv(str, fmt, args);
}

// 0x80192208
// Appends the formatted text to str
void stringAppendf(std::string& str, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    stringAppendv(str, fmt, args);
}

// 0x8019229C
void stringAppendv(std::string& str, const char* fmt, va_list args)
{
    char buf[0x800];
    if (vsnprintf(buf, sizeof(buf), fmt, args) < 0) {
        int size = 0x1000;
        char* heapBuf;
        for (;;) {
            heapBuf = new char[size];
            //! @bug: args was already used by the first vsnprintf (no va_copy)
            if (vsnprintf(heapBuf, size, fmt, args) >= 0) {
                break;
            }
            size += size;
            //! @bug: delete, not delete[]
            delete heapBuf;
        }
        str.append(heapBuf);
        //! @bug: delete, not delete[]
        delete heapBuf;
    } else {
        str.append(buf);
    }
}

// 0x80192C9C
void stringPrintv(std::string& str, const char* fmt, va_list args)
{
    str.erase();
    stringAppendv(str, fmt, args);
}

// 0x80192640
std::string formatString(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    std::string str;
    stringPrintv(str, fmt, args);
    return str;
}

// 0x80192798
std::string formatStringV(const char* fmt, va_list args)
{
    std::string str;
    stringPrintv(str, fmt, args);
    return str;
}

// The extra local keeps toLowerCase/toUpperCase large enough not to be deferred
static inline char lowerChar(char chr)
{
    char result = _tolower(chr);
    return result;
}

static inline char upperChar(char chr)
{
    char result = _toupper(chr);
    return result;
}

// 0x80192888
std::string toLowerCase(const std::string& str)
{
    std::string result(str);
    for (std::string::iterator it = result.begin(); it != result.end(); ++it) {
        *it = lowerChar(*it);
    }
    return result;
}

// 0x80192928
std::string toUpperCase(const std::string& str)
{
    std::string result(str);
    for (std::string::iterator it = result.begin(); it != result.end(); ++it) {
        *it = upperChar(*it);
    }
    return result;
}

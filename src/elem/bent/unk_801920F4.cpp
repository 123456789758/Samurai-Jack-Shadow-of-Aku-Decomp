#line 2 "c:/ad/jack/src/elem/bent/unk_801920F4.cpp"
// printf-style formatting into STLport strings, and case conversion. All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <string>

extern "C" int fn_801B8818(char* buf, unsigned long size, const char* fmt, va_list args);  // vsnprintf

void fn_8019229C(std::string& s, const char* fmt, va_list args);

// Replaces s with the formatted text
void fn_801920F4(std::string& s, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    s.erase();
    fn_8019229C(s, fmt, args);
}

// Appends the formatted text to s
void fn_80192208(std::string& s, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fn_8019229C(s, fmt, args);
}

void fn_8019229C(std::string& s, const char* fmt, va_list args)
{
    char buf[0x800];
    if (fn_801B8818(buf, sizeof(buf), fmt, args) < 0) {
        int size = 0x1000;
        char* p;
        for (;;) {
            p = new char[size];
            if (fn_801B8818(p, size, fmt, args) >= 0) {
                break;
            }
            size += size;
            delete p;
        }
        s.append(p);
        delete p;
    } else {
        s.append(buf);
    }
}

void fn_80192C9C(std::string& s, const char* fmt, va_list args)
{
    s.erase();
    fn_8019229C(s, fmt, args);
}

std::string fn_80192640(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    std::string s;
    fn_80192C9C(s, fmt, args);
    return s;
}

std::string fn_80192798(const char* fmt, va_list args)
{
    std::string s;
    fn_80192C9C(s, fmt, args);
    return s;
}

// The extra local keeps fn_80192888/fn_80192928 large enough not to be deferred
static inline char fn_80192888_inline(char c)
{
    char r = _tolower(c);
    return r;
}

static inline char fn_80192928_inline(char c)
{
    char r = _toupper(c);
    return r;
}

// Lower case copy
std::string fn_80192888(const std::string& s)
{
    std::string r(s);
    for (std::string::iterator it = r.begin(); it != r.end(); ++it) {
        *it = fn_80192888_inline(*it);
    }
    return r;
}

// Upper case copy
std::string fn_80192928(const std::string& s)
{
    std::string r(s);
    for (std::string::iterator it = r.begin(); it != r.end(); ++it) {
        *it = fn_80192928_inline(*it);
    }
    return r;
}

#line 2 "c:/ad/jack/src/elem/bent/dosnames.cpp"
// The file name is made up (the original's isn't known).
// Path normalization to 8.3 names.
#include <new>
#include <ctype.h>

// 0x8018D1C4
// Copies src to dst in upper case, cutting each name and extension to 8 characters; path
// separators become sep unless it is 0
void toDosPath(const char* src, char* dst, char sep)
{
    int length = 0;
    char chr;
    while ((chr = *src++) != 0) {
        switch (chr) {
        case '/':
        case '\\':
            if (sep) {
                chr = sep;
            }
        case '.':
            length = -1;
            break;
        default:
            chr = toupper(chr);
            break;
        }
        if (length < 8) {
            *dst++ = chr;
            length++;
        }
    }
    *dst = 0;
}

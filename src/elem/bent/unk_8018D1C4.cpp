#line 2 "c:/ad/jack/src/elem/bent/unk_8018D1C4.cpp"
// Path normalization to 8.3 names. All names are placeholders (see CLAUDE.md).
#include <new>
#include <ctype.h>

// Copies src to dst in upper case, cutting each name and extension to 8 characters; path
// separators become sep unless it is 0
void fn_8018D1C4(const char* src, char* dst, char sep)
{
    int n = 0;
    char c;
    while ((c = *src++) != 0) {
        switch (c) {
        case '/':
        case '\\':
            if (sep) {
                c = sep;
            }
        case '.':
            n = -1;
            break;
        default:
            c = toupper(c);
            break;
        }
        if (n < 8) {
            *dst++ = c;
            n++;
        }
    }
    *dst = 0;
}

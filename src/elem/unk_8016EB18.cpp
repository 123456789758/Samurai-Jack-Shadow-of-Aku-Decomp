#line 2 "c:/ad/jack/src/elem/unk_8016EB18.cpp"
// Animation curves: keys (time, value, tangents) interpolated as Hermite curves (an infinite
// out-tangent makes a step), with what happens before the first key and after the last one
// (constant, linear, cycle, cycle with offset, oscillate); and the index of a resource file. All
// names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include "elem/twig/restype.h"

ELEM_RESTYPE('indx', 4, 8);

struct Struct_8016EB18_Key {
    float unk0;  // time
    float unk4;  // value
    float unk8;  // in-tangent
    float unkC;  // out-tangent
};

// The keys of a curve: their number and where they are (self-relative)
struct Struct_8016EB18_Keys {
    Struct_8016EB18_Key* fn_8016EB18_inline() const { return (Struct_8016EB18_Key*)((char*)&unk4 + unk4); }
    const Struct_8016EB18_Key& operator[](int i) const { return fn_8016EB18_inline()[i]; }

    union {
        int unk0;  // number of keys
        float unk0_f;
    };
    int unk4;
};

struct Struct_8016EB18 {
    ~Struct_8016EB18();

    unsigned char unk0;  // before the first key: 0 constant, 1 linear, 2 cycle, 3 cycle with offset, 4 oscillate
    unsigned char unk1;  // after the last key
    unsigned char unk2;  // static (unk4 is the value)
    unsigned char unk3;
    Struct_8016EB18_Keys unk4;
};

static inline int fn_8016EB18_inline2(float f)  // finite
{
    if ((int)((*(unsigned long*)&f & 0x7F800000) + 0x80800000) >= 0) {
        return 0;
    }
    return 1;
}

// a Hermite curve between two keys
static inline float fn_8016EB18_inline3(const Struct_8016EB18_Keys& k, int i, float t)
{
    if (k[i].unkC > 3.4028235e38f) {
        return k[i].unk4;
    }
    float dt = k[i + 1].unk0 - k[i].unk0;
    const float m0 = dt * k[i].unkC;
    float m1 = k[i + 1].unk8 * dt;
    float s = (t - k[i].unk0) / dt;
    float d = k[i].unk4 - k[i + 1].unk4;
    float m = m0;
    if (fn_8016EB18_inline2(m1)) {
        m = m0 + m1;
    }
    return (((d + d + m) * s + ((d * -3.0f - m) - m0)) * s + m0) * s + k[i].unk4;
}

// the key before t
static inline int fn_8016EB18_inline4(const Struct_8016EB18_Keys& k, int n, float t)
{
    int lo = 0;
    int hi = n - 2;
    for (; lo < hi; ) {
        int mid = (lo + hi + 1) >> 1;
        if (t >= k[mid].unk0) {
            lo = mid;
        } else {
            hi = mid - 1;
        }
    }
    return lo;
}

float fn_8016EB18(float t, const Struct_8016EB18* c, int* hint)
{
    // NON-MATCHING: 130 of 316 instructions differ (ours has 1 more), starting before the call to
    // fmodf.
    if (c->unk2) {
        return c->unk4.unk0_f;
    }
    int n = c->unk4.unk0;
    float t0 = c->unk4[0].unk0;
    float t1 = c->unk4[n - 1].unk0;
    float offset = 0.0f;
    if (t <= t0) {
        switch (c->unk0) {
        case 0:
            return c->unk4[0].unk4;
        case 1:
            return (t - t0) * c->unk4[0].unk8 + c->unk4[0].unk4;
        case 2: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (f < 0.0f) {
                f += r;
            }
            t = f + t0;
            break;
        }
        case 3: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (0.0f > f) {
                f += r;
            }
            float u = f + t0;
            offset = ((t - u) / r) * (c->unk4[n - 1].unk4 - c->unk4[0].unk4);
            t = u;
            break;
        }
        case 4: {
            float r = t1 - t0;
            float r2 = r + r;
            float f = fmodf(t - t0, r2);
            if (f < 0.0f) {
                f += r2;
            }
            if (f == r) {
                return c->unk4[n - 1].unk4;
            }
            if (f < r) {
                t = t0 + f;
            } else {
                t = t0 + r2 - f;
            }
            break;
        }
        default:
            return 0.0f;
        }
    }
    if (t >= t1) {
        switch (c->unk1) {
        case 0:
            return c->unk4[n - 1].unk4;
        case 1: {
            float m = c->unk4[n - 1].unkC;
            if (!fn_8016EB18_inline2(m)) {
                m = 0.0f;
            }
            return (t - t1) * m + c->unk4[n - 1].unk4;
        }
        case 2: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (f < 0.0f) {
                f += r;
            }
            t = f + t0;
            break;
        }
        case 3: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (f < 0.0f) {
                f += r;
            }
            float u = f + t0;
            offset = (t - u) / r * (c->unk4[n - 1].unk4 - c->unk4[0].unk4);
            t = u;
            break;
        }
        case 4: {
            float r = t1 - t0;
            float r2 = r + r;
            float f = fmodf(t - t0, r2);
            if (f < 0.0f) {
                f += r2;
            }
            if (r == f) {
                return c->unk4[n - 1].unk4;
            }
            if (r > f) {
                t = t0 + f;
            } else {
                t = t0 + r2 - f;
            }
            break;
        }
        default:
            return 0.0f;
        }
    }
    int i = *hint;
    if (i < 0 || i + 1 >= n || t < c->unk4[i].unk0 || t >= c->unk4[i + 1].unk0) {
        if (i + 2 >= n || t < c->unk4[i + 1].unk0 || t >= c->unk4[i + 2].unk0) {
            i = fn_8016EB18_inline4(c->unk4, n, t);
        } else {
            i++;
        }
        *hint = i;
    }
    return fn_8016EB18_inline3(c->unk4, i, t) + offset;
}

float fn_8016F004(float t, const Struct_8016EB18* c, int* hint)
{
    // NON-MATCHING: 38 of 106 instructions differ (ours has 1 more).
    int n = c->unk4.unk0;
    if (t == c->unk4[n - 1].unk0) {
        return c->unk4[n - 1].unk4;
    }
    int i = *hint;
    if (t >= c->unk4[i + 1].unk0 || t < c->unk4[i].unk0) {
        if ((i + 2) == n || t < c->unk4[i + 1].unk0 || t >= c->unk4[i + 2].unk0) {
            i = fn_8016EB18_inline4(c->unk4, n, t);
        } else {
            i++;
        }
        *hint = i;
    }
    return fn_8016EB18_inline3(c->unk4, i, t);
}

float fn_8016F1A8(float t, const Struct_8016EB18* c)
{
    // NON-MATCHING: 34 of 81 instructions differ.
    if (c->unk2) {
        return c->unk4.unk0_f;
    }
    int n = c->unk4.unk0;
    if (t == c->unk4[n - 1].unk0) {
        return c->unk4[n - 1].unk4;
    }
    int i = fn_8016EB18_inline4(c->unk4, n, t);
    return fn_8016EB18_inline3(c->unk4, i, t);
}

Struct_8016EB18* fn_8016F2EC(const Struct_8016EB18* src)
{
    Struct_8016EB18* c = new Struct_8016EB18;
    if (!c) {
        return 0;
    }
    const Struct_8016EB18_Keys* sk = &src->unk4;
    Struct_8016EB18_Key* keys = new Struct_8016EB18_Key[sk->unk0];
    if (!keys) {
        delete c;
        return 0;
    }
    *c = *src;
    memcpy(keys, sk->fn_8016EB18_inline(), sk->unk0 * sizeof(Struct_8016EB18_Key));
    __typeof__(c->unk4)& r_unk4 = c->unk4;
    r_unk4.unk4 = (char*)keys - (char*)&r_unk4.unk4;
    return c;
}

Struct_8016EB18::~Struct_8016EB18()
{
    if (unk4.fn_8016EB18_inline()) {
        delete[] unk4.fn_8016EB18_inline();
    }
}

// The index of a resource file: entries sorted by name
// An index entry: its name (self-relative) and what it names
struct Struct_8016F43C_Entry {
    const char* fn_8016F43C_inline() const { return (const char*)&unk0 + unk0; }  // the name

    int unk0;
    char unk4[0x8];
};

struct Struct_8016F43C {
    const Struct_8016F43C_Entry* fn_8016F43C_inline() const { return (const Struct_8016F43C_Entry*)((const char*)&unk4 + unk4); }
    const Struct_8016F43C_Entry& operator[](int i) const { return fn_8016F43C_inline()[i]; }

    int unk0;  // number of entries
    int unk4;  // the entries (self-relative)
};

void* fn_8016F43C(const Struct_8016F43C* d, const char* name)
{
    int lo = 0;
    int hi = d->unk0;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        int r = strcmp(name, (*d)[mid].fn_8016F43C_inline());
        if (r == 0) {
            return (void*)&(*d)[mid];
        }
        if (r > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return 0;
}

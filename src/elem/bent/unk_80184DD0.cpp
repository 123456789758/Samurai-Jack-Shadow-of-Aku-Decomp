#line 2 "c:/ad/jack/src/elem/bent/unk_80184DD0.cpp"
// The task scheduler's nodes and scheduler objects, Euler angles (rotation orders, conversions to
// and from matrices and quaternions) and the operators of a float expression network. First
// drafts. All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include <string.h>

#include "elem/bent/unk_801844C4.h"
#include "elem/bent/unk_80194800.h"

// Makes a node of s's list
static inline Class_801844C4_Node* fn_80184DD0_inline(Class_801844C4* s)
{
    Class_801844C4_Node* const n = new Class_801844C4_Node(s);
    fn_801821CC(s, n);
    return n;
}

// Placement new without a throw() specification, so without the null test
inline void* operator new(size_t, Class_801844C4_Node* p)
{
    return p;
}

// Constructs a node in place and puts it in its scheduler's list
Class_801844C4_Node* fn_80184DD0(Class_801844C4_Node* n, Class_801844C4* owner)
{
    new (n) Class_801844C4_Node(owner);
    fn_801821CC(owner, n);
    return n;
}

// The node's destructor out of line
void fn_80184E28(Class_801844C4_Node* n, unsigned int flags)
{
    n->~Class_801844C4_Node();
    if (flags & 1) {
        ::operator delete(n);
    }
}

void fn_80184EB4(Class_801844C4_Node* n, Class_80184D48* chain)
{
    n->fn_801844C4_inline(chain);
}

void fn_80184EF4(Class_801844C4_Node* n)
{
    if (n->unkC != 0) {
        n->unkC->fn_80184D14();
    }
}

void fn_80184F34(Class_801844C4_Node* n)
{
    if (n->unkC != 0) {
        n->unkC->fn_80184D18();
    }
}

extern "C" int fn_80184F74(Class_801844C4_Node* node, int msg)
{
    return node->fn_801844C4_inline2(msg);
}

// The scheduler's constructor
Class_801844C4::Class_801844C4()
{
    unk8 = 0;
}

// The scheduler's destructor
Class_801844C4::~Class_801844C4()
{
    unk8 = 0;
    fn_801847B0();
}

// Puts a chain in front of the current node's
void fn_80185080(Class_801844C4* s, Class_80184D48* chain)
{
    s->unk8->fn_801844C4_inline(chain);
}

// Gives a chain a node of its own
Class_801844C4_Node* fn_801850C4(Class_801844C4* s, Class_80184D48* chain)
{
    Class_801844C4_Node* n = fn_80184DD0_inline(s);
    n->fn_801844C4_inline(chain);
    return n;
}

// Moves the tasks before task to a node of their own
Class_801844C4_Node* Class_801844C4::fn_80185164(Class_80184D48* task)
{
    if (task == 0) {
        return 0;
    }
    Class_80184D48* first = task->unk4->unkC;
    Class_80184D48* prev = first;
    if (task == first) {
        return 0;
    }
    while (prev->unk0 != task) {
        prev = prev->unk0;
    }
    unk8->unkC = task;
    prev->unk0 = 0;
    Class_801844C4_Node* n = fn_80184DD0_inline(this);
    n->fn_801844C4_inline(first);
    return n;
}

// Gives a scheduler a current node while it lives, if it has none
class Class_8018525C {
public:
    Class_8018525C(Class_801844C4* s);
    ~Class_8018525C();

    Class_801844C4* unk0;
    Class_801844C4_Node* unk4;  // the node it made
};

Class_8018525C::Class_8018525C(Class_801844C4* s) : unk0(s), unk4(0)
{
    if (s->unk8 == 0) {
        Class_801844C4_Node* n = fn_80184DD0_inline(s);
        s->unk8 = n;
        unk4 = n;
    }
}

Class_8018525C::~Class_8018525C()
{
    if (unk4 != 0) {
        unk0->unk8 = 0;
        Class_801844C4_Node* n = unk4;
        if (n->unkC == 0) {
            delete n;
        }
    }
}

// Rotation orders: the axes in the order they are applied
static const int lbl_8024362C[6][3] = {
    {0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}, {1, 0, 2}, {0, 2, 1},
};

// Parity of each order
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const signed char lbl_803C2CE4[6] = {1, 1, 1, -1, -1, -1};
extern const int lbl_803C2CEC = 0;  // unreferenced

// Wraps an angle into [lo, hi)
static inline float fn_80185370_inline(float a, float lo, float hi)
{
    float r = fmodf(a - lo, hi - lo);
    if (0.0f > r) {
        r += hi - lo;
    }
    return r + lo;
}

static inline float fn_80185370_inline2(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// The other Euler angles giving the same rotation
Vec fn_80185370(const Vec& e, int order)
{
    // NON-MATCHING: register allocation (the original keeps z and y in f30/f31 and the bounds in f28/f29)
    const int* o = lbl_8024362C[order];
    float r[3];
    float x = e[o[0]] + 3.1415927f;
    float z = e[o[2]] + 3.1415927f;
    float y = 3.1415927f - e[o[1]];
    r[o[0]] = fn_80185370_inline(x, -3.1415927f, 3.1415927f);
    r[o[1]] = fn_80185370_inline(y, -3.1415927f, 3.1415927f);
    r[o[2]] = fn_80185370_inline(z, -3.1415927f, 3.1415927f);
    return Vec(*(const Vec*)r);
}

// whether two angles are within tol
static inline int fn_801854B4_inline(float a, float b, float tol)
{
    return fn_80194800_inline5(a - b) <= tol;
}

// Whether two sets of Euler angles give the same rotation
int fn_801854B4(const Vec& a, const Vec& b, int order, float tol)
{
    // NON-MATCHING: the original copies each of the six wrapped angles into a second register
    // (six more saved FPRs) and has 0x30 more bytes of frame (six 8-byte inline frames?)
    const int* o = lbl_8024362C[order];
    const float* pa = &a.unk0;
    const float* pb = &b.unk0;
    float a0 = fn_80185370_inline(pa[o[0]], -3.1415927f, 3.1415927f);
    float a1 = fn_80185370_inline(pa[o[1]], -3.1415927f, 3.1415927f);
    float a2 = fn_80185370_inline(pa[o[2]], -3.1415927f, 3.1415927f);
    float b0 = fn_80185370_inline(pb[o[0]], -3.1415927f, 3.1415927f);
    float b1 = fn_80185370_inline(pb[o[1]], -3.1415927f, 3.1415927f);
    float b2 = fn_80185370_inline(pb[o[2]], -3.1415927f, 3.1415927f);
    float g = (float)lbl_803C2CE4[order] * 3.1415927f * 0.5f;
    if (fn_801854B4_inline(a1, -g, tol) && fn_801854B4_inline(b1, -g, tol)) {
        return fn_80194800_inline5(fn_80185370_inline((a0 + a2) - (b0 + b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (fn_801854B4_inline(a1, g, tol) && fn_801854B4_inline(b1, g, tol)) {
        return fn_80194800_inline5(fn_80185370_inline((a0 - a2) - (b0 - b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (fn_80194800_inline5(a1) > 1.5707964f) {
        // the wrapped angles are dropped (only fmodf's calls remain in the game's code)
        a2 += 3.1415927f;
        fn_80185370_inline(a2, -3.1415927f, 3.1415927f);
        a1 = 3.1415927f - a1;
        fn_80185370_inline(a1, -3.1415927f, 3.1415927f);
        a0 += 3.1415927f;
        fn_80185370_inline(a0, -3.1415927f, 3.1415927f);
    }
    if (fn_80194800_inline5(b1) > 1.5707964f) {
        // the wrapped angles are dropped (only fmodf's calls remain in the game's code)
        b2 += 3.1415927f;
        fn_80185370_inline(b2, -3.1415927f, 3.1415927f);
        b1 = 3.1415927f - b1;
        fn_80185370_inline(b1, -3.1415927f, 3.1415927f);
        b0 += 3.1415927f;
        fn_80185370_inline(b0, -3.1415927f, 3.1415927f);
    }
    return fn_801854B4_inline(a2, b2, tol) && fn_801854B4_inline(a0, b0, tol) && fn_801854B4_inline(a1, b1, tol);
}

// The set of Euler angles for e closest to ref, each within pi of it. NON-MATCHING: a float test
// the original has in the bso form (cror + bso; unsolved, see CLAUDE.md); 78 of 126 instructions
// differ (ours has 4 fewer), starting before the call to fn_80185370.
Vec fn_801858FC(const Vec& ref, const Vec& e, int order)
{
    Vec alt = fn_80185370(e, order);
    int i;
    float d0 = 0.0f;
    for (i = 0; i < 3; i++) {
        float d = fn_80194800_inline5(fn_80185370_inline(e[i] - ref[i], -3.1415927f, 3.1415927f));
        if (d0 < d) {
            d0 = d;
        }
    }
    float d1 = 0.0f;
    for (i = 0; i < 3; i++) {
        float d = fn_80194800_inline5(fn_80185370_inline(alt[i] - ref[i], -3.1415927f, 3.1415927f));
        if (d1 < d) {
            d1 = d;
        }
    }
    if (d0 < d1) {
        alt = e;
    }
    Vec r = alt;
    for (i = 0; i < 3; i++) {
        r[i] = fn_80185370_inline(r[i], ref[i] - 3.1415927f, ref[i] + 3.1415927f);
    }
    return r;
}

// A matrix element by row and column
static inline float& fn_80185AF4_inline(Mat& m, int r, int c)
{
    return m.unk0[r][c];
}

// The rotation part of a matrix from Euler angles
void fn_80185AF4(const Vec& e, int order, Mat& m)
{
    int i = lbl_8024362C[order][0];
    int j = lbl_8024362C[order][1];
    int k = lbl_8024362C[order][2];
    float s = lbl_803C2CE4[order];
    float ci = cosf(e[i]);
    float si = s * sinf(e[i]);
    float cj = cosf(e[j]);
    float sj = s * sinf(e[j]);
    float ck = cosf(e[k]);
    float sk = s * sinf(e[k]);
    fn_80185AF4_inline(m, i, i) = cj * ck;
    fn_80185AF4_inline(m, i, j) = cj * sk;
    fn_80185AF4_inline(m, i, k) = -sj;
    fn_80185AF4_inline(m, j, i) = -ci * sk + si * sj * ck;
    fn_80185AF4_inline(m, j, j) = ci * ck + si * sj * sk;
    fn_80185AF4_inline(m, j, k) = si * cj;
    fn_80185AF4_inline(m, k, i) = si * sk + ci * sj * ck;
    fn_80185AF4_inline(m, k, j) = -si * ck + ci * sj * sk;
    fn_80185AF4_inline(m, k, k) = ci * cj;
}

// The same, and the transpose into m[1]
void fn_80185C74(const Vec& e, int order, Mat* m)
{
    int i = lbl_8024362C[order][0];
    int j = lbl_8024362C[order][1];
    int k = lbl_8024362C[order][2];
    float s = lbl_803C2CE4[order];
    float ci = cosf(e[i]);
    float si = s * sinf(e[i]);
    float cj = cosf(e[j]);
    float sj = s * sinf(e[j]);
    float ck = cosf(e[k]);
    float sk = s * sinf(e[k]);
    fn_80185AF4_inline(m[0], i, i) = cj * ck;
    fn_80185AF4_inline(m[0], i, j) = cj * sk;
    fn_80185AF4_inline(m[0], i, k) = -sj;
    float ji = -ci * sk + si * sj * ck;
    fn_80185AF4_inline(m[0], j, i) = ji;
    float jj = ci * ck + si * sj * sk;
    fn_80185AF4_inline(m[0], j, j) = jj;
    fn_80185AF4_inline(m[0], j, k) = si * cj;
    float ki = si * sk + ci * sj * ck;
    fn_80185AF4_inline(m[0], k, i) = ki;
    float kj = -si * ck + ci * sj * sk;
    fn_80185AF4_inline(m[0], k, j) = kj;
    fn_80185AF4_inline(m[0], k, k) = ci * cj;
    fn_80185AF4_inline(m[1], i, i) = cj * ck;
    fn_80185AF4_inline(m[1], j, i) = cj * sk;
    fn_80185AF4_inline(m[1], k, i) = -sj;
    fn_80185AF4_inline(m[1], i, j) = ji;
    fn_80185AF4_inline(m[1], j, j) = jj;
    fn_80185AF4_inline(m[1], k, j) = si * cj;
    fn_80185AF4_inline(m[1], i, k) = ki;
    fn_80185AF4_inline(m[1], j, k) = kj;
    fn_80185AF4_inline(m[1], k, k) = ci * cj;
}

// Rotation matrix from Euler angles
void fn_80185E28(const Vec& e, int order, Mat& m)
{
    fn_80185AF4(e, order, m);
    m.unk0[0][3] = 0.0f;
    m.unk0[1][3] = 0.0f;
    m.unk0[2][3] = 0.0f;
    m.unk0[3][0] = 0.0f;
    m.unk0[3][1] = 0.0f;
    m.unk0[3][2] = 0.0f;
    m.unk0[3][3] = 1.0f;
}

// Rotation matrix and its inverse from Euler angles
void fn_80185E80(const Vec& e, int order, Mat* m)
{
    fn_80185C74(e, order, m);
    m[0].unk0[0][3] = 0.0f;
    m[0].unk0[1][3] = 0.0f;
    m[0].unk0[2][3] = 0.0f;
    m[0].unk0[3][0] = 0.0f;
    m[0].unk0[3][1] = 0.0f;
    m[0].unk0[3][2] = 0.0f;
    m[0].unk0[3][3] = 1.0f;
    m[1].unk0[0][3] = 0.0f;
    m[1].unk0[1][3] = 0.0f;
    m[1].unk0[2][3] = 0.0f;
    m[1].unk0[3][0] = 0.0f;
    m[1].unk0[3][1] = 0.0f;
    m[1].unk0[3][2] = 0.0f;
    m[1].unk0[3][3] = 1.0f;
}

// Quaternion from Euler angles
Vec4 fn_80185EF4(const Vec& e, int order)
{
    // NON-MATCHING: case 4's products are scheduled differently
    float hx = e.unk0 * 0.5f;
    float hy = e.unk4 * 0.5f;
    float hz = e.unk8 * 0.5f;
    float sx = sinf(hx);
    float cx = cosf(hx);
    float sy = sinf(hy);
    float cy = cosf(hy);
    float sz = sinf(hz);
    float cz = cosf(hz);
    switch (order) {
    case 3:
        return Vec4(sx * cy * cz + cx * sy * sz, -sx * cy * sz + cx * sy * cz, sx * sy * cz + cx * cy * sz, -sx * sy * sz + cx * cy * cz);
    case 5:
        return Vec4(sy * sz * cx + cy * cz * sx, sy * cz * cx + cy * sz * sx, -sy * cz * sx + cy * sz * cx, -sy * sz * sx + cy * cz * cx);
    case 4:
        return Vec4(cz * sx * cy - sz * cx * sy, sz * sx * cy + cz * cx * sy, cz * sx * sy + sz * cx * cy, -sz * sx * sy + cz * cx * cy);
    case 0:
        return Vec4((cz * sx * cy) + (-sz * cx * sy), cz * sy * cx + sz * cy * sx, -cz * sy * sx + sz * cy * cx, sz * sy * sx + cz * cx * cy);
    case 2:
        return Vec4(cy * sx * cz + sy * cx * sz, -cy * sx * sz + sy * cx * cz, -sy * sx * cz + cy * cx * sz, sy * sx * sz + cy * cx * cz);
    case 1:
        return Vec4(sx * cz * cy - cx * sz * sy, -sx * sz * cy + cx * cz * sy, cz * sx * sy + sz * cx * cy, sx * sz * sy + cz * cx * cy);
    }
    return Vec4(0.0f, 0.0f, 0.0f, 1.0f);
}

// Euler angles from a rotation matrix
Vec& fn_801861F0(Vec& e, const Mat& m, int order)
{
    // NON-MATCHING: the stores to r[k] and r[j] have their address operands the other way round
    int j = lbl_8024362C[order][1];
    int i = lbl_8024362C[order][0];
    int k = lbl_8024362C[order][2];
    float* r = &e.unk0;
    float s = lbl_803C2CE4[order];
    if (m.fn_80194CF0_inline2(j)[k] != 0.0f || m.fn_80194CF0_inline2(k)[k] != 0.0f) {
        r[k] = atan2f(s * m.fn_80194CF0_inline2(i)[j], m.fn_80194CF0_inline2(i)[i]);
        r[j] = asinf(fn_80185370_inline2(-s * m.fn_80194CF0_inline2(i)[k], -1.0f, 1.0f));
        r[i] = atan2f(s * m.fn_80194CF0_inline2(j)[k], m.fn_80194CF0_inline2(k)[k]);
    } else {
        s = -s;
        r[k] = atan2f(s * m.fn_80194CF0_inline2(j)[i], m.fn_80194CF0_inline2(j)[j]);
        r[j] = asinf(fn_80185370_inline2(s * m.fn_80194CF0_inline2(i)[k], -1.0f, 1.0f));
        r[i] = 0.0f;
    }
    return e;
}

// Euler angles from a quaternion. NON-MATCHING: the original's stack frame is 0x10 bytes smaller;
// 85 of 132 instructions differ (ours has 2 more), starting before the call to asinf.
Vec& fn_80186538(Vec& e, const Vec4& q, int order)
{
    int i = lbl_8024362C[order][0];
    int j = lbl_8024362C[order][1];
    int k = lbl_8024362C[order][2];
    float* r = &e.unk0;
    float s = lbl_803C2CE4[order];
    float qj = q[j];
    float w = s * q.unkC;
    float qk = q[k];
    float qi = q[i];
    float t = qi * qk - w * qj;
    float t2 = t + t;
    if (fn_80194800_inline5(t2) <= 0.9999) {
        float c = qi * qi + qj * qj;
        float d = qk * qk + qj * qj;
        float f = qj * qk + w * qi;
        float g = qi * qj + w * qk;
        r[j] = asinf(fn_80185370_inline2(-s * t2, -1.0f, 1.0f));
        r[k] = atan2f(s * (g + g), 1.0f - (d + d));
        r[i] = atan2f(s * (f + f), 1.0f - (c + c));
    } else {
        float a = qj * qi - w * qk;
        float b = qk * qk + qi * qi;
        s = -s;
        r[k] = atan2f(s * (a + a), 1.0f - (b + b));
        r[j] = asinf(fn_80185370_inline2(t2 * s, -1.0f, 1.0f));
        r[i] = 0.0f;
    }
    return e;
}

// The smallest of the differences is within tol
int fn_80186740(const Vec& a, const Vec& b, float tol)
{
    float x = fn_80194800_inline5(a.unk0 - b.unk0);
    float y = fn_80194800_inline5(a.unk4 - b.unk4);
    float z = fn_80194800_inline5(a.unk8 - b.unk8);
    // NON-MATCHING: the original's minimums are in the bso form (it keeps x and branches over
    // the copy; see CLAUDE.md's float clamps)
    float d = x <= y ? x : y;
    d = d <= z ? d : z;
    return d <= tol;
}

// Computes the largest angle difference and drops it. NON-MATCHING: a float test the original has
// in the bso form (cror + bso; unsolved, see CLAUDE.md); 8 of 48 instructions differ (ours has 3
// fewer), starting before the call to fmodf.
void fn_801867A4(const Vec& a, const Vec& b)
{
    float m = 0.0f;
    for (int i = 0; i < 3; i++) {
        float d = fn_80194800_inline5(fn_80185370_inline((&b.unk0)[i] - (&a.unk0)[i], -3.1415927f, 6.2831855f - 3.1415927f));
        if (m < d) {
            m = d;
        }
    }
}

// Applies operator op (see fn_80186F0C) to n inputs; sel is the selected input in and the chosen
// one out, out the result (and the running sum for selectsum). fn_80186864 below has the
// NON-MATCHING note.
// a mod b, never negative
static inline int fn_80186864_inline(int a, unsigned int b)
{
    if (a < 0) {
        return b - ((b - (a + 1)) % b + 1);
    }
    return a % b;
}

void fn_80186864(int op, const float* v, int n, float* sel, float* out, int flag)
{
    // NON-MATCHING: the cases are in the original's order (case 0 shares the default); left:
    // the index clamp's registers, the range case (the original keeps both bounds in separate
    // registers per iteration), nand/nor's first test, and the elevator's modulo
    int s = (int)*sel;
    int idx;
    if (s >= 1) {
        idx = n - 1;
        if (n - 1 > s) {
            idx = s;
        }
    } else {
        idx = 0;
    }
    int res = idx;
    float r;
    switch (op) {
    case 1:  // plus
        r = 0.0f;
        for (int k = 0; k < n; k++) {
            r += v[k];
        }
        break;
    case 2:  // minus
        if (n == 0) {
            r = 0.0f;
        } else if (n == 1) {
            r = -v[0];
        } else {
            r = v[0];
            for (int k = 1; k < n; k++) {
                r -= v[k];
            }
        }
        break;
    case 3:  // times
        r = 1.0f;
        for (int k = 0; k < n; k++) {
            r *= v[k];
        }
        break;
    case 4:  // max
        r = v[idx];
        for (int k = 0; k < n; k++) {
            if (v[k] > r) {
                res = k;
                r = v[k];
            }
        }
        break;
    case 5:  // min
        r = v[idx];
        for (int k = 0; k < n; k++) {
            if (v[k] < r) {
                res = k;
                r = v[k];
            }
        }
        break;
    case 22: {  // range
        float lo = v[0];
        float hi = v[0];
        for (int k = 1; k < n; k++) {
            if (v[k] < lo) {
                lo = v[k];
            }
            if (v[k] > hi) {
                hi = v[k];
            }
        }
        r = hi - lo;
        break;
    }
    case 6:  // or: the first nonzero input
        r = 0.0f;
        res = 0;
        for (int k = 0; k < n; k++) {
            if (v[k] != 0.0f) {
                res = k;
                r = v[k];
                break;
            }
        }
        break;
    case 13:  // nor: 0 at the first nonzero input
        res = 0;
        r = 1.0f;
        for (int k = 0; n > k; k++) {
            if (v[k] != 0.0f) {
                res = k;
                r = 0.0f;
                break;
            }
        }
        break;
    case 7:  // and: 0 at the first zero input
        r = 1.0f;
        res = 0;
        for (int k = 0; k < n; k++) {
            if (v[k] == 0.0f) {
                res = k;
                r = 0.0f;
                break;
            }
        }
        break;
    case 12:  // nand: 1 at the first zero input
        res = 0;
        r = 0.0f;
        for (int k = 0; n > k; k++) {
            if (v[k] == 0.0f) {
                res = k;
                r = 1.0f;
                break;
            }
        }
        break;
    case 8:  // xor
        r = 0.0f;
        for (int k = 0; k < n; k++) {
            if (v[k] != 0.0f) {
                r = 1.0f - r;
            }
        }
        break;
    case 14:  // xnor
        r = 1.0f;
        for (int k = 0; k < n; k++) {
            if (v[k] != 0.0f) {
                r = 1.0f - r;
            }
        }
        break;
    case 9:  // not
        r = (n == 0 || v[0] == 0.0f) ? 1.0f : 0.0f;
        break;
    case 10:  // select
        r = v[idx];
        break;
    case 11:  // selectsum
        r = *out;
        if (flag != 0) {
            r = *out + v[idx];
        }
        break;
    case 15: {  // elevator: the highest of the other inputs, else the next one after the selected
        int best = 0;
        r = 0.0f;
        for (int k = 1; k < n; k++) {
            if (v[k] > r) {
                best = k;
                r = v[k];
            }
        }
        if (best != 0) {
            res = best;
        } else {
            if (v[0] <= 0.0f) {
                r = *out;
                break;
            }
            best = fn_80186864_inline(idx, n - 1) + 1;
        }
        r = (float)best;
        break;
    }
    case 16:  // equal
    case 17:  // notequal
    case 18:  // greater
    case 19:  // greaterorequal
    case 20:  // less
    case 21:  // lessorequal
        r = 1.0f;
        for (int k = 1; k < n; k++) {
            bool ok = false;
            float a = v[k - 1];
            float b = v[k];
            switch (op) {
            case 16:
                ok = a == b;
                break;
            case 17:
                ok = a != b;
                break;
            case 18:
                ok = a > b;
                break;
            case 19:
                ok = a >= b;
                break;
            case 20:
                ok = a < b;
                break;
            case 21:
                ok = a <= b;
                break;
            }
            if (!ok) {
                res = k;
                r = 0.0f;
                break;
            }
        }
        break;
    case 0:
    default:
        return;
    }
    *out = r;
    *sel = (float)res;
}

struct Struct_80186F0C {
    const char* unk0;  // name
    int unk4;          // operator
};

// Operator by name, by binary search; 0 if unknown
int fn_80186F0C(const char* name)
{
    Struct_80186F0C ops[29] = {
        {"!=", 17}, {"<", 20}, {"<=", 21}, {"=", 16}, {"==", 16}, {">", 18}, {">=", 19},
        {"and", 7}, {"elevator", 15}, {"equal", 16}, {"greater", 18}, {"greaterorequal", 19},
        {"less", 20}, {"lessorequal", 21}, {"max", 4}, {"min", 5}, {"minus", 2}, {"nand", 12},
        {"nor", 13}, {"not", 9}, {"notequal", 17}, {"or", 6}, {"plus", 1}, {"range", 22},
        {"select", 10}, {"selectsum", 11}, {"times", 3}, {"xnor", 14}, {"xor", 8},
    };
    int hi = 29;
    int lo = 0;
    do {
        int mid = (hi + lo) / 2;
        int c = strcmp(name, ops[mid].unk0);
        if (c == 0) {
            return ops[mid].unk4;
        }
        if (c > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    } while (lo < hi);
    return 0;
}

#include "elem/unk_static88.h"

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

// NON-MATCHING: first draft (the node's constructor out of line)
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

// NON-MATCHING: first draft (the scheduler's constructor)
void fn_80185008(Class_801844C4* s)
{
    new (s) Class_801844C4;
    s->unk8 = 0;
}

// The scheduler's destructor
void fn_80185020(Class_801844C4* s, unsigned int flags)
{
    s->unk8 = 0;
    s->fn_801847B0();
    s->~Class_801844C4();
    if (flags & 1) {
        ::operator delete(s);
    }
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

// NON-MATCHING: first draft (moves the tasks before task to a node of their own)
Class_801844C4_Node* fn_80185164(Class_801844C4* s, Class_80184D48* task)
{
    if (task == 0) {
        return 0;
    }
    Class_80184D48* first = task->unk4->unkC;
    if (task == first) {
        return 0;
    }
    Class_80184D48* prev = first;
    while (prev->unk0 != task) {
        prev = prev->unk0;
    }
    s->unk8->unkC = task;
    prev->unk0 = 0;
    Class_801844C4_Node* n = fn_80184DD0_inline(s);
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
static const signed char lbl_803C2CE4[6] = {1, 1, 1, -1, -1, -1};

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
    if (x > lo) {
        return (x < hi ? x : hi);
    }
    return lo;
}

// NON-MATCHING: first draft (the other Euler angles giving the same rotation)
Vec fn_80185370(const Vec& e, int order)
{
    const int* o = lbl_8024362C[order];
    const float* a = &e.unk0;
    float r[3];
    r[o[0]] = fn_80185370_inline(a[o[0]] + 3.1415927f, -3.1415927f, 3.1415927f);
    r[o[1]] = fn_80185370_inline(3.1415927f - a[o[1]], -3.1415927f, 3.1415927f);
    r[o[2]] = fn_80185370_inline(a[o[2]] + 3.1415927f, -3.1415927f, 3.1415927f);
    return Vec(r[0], r[1], r[2]);
}

// NON-MATCHING: first draft (whether two sets of Euler angles give the same rotation)
int fn_801854B4(const Vec& a, const Vec& b, int order, float tol)
{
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
    if (fn_80194800_inline5(a1 + g) <= tol && fn_80194800_inline5(b1 + g) <= tol) {
        return fn_80194800_inline5(fn_80185370_inline((a0 + a2) - (b0 + b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (fn_80194800_inline5(a1 - g) <= tol && fn_80194800_inline5(b1 - g) <= tol) {
        return fn_80194800_inline5(fn_80185370_inline((a0 - a2) - (b0 - b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (fn_80194800_inline5(a1) > 1.5707964f) {
        a2 = fn_80185370_inline(a2 + 3.1415927f, -3.1415927f, 3.1415927f);
        a1 = fn_80185370_inline(3.1415927f - a1, -3.1415927f, 3.1415927f);
        a0 = fn_80185370_inline(a0 + 3.1415927f, -3.1415927f, 3.1415927f);
    }
    if (fn_80194800_inline5(b1) > 1.5707964f) {
        b2 = fn_80185370_inline(b2 + 3.1415927f, -3.1415927f, 3.1415927f);
        b1 = fn_80185370_inline(3.1415927f - b1, -3.1415927f, 3.1415927f);
        b0 = fn_80185370_inline(b0 + 3.1415927f, -3.1415927f, 3.1415927f);
    }
    if (fn_80194800_inline5(a2 - b2) > tol) {
        return 0;
    }
    if (fn_80194800_inline5(a0 - b0) > tol) {
        return 0;
    }
    if (fn_80194800_inline5(a1 - b1) > tol) {
        return 0;
    }
    return 1;
}

// NON-MATCHING: first draft (the set of Euler angles for e closest to ref, each within pi of it)
Vec fn_801858FC(const Vec& ref, const Vec& e, int order)
{
    Vec alt = fn_80185370(e, order);
    const float* pr = &ref.unk0;
    int i;
    float d0 = 0.0f;
    for (i = 0; i < 3; i++) {
        float d = fn_80194800_inline5(fn_80185370_inline((&e.unk0)[i] - pr[i], -3.1415927f, 3.1415927f));
        if (d0 < d) {
            d0 = d;
        }
    }
    float d1 = 0.0f;
    for (i = 0; i < 3; i++) {
        float d = fn_80194800_inline5(fn_80185370_inline((&alt.unk0)[i] - pr[i], -3.1415927f, 3.1415927f));
        if (d1 < d) {
            d1 = d;
        }
    }
    if (d0 < d1) {
        alt = e;
    }
    Vec r = alt;
    for (i = 0; i < 3; i++) {
        (&r.unk0)[i] = fn_80185370_inline((&r.unk0)[i], pr[i] - 3.1415927f, pr[i] + 3.1415927f);
    }
    return r;
}

// NON-MATCHING: first draft (rotation part of a matrix from Euler angles)
void fn_80185AF4(const Vec& e, int order, Mat& m)
{
    const int* o = lbl_8024362C[order];
    int i = o[0];
    int j = o[1];
    int k = o[2];
    const float* a = &e.unk0;
    float s = lbl_803C2CE4[order];
    float ci = cosf(a[i]);
    float si = s * sinf(a[i]);
    float cj = cosf(a[j]);
    float sj = s * sinf(a[j]);
    float ck = cosf(a[k]);
    float sk = s * sinf(a[k]);
    m.unk0[i][i] = cj * ck;
    m.unk0[i][j] = sk * cj;
    (*(m.unk0 + i))[k] = -sj;
    (*(m.unk0 + j))[i] = -ci * sk + si * sj * ck;
    m.unk0[j][j] = (si * sj * sk) + (ci * ck);
    (*(m.unk0 + j))[k] = si * cj;
    (*(m.unk0 + k))[i] = si * sk + ci * sj * ck;
    m.unk0[k][j] = ck * (-si) + ci * sj * sk;
    m.unk0[k][k] = ci * cj;
}

// NON-MATCHING: first draft (the same, and the transpose into m[1])
void fn_80185C74(const Vec& e, int order, Mat* m)
{
    const int* o = lbl_8024362C[order];
    int i = o[0];
    int j = o[1];
    int k = o[2];
    const float* a = &e.unk0;
    float s = lbl_803C2CE4[order];
    float ci = cosf(a[i]);
    float si = s * sinf(a[i]);
    float cj = cosf(a[j]);
    float sj = s * sinf(a[j]);
    float ck = cosf(a[k]);
    float sk = s * sinf(a[k]);
    m[0].unk0[i][i] = cj * ck;
    (*(m[0].unk0 + i))[j] = cj * sk;
    m[0].unk0[i][k] = -sj;
    float ji = -ci * sk + si * sj * ck;
    m[0].unk0[j][i] = ji;
    float jj = ci * ck + si * sj * sk;
    m[0].unk0[j][j] = jj;
    m[0].unk0[j][k] = si * cj;
    float ki = si * sk + ci * sj * ck;
    m[0].unk0[k][i] = ki;
    float kj = -si * ck + ci * sj * sk;
    m[0].unk0[k][j] = kj;
    (*(m[0].unk0 + k))[k] = ci * cj;
    m[1].unk0[i][i] = cj * ck;
    m[1].unk0[j][i] = cj * sk;
    m[1].unk0[k][i] = -sj;
    m[1].unk0[i][j] = ji;
    m[1].unk0[j][j] = jj;
    m[1].unk0[k][j] = si * cj;
    m[1].unk0[i][k] = ki;
    m[1].unk0[j][k] = kj;
    m[1].unk0[k][k] = ci * cj;
}

// NON-MATCHING: first draft (rotation matrix from Euler angles)
void fn_80185E28(const Vec& e, int order, Mat& m)
{
    fn_80185AF4(e, order, m);
    m.unk0[3][2] = 0.0f;
    m.unk0[3][3] = 1.0f;
    m.unk0[1][3] = 0.0f;
    m.unk0[2][3] = 0.0f;
    m.unk0[3][0] = 0.0f;
    m.unk0[3][1] = 0.0f;
    m.unk0[0][3] = 0.0f;
}

// NON-MATCHING: first draft (rotation matrix and its inverse from Euler angles)
void fn_80185E80(const Vec& e, int order, Mat* m)
{
    fn_80185C74(e, order, m);
    m[1].unk0[3][2] = 0.0f;
    m[1].unk0[3][3] = 1.0f;
    m[0].unk0[0][3] = 0.0f;
    m[0].unk0[1][3] = 0.0f;
    m[0].unk0[2][3] = 0.0f;
    m[0].unk0[3][0] = 0.0f;
    m[0].unk0[3][1] = 0.0f;
    m[0].unk0[3][2] = 0.0f;
    m[0].unk0[3][3] = 1.0f;
    m[1].unk0[1][3] = 0.0f;
    m[1].unk0[2][3] = 0.0f;
    m[1].unk0[3][0] = 0.0f;
    m[1].unk0[3][1] = 0.0f;
    m[1].unk0[0][3] = 0.0f;
}

// NON-MATCHING: first draft (quaternion from Euler angles)
Vec4 fn_80185EF4(const Vec& e, int order)
{
    float hx = e.unk0 * 0.5f;
    float hz = e.unk8 * 0.5f;
    float hy = e.unk4 * 0.5f;
    float sx = sinf(hx);
    float cx = cosf(hx);
    float sy = sinf(hy);
    float cy = cosf(hy);
    float sz = sinf(hz);
    float cz = cosf(hz);
    Vec4 q;
    switch (order) {
    case 0:
        q.unkC = sy * sz * sx + cz * cy * cx;
        q.unk0 = (cz * cy * sx) + (-sz * sy * cx);
        q.unk4 = cz * sy * cx + sz * cy * sx;
        q.unk8 = -cz * sy * sx + sz * cy * cx;
        return q;
    case 2:
        q.unk8 = -sy * sx * cz + cy * cx * sz;
        q.unkC = sy * sx * sz + cy * cx * cz;
        q.unk0 = cy * sx * cz + sy * cx * sz;
        q.unk4 = -cy * sx * sz + sy * cx * cz;
        return q;
    case 1:
        q.unk8 = cz * sx * sy + sz * cx * cy;
        q.unkC = sx * sz * sy + cz * cx * cy;
        q.unk4 = -sx * sz * cy + cx * cz * sy;
        q.unk0 = sx * cz * cy - cx * sz * sy;
        return q;
    case 4:
        q.unk8 = cz * sx * sy + sz * cx * cy;
        q.unkC = -sz * sx * sy + cz * cx * cy;
        q.unk4 = sz * sx * cy + cz * cx * sy;
        q.unk0 = cz * sx * cy - sz * cx * sy;
        return q;
    case 3:
        q.unkC = -sx * sy * sz + cx * cy * cz;
        q.unk0 = sx * cy * cz + cx * sy * sz;
        q.unk4 = -sx * cy * sz + cx * sy * cz;
        q.unk8 = sx * sy * cz + cx * cy * sz;
        return q;
    case 5:
        q.unkC = -sy * sz * sx + cy * cz * cx;
        q.unk0 = sy * sz * cx + cy * cz * sx;
        q.unk4 = sy * cz * cx + cy * sz * sx;
        q.unk8 = -sy * cz * sx + cy * sz * cx;
        return q;
    }
    q.unk8 = 0.0f;
    q.unkC = 1.0f;
    q.unk0 = 0.0f;
    q.unk4 = 0.0f;
    return q;
}

// NON-MATCHING: first draft (Euler angles from a rotation matrix)
Vec& fn_801861F0(Vec& e, const Mat& m, int order)
{
    const int* o = lbl_8024362C[order];
    int j = o[1];
    int i = o[0];
    int k = o[2];
    float* r = &e.unk0;
    float s = lbl_803C2CE4[order];
    bool ok = false;
    Vec4 rj = m.fn_80194CF0_inline2(j);
    if (rj[k] != 0.0f) {
        ok = true;
    } else {
        Vec4 rk = m.fn_80194CF0_inline2(k);
        if (rk[k] != 0.0f) {
            ok = true;
        }
    }
    if (ok) {
        Vec4 ri = m.fn_80194CF0_inline2(i);
        Vec4 ri2 = m.fn_80194CF0_inline2(i);
        r[k] = atan2f(s * ri[j], ri2[i]);
        Vec4 ri3 = m.fn_80194CF0_inline2(i);
        r[j] = asinf(fn_80185370_inline2(-s * ri3[k], -1.0f, 1.0f));
        Vec4 rj2 = m.fn_80194CF0_inline2(j);
        Vec4 rk2 = m.fn_80194CF0_inline2(k);
        r[i] = atan2f(s * rj2[k], rk2[k]);
    } else {
        Vec4 rj2 = m.fn_80194CF0_inline2(j);
        Vec4 rj3 = m.fn_80194CF0_inline2(j);
        s = -s;
        r[k] = atan2f(s * rj2[i], rj3[j]);
        Vec4 ri = m.fn_80194CF0_inline2(i);
        r[j] = asinf(fn_80185370_inline2(s * ri[k], -1.0f, 1.0f));
        r[i] = 0.0f;
    }
    return e;
}

// NON-MATCHING: first draft (Euler angles from a quaternion)
Vec& fn_80186538(Vec& e, const Vec4& q, int order)
{
    const int* o = lbl_8024362C[order];
    int i = o[0];
    int j = o[1];
    int k = o[2];
    float* r = &e.unk0;
    float s = lbl_803C2CE4[order];
    float qj = q[j];
    float w = s * q.unkC;
    float qk = q[k];
    float qi = q[i];
    float t = qk * qi - w * qj;
    float t2 = t + t;
    if (fn_80194800_inline5(t2) <= 0.9999f) {
        float c = qi * qi + qj * qj;
        float d = qk * qk + qj * qj;
        float f = qk * qj + w * qi;
        float g = qi * qj + w * qk;
        r[j] = asinf(fn_80185370_inline2(-s * t2, -1.0f, 1.0f));
        r[k] = atan2f(s * (g + g), 1.0f - (d + d));
        r[i] = atan2f(s * (f + f), 1.0f - (c + c));
    } else {
        float a = qi * qj - w * qk;
        float b = qk * qk + qi * qi;
        s = -s;
        r[k] = atan2f(s * (a + a), 1.0f - (b + b));
        r[j] = asinf(fn_80185370_inline2(t2 * s, -1.0f, 1.0f));
        r[i] = 0.0f;
    }
    return e;
}

// NON-MATCHING: first draft (the smallest of the differences, as in the original)
int fn_80186740(const Vec& a, const Vec& b, float tol)
{
    float d = fn_80194800_inline5(a.unk0 - b.unk0);
    if (fn_80194800_inline5(a.unk4 - b.unk4) < d) {
        d = fn_80194800_inline5(a.unk4 - b.unk4);
    }
    if (d > fn_80194800_inline5(a.unk8 - b.unk8)) {
        d = fn_80194800_inline5(a.unk8 - b.unk8);
    }
    return tol >= d;
}

// NON-MATCHING: first draft (computes the largest angle difference and drops it)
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

// NON-MATCHING: first draft. Applies operator op (see fn_80186F0C) to n inputs; sel is the
// selected input in and the chosen one out, out the result (and the running sum for selectsum)
void fn_80186864(int op, const float* v, int n, float* sel, float* out, int flag)
{
    int s = (int)*sel;
    int idx;
    if (s >= 1) {
        idx = n - 1;
        if (s < n - 1) {
            idx = s;
        }
    } else {
        idx = 0;
    }
    int res = idx;
    float r;
    int k;
    switch (op) {
    case 1:  // plus
        r = 0.0f;
        for (k = 0; k < n; k++) {
            r += v[k];
        }
        break;
    case 2:  // minus
        r = 0.0f;
        if (n == 1) {
            r = -v[0];
        } else if (n != 0) {
            r = v[0];
            for (k = 1; k < n; k++) {
                r -= v[k];
            }
        }
        break;
    case 3:  // times
        r = 1.0f;
        for (k = 0; k < n; k++) {
            r *= v[k];
        }
        break;
    case 4:  // max
        r = v[idx];
        for (k = 0; n > k; k++) {
            if (v[k] > r) {
                res = k;
                r = v[k];
            }
        }
        break;
    case 5:  // min
        r = v[idx];
        for (k = 0; k < n; k++) {
            if (v[k] < r) {
                res = k;
                r = v[k];
            }
        }
        break;
    case 6:  // or: the first nonzero input
        r = 0.0f;
        res = 0;
        for (k = 0; k < n; k++) {
            if (v[k] != 0.0f) {
                res = k;
                r = v[k];
                break;
            }
        }
        break;
    case 7:  // and: 0 at the first zero input
        r = 1.0f;
        res = 0;
        for (k = 0; k < n; k++) {
            if (v[k] == 0.0f) {
                res = k;
                r = 0.0f;
                break;
            }
        }
        break;
    case 9:  // not
        r = (n == 0 || v[0] == 0.0f) ? 1.0f : 0.0f;
        break;
    case 8:  // xor
        r = 0.0f;
        for (k = 0; k < n; k++) {
            if (v[k] != 0.0) {
                r = 1.0f - r;
            }
        }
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
    case 12:  // nand: 1 at the first zero input
        res = 0;
        r = 0.0f;
        for (k = 0; n > k; k++) {
            if (v[k] == 0.0f) {
                res = k;
                r = 1.0f;
                break;
            }
        }
        break;
    case 14:  // xnor
        r = 1.0f;
        for (k = 0; k < n; k++) {
            if (v[k] != 0.0f) {
                r = 1.0f - r;
            }
        }
        break;
    case 13:  // nor: 0 at the first nonzero input
        res = 0;
        r = 1.0f;
        for (k = 0; n > k; k++) {
            if (v[k] != 0.0f) {
                res = k;
                r = 0.0f;
                break;
            }
        }
        break;
    case 15: {  // elevator: the highest of the other inputs, else the next one after the selected
        int best = 0;
        r = 0.0f;
        for (k = 1; k < n; k++) {
            if (r < v[k]) {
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
            best = idx % (n - 1) + 1;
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
        for (k = 1; k < n; k++) {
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
                ok = b < a;
                break;
            case 19:
                ok = b <= a;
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
    case 22: {  // range
        float lo = v[0];
        float hi = v[0];
        for (k = 1; k < n; k++) {
            if (v[k] < lo) {
                lo = v[k];
            }
            if (hi < v[k]) {
                hi = v[k];
            }
        }
        r = hi - lo;
        break;
    }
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

// NON-MATCHING: first draft (operator by name, by binary search; 0 if unknown)
int fn_80186F0C(const char* name)
{
    Struct_80186F0C ops[29] = {
        {"!=", 17}, {"<", 20}, {"<=", 21}, {"=", 16}, {"==", 16}, {">", 18}, {">=", 19},
        {"and", 7}, {"elevator", 15}, {"equal", 16}, {"greater", 18}, {"greaterorequal", 19},
        {"less", 20}, {"lessorequal", 21}, {"max", 4}, {"min", 5}, {"minus", 2}, {"nand", 12},
        {"nor", 13}, {"not", 9}, {"notequal", 17}, {"or", 6}, {"plus", 1}, {"range", 22},
        {"select", 10}, {"selectsum", 11}, {"times", 3}, {"xnor", 14}, {"xor", 8},
    };
    int lo = 0;
    int hi = 29;
    do {
        int mid = (lo + hi) / 2;
        int c = strcmp(name, ops[mid].unk0);
        if (c == 0) {
            return ops[mid].unk4;
        }
        if (c > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    } while (hi > lo);
    return 0;
}

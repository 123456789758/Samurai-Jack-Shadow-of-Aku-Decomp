#line 2 "c:/ad/jack/src/elem/bent/behaviorstacks.cpp"
// The file name is made up (the original's isn't known).
// The behavior scheduler's stacks and scheduler objects, Euler angles (rotation orders, conversions to
// and from matrices and quaternions) and the operators of a float expression network.
#include <new>
#include <math.h>
#include <string.h>

#include "elem/bent/behaviorscheduler.h"
#include "elem/bent/vecmath.h"

// Adds an empty stack to the scheduler's list
static inline BehaviorStack* newStack(BehaviorScheduler* scheduler)
{
    BehaviorStack* const stack = new BehaviorStack(scheduler);
    moveToBack(scheduler, stack);
    return stack;
}

// Placement new without a throw() specification, so without the null test
inline void* operator new(size_t, BehaviorStack* stack)
{
    return stack;
}

// 0x80184DD0
// Constructs a stack in place and puts it in its scheduler's list
BehaviorStack* constructStack(BehaviorStack* stack, BehaviorScheduler* owner)
{
    new (stack) BehaviorStack(owner);
    moveToBack(owner, stack);
    return stack;
}

// 0x80184E28
// The stack's destructor, out of line
void destroyStack(BehaviorStack* stack, unsigned int flags)
{
    stack->~BehaviorStack();
    if (flags & 1) {
        ::operator delete(stack);
    }
}

// 0x80184EB4
void pushChainOnto(BehaviorStack* stack, BehaviorTask* chain)
{
    stack->pushChain(chain);
}

// 0x80184EF4
void suspendStack(BehaviorStack* stack)
{
    if (stack->mTop != 0) {
        stack->mTop->onSuspend();
    }
}

// 0x80184F34
void resumeStack(BehaviorStack* stack)
{
    if (stack->mTop != 0) {
        stack->mTop->onResume();
    }
}

// 0x80184F74
extern "C" int sendStackEvent(BehaviorStack* node, int msg)
{
    return node->dispatchEvent(msg);
}

// 0x80185008
BehaviorScheduler::BehaviorScheduler()
{
    mCurrent = 0;
}

// 0x80185020
BehaviorScheduler::~BehaviorScheduler()
{
    mCurrent = 0;
    dropOthers();
}

// 0x80185080
// Puts a chain on top of the current stack
void pushOnCurrent(BehaviorScheduler* scheduler, BehaviorTask* chain)
{
    scheduler->mCurrent->pushChain(chain);
}

// 0x801850C4
// Gives a chain a stack of its own
BehaviorStack* addStack(BehaviorScheduler* scheduler, BehaviorTask* chain)
{
    BehaviorStack* stack = newStack(scheduler);
    stack->pushChain(chain);
    return stack;
}

// 0x80185164
BehaviorStack* BehaviorScheduler::split(BehaviorTask* task)
{
    if (task == 0) {
        return 0;
    }
    BehaviorTask* first = task->mStack->mTop;
    BehaviorTask* prev = first;
    if (task == first) {
        return 0;
    }
    while (prev->mNext != task) {
        prev = prev->mNext;
    }
    mCurrent->mTop = task;
    prev->mNext = 0;
    BehaviorStack* stack = newStack(this);
    stack->pushChain(first);
    return stack;
}

// Gives a scheduler a current stack while it lives, if it has none
class CurrentStackScope {
public:
    CurrentStackScope(BehaviorScheduler* s);
    ~CurrentStackScope();

    /* 0x00 */ BehaviorScheduler* mScheduler;
    /* 0x04 */ BehaviorStack* mMadeStack;  // the one it made, if any
};

// 0x8018525C
CurrentStackScope::CurrentStackScope(BehaviorScheduler* scheduler) : mScheduler(scheduler), mMadeStack(0)
{
    if (scheduler->mCurrent == 0) {
        BehaviorStack* stack = newStack(scheduler);
        scheduler->mCurrent = stack;
        mMadeStack = stack;
    }
}

// 0x801852DC
CurrentStackScope::~CurrentStackScope()
{
    if (mMadeStack != 0) {
        mScheduler->mCurrent = 0;
        BehaviorStack* stack = mMadeStack;
        if (stack->mTop == 0) {
            delete stack;
        }
    }
}

// Rotation orders: the axes in the order they are applied
static const int s_orderAxes[6][3] = {
    {0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}, {1, 0, 2}, {0, 2, 1},
};

// The parity of each order
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const signed char g_orderParity[6] = {1, 1, 1, -1, -1, -1};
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
    const int* o = s_orderAxes[order];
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
    return absValue(a - b) <= tol;
}

// Whether two sets of Euler angles give the same rotation
int fn_801854B4(const Vec& a, const Vec& b, int order, float tol)
{
    // NON-MATCHING: the original copies each of the six wrapped angles into a second register
    // (six more saved FPRs) and has 0x30 more bytes of frame (six 8-byte inline frames?)
    const int* o = s_orderAxes[order];
    const float* pa = &a.mX;
    const float* pb = &b.mX;
    float a0 = fn_80185370_inline(pa[o[0]], -3.1415927f, 3.1415927f);
    float a1 = fn_80185370_inline(pa[o[1]], -3.1415927f, 3.1415927f);
    float a2 = fn_80185370_inline(pa[o[2]], -3.1415927f, 3.1415927f);
    float b0 = fn_80185370_inline(pb[o[0]], -3.1415927f, 3.1415927f);
    float b1 = fn_80185370_inline(pb[o[1]], -3.1415927f, 3.1415927f);
    float b2 = fn_80185370_inline(pb[o[2]], -3.1415927f, 3.1415927f);
    float g = (float)g_orderParity[order] * 3.1415927f * 0.5f;
    if (fn_801854B4_inline(a1, -g, tol) && fn_801854B4_inline(b1, -g, tol)) {
        return absValue(fn_80185370_inline((a0 + a2) - (b0 + b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (fn_801854B4_inline(a1, g, tol) && fn_801854B4_inline(b1, g, tol)) {
        return absValue(fn_80185370_inline((a0 - a2) - (b0 - b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (absValue(a1) > 1.5707964f) {
        // the wrapped angles are dropped (only fmodf's calls remain in the game's code)
        a2 += 3.1415927f;
        fn_80185370_inline(a2, -3.1415927f, 3.1415927f);
        a1 = 3.1415927f - a1;
        fn_80185370_inline(a1, -3.1415927f, 3.1415927f);
        a0 += 3.1415927f;
        fn_80185370_inline(a0, -3.1415927f, 3.1415927f);
    }
    if (absValue(b1) > 1.5707964f) {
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
        float d = absValue(fn_80185370_inline(e[i] - ref[i], -3.1415927f, 3.1415927f));
        if (d0 < d) {
            d0 = d;
        }
    }
    float d1 = 0.0f;
    for (i = 0; i < 3; i++) {
        float d = absValue(fn_80185370_inline(alt[i] - ref[i], -3.1415927f, 3.1415927f));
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

static inline float& elementRef(Mat& matrix, int row, int column)
{
    return matrix.mValues[row][column];
}

// 0x80185AF4
// The rotation part of a matrix from Euler angles
void eulerToRotation(const Vec& angles, int order, Mat& out)
{
    int axis0 = s_orderAxes[order][0];
    int axis1 = s_orderAxes[order][1];
    int axis2 = s_orderAxes[order][2];
    float parity = g_orderParity[order];
    float cos0 = cosf(angles[axis0]);
    float sin0 = parity * sinf(angles[axis0]);
    float cos1 = cosf(angles[axis1]);
    float sin1 = parity * sinf(angles[axis1]);
    float cos2 = cosf(angles[axis2]);
    float sin2 = parity * sinf(angles[axis2]);
    elementRef(out, axis0, axis0) = cos1 * cos2;
    elementRef(out, axis0, axis1) = cos1 * sin2;
    elementRef(out, axis0, axis2) = -sin1;
    elementRef(out, axis1, axis0) = -cos0 * sin2 + sin0 * sin1 * cos2;
    elementRef(out, axis1, axis1) = cos0 * cos2 + sin0 * sin1 * sin2;
    elementRef(out, axis1, axis2) = sin0 * cos1;
    elementRef(out, axis2, axis0) = sin0 * sin2 + cos0 * sin1 * cos2;
    elementRef(out, axis2, axis1) = -sin0 * cos2 + cos0 * sin1 * sin2;
    elementRef(out, axis2, axis2) = cos0 * cos1;
}

// 0x80185C74
// The same, and the transpose (the inverse) into out[1]
void eulerToRotationPair(const Vec& angles, int order, Mat* out)
{
    int axis0 = s_orderAxes[order][0];
    int axis1 = s_orderAxes[order][1];
    int axis2 = s_orderAxes[order][2];
    float parity = g_orderParity[order];
    float cos0 = cosf(angles[axis0]);
    float sin0 = parity * sinf(angles[axis0]);
    float cos1 = cosf(angles[axis1]);
    float sin1 = parity * sinf(angles[axis1]);
    float cos2 = cosf(angles[axis2]);
    float sin2 = parity * sinf(angles[axis2]);
    elementRef(out[0], axis0, axis0) = cos1 * cos2;
    elementRef(out[0], axis0, axis1) = cos1 * sin2;
    elementRef(out[0], axis0, axis2) = -sin1;
    float elem10 = -cos0 * sin2 + sin0 * sin1 * cos2;
    elementRef(out[0], axis1, axis0) = elem10;
    float elem11 = cos0 * cos2 + sin0 * sin1 * sin2;
    elementRef(out[0], axis1, axis1) = elem11;
    elementRef(out[0], axis1, axis2) = sin0 * cos1;
    float elem20 = sin0 * sin2 + cos0 * sin1 * cos2;
    elementRef(out[0], axis2, axis0) = elem20;
    float elem21 = -sin0 * cos2 + cos0 * sin1 * sin2;
    elementRef(out[0], axis2, axis1) = elem21;
    elementRef(out[0], axis2, axis2) = cos0 * cos1;
    elementRef(out[1], axis0, axis0) = cos1 * cos2;
    elementRef(out[1], axis1, axis0) = cos1 * sin2;
    elementRef(out[1], axis2, axis0) = -sin1;
    elementRef(out[1], axis0, axis1) = elem10;
    elementRef(out[1], axis1, axis1) = elem11;
    elementRef(out[1], axis2, axis1) = sin0 * cos1;
    elementRef(out[1], axis0, axis2) = elem20;
    elementRef(out[1], axis1, axis2) = elem21;
    elementRef(out[1], axis2, axis2) = cos0 * cos1;
}

// 0x80185E28
// A rotation matrix from Euler angles
void eulerToMatrix(const Vec& angles, int order, Mat& out)
{
    eulerToRotation(angles, order, out);
    out.mValues[0][3] = 0.0f;
    out.mValues[1][3] = 0.0f;
    out.mValues[2][3] = 0.0f;
    out.mValues[3][0] = 0.0f;
    out.mValues[3][1] = 0.0f;
    out.mValues[3][2] = 0.0f;
    out.mValues[3][3] = 1.0f;
}

// 0x80185E80
// A rotation matrix and its inverse from Euler angles
void eulerToMatrixPair(const Vec& angles, int order, Mat* out)
{
    eulerToRotationPair(angles, order, out);
    out[0].mValues[0][3] = 0.0f;
    out[0].mValues[1][3] = 0.0f;
    out[0].mValues[2][3] = 0.0f;
    out[0].mValues[3][0] = 0.0f;
    out[0].mValues[3][1] = 0.0f;
    out[0].mValues[3][2] = 0.0f;
    out[0].mValues[3][3] = 1.0f;
    out[1].mValues[0][3] = 0.0f;
    out[1].mValues[1][3] = 0.0f;
    out[1].mValues[2][3] = 0.0f;
    out[1].mValues[3][0] = 0.0f;
    out[1].mValues[3][1] = 0.0f;
    out[1].mValues[3][2] = 0.0f;
    out[1].mValues[3][3] = 1.0f;
}

// Quaternion from Euler angles
Vec4 fn_80185EF4(const Vec& e, int order)
{
    // NON-MATCHING: case 4's products are scheduled differently
    float hx = e.mX * 0.5f;
    float hy = e.mY * 0.5f;
    float hz = e.mZ * 0.5f;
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
    int j = s_orderAxes[order][1];
    int i = s_orderAxes[order][0];
    int k = s_orderAxes[order][2];
    float* r = &e.mX;
    float s = g_orderParity[order];
    if (m.getRow(j)[k] != 0.0f || m.getRow(k)[k] != 0.0f) {
        r[k] = atan2f(s * m.getRow(i)[j], m.getRow(i)[i]);
        r[j] = asinf(fn_80185370_inline2(-s * m.getRow(i)[k], -1.0f, 1.0f));
        r[i] = atan2f(s * m.getRow(j)[k], m.getRow(k)[k]);
    } else {
        s = -s;
        r[k] = atan2f(s * m.getRow(j)[i], m.getRow(j)[j]);
        r[j] = asinf(fn_80185370_inline2(s * m.getRow(i)[k], -1.0f, 1.0f));
        r[i] = 0.0f;
    }
    return e;
}

// Euler angles from a quaternion. NON-MATCHING: the original's stack frame is 0x10 bytes smaller;
// 85 of 132 instructions differ (ours has 2 more), starting before the call to asinf.
Vec& fn_80186538(Vec& e, const Vec4& q, int order)
{
    int i = s_orderAxes[order][0];
    int j = s_orderAxes[order][1];
    int k = s_orderAxes[order][2];
    float* r = &e.mX;
    float s = g_orderParity[order];
    float qj = q[j];
    float w = s * q.mW;
    float qk = q[k];
    float qi = q[i];
    float t = qi * qk - w * qj;
    float t2 = t + t;
    if (absValue(t2) <= 0.9999) {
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
    float x = absValue(a.mX - b.mX);
    float y = absValue(a.mY - b.mY);
    float z = absValue(a.mZ - b.mZ);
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
        float d = absValue(fn_80185370_inline((&b.mX)[i] - (&a.mX)[i], -3.1415927f, 6.2831855f - 3.1415927f));
        if (m < d) {
            m = d;
        }
    }
}

// Applies operator op (see findLogicOp) to n inputs; sel is the selected input in and the chosen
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

struct LogicOpName {
    /* 0x00 */ const char* mName;
    /* 0x04 */ int mOp;
};

// 0x80186F0C
// An operator by name (a binary search); 0 if unknown
int findLogicOp(const char* name)
{
    LogicOpName names[29] = {
        {"!=", 17}, {"<", 20}, {"<=", 21}, {"=", 16}, {"==", 16}, {">", 18}, {">=", 19},
        {"and", 7}, {"elevator", 15}, {"equal", 16}, {"greater", 18}, {"greaterorequal", 19},
        {"less", 20}, {"lessorequal", 21}, {"max", 4}, {"min", 5}, {"minus", 2}, {"nand", 12},
        {"nor", 13}, {"not", 9}, {"notequal", 17}, {"or", 6}, {"plus", 1}, {"range", 22},
        {"select", 10}, {"selectsum", 11}, {"times", 3}, {"xnor", 14}, {"xor", 8},
    };
    int high = 29;
    int low = 0;
    do {
        int mid = (high + low) / 2;
        int order = strcmp(name, names[mid].mName);
        if (order == 0) {
            return names[mid].mOp;
        }
        if (order > 0) {
            low = mid + 1;
        } else {
            high = mid;
        }
    } while (low < high);
    return 0;
}

#include "elem/unk_static88.h"

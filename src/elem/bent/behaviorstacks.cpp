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
extern "C" int sendStackEvent(BehaviorStack* node, const char* msg)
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
static inline float wrapAngle(float angle, float low, float high)
{
    float wrapped = fmodf(angle - low, high - low);
    if (0.0f > wrapped) {
        wrapped += high - low;
    }
    return wrapped + low;
}

static inline float clampValue(float value, float low, float high)  // clamp
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x80185370
// The other Euler angles giving the same rotation
Vec otherEuler(const Vec& angles, int order)
{
    // NON-MATCHING: register allocation (the original keeps z and y in f30/f31 and the bounds in f28/f29)
    const int* axes = s_orderAxes[order];
    float result[3];
    float first = angles[axes[0]] + 3.1415927f;
    float third = angles[axes[2]] + 3.1415927f;
    float second = 3.1415927f - angles[axes[1]];
    result[axes[0]] = wrapAngle(first, -3.1415927f, 3.1415927f);
    result[axes[1]] = wrapAngle(second, -3.1415927f, 3.1415927f);
    result[axes[2]] = wrapAngle(third, -3.1415927f, 3.1415927f);
    return Vec(*(const Vec*)result);
}

// whether two angles are within tol
static inline int anglesClose(float left, float right, float tol)
{
    return absValue(left - right) <= tol;
}

// 0x801854B4
// Whether two sets of Euler angles give the same rotation
int sameRotation(const Vec& left, const Vec& right, int order, float tol)
{
    // NON-MATCHING: the original copies each of the six wrapped angles into a second register
    // (six more saved FPRs) and has 0x30 more bytes of frame (six 8-byte inline frames?)
    const int* axes = s_orderAxes[order];
    const float* leftAngles = &left.mX;
    const float* rightAngles = &right.mX;
    float a0 = wrapAngle(leftAngles[axes[0]], -3.1415927f, 3.1415927f);
    float a1 = wrapAngle(leftAngles[axes[1]], -3.1415927f, 3.1415927f);
    float a2 = wrapAngle(leftAngles[axes[2]], -3.1415927f, 3.1415927f);
    float b0 = wrapAngle(rightAngles[axes[0]], -3.1415927f, 3.1415927f);
    float b1 = wrapAngle(rightAngles[axes[1]], -3.1415927f, 3.1415927f);
    float b2 = wrapAngle(rightAngles[axes[2]], -3.1415927f, 3.1415927f);
    float gimbal = (float)g_orderParity[order] * 3.1415927f * 0.5f;
    if (anglesClose(a1, -gimbal, tol) && anglesClose(b1, -gimbal, tol)) {
        return absValue(wrapAngle((a0 + a2) - (b0 + b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (anglesClose(a1, gimbal, tol) && anglesClose(b1, gimbal, tol)) {
        return absValue(wrapAngle((a0 - a2) - (b0 - b2), -3.1415927f, 3.1415927f)) <= tol;
    }
    if (absValue(a1) > 1.5707964f) {
        // the wrapped angles are dropped (only fmodf's calls remain in the game's code)
        a2 += 3.1415927f;
        wrapAngle(a2, -3.1415927f, 3.1415927f);
        a1 = 3.1415927f - a1;
        wrapAngle(a1, -3.1415927f, 3.1415927f);
        a0 += 3.1415927f;
        wrapAngle(a0, -3.1415927f, 3.1415927f);
    }
    if (absValue(b1) > 1.5707964f) {
        // the wrapped angles are dropped (only fmodf's calls remain in the game's code)
        b2 += 3.1415927f;
        wrapAngle(b2, -3.1415927f, 3.1415927f);
        b1 = 3.1415927f - b1;
        wrapAngle(b1, -3.1415927f, 3.1415927f);
        b0 += 3.1415927f;
        wrapAngle(b0, -3.1415927f, 3.1415927f);
    }
    return anglesClose(a2, b2, tol) && anglesClose(a0, b0, tol) && anglesClose(a1, b1, tol);
}

// 0x801858FC
// The set of Euler angles for e closest to ref, each within pi of it. NON-MATCHING: a float test
// the original has in the bso form (cror + bso; unsolved, see CLAUDE.md); 78 of 126 instructions
// differ (ours has 4 fewer), starting before the call to otherEuler.
Vec closestEuler(const Vec& ref, const Vec& angles, int order)
{
    Vec alt = otherEuler(angles, order);
    int i;
    float farthest = 0.0f;
    for (i = 0; i < 3; i++) {
        float diff = absValue(wrapAngle(angles[i] - ref[i], -3.1415927f, 3.1415927f));
        if (farthest < diff) {
            farthest = diff;
        }
    }
    float altFarthest = 0.0f;
    for (i = 0; i < 3; i++) {
        float diff = absValue(wrapAngle(alt[i] - ref[i], -3.1415927f, 3.1415927f));
        if (altFarthest < diff) {
            altFarthest = diff;
        }
    }
    if (farthest < altFarthest) {
        alt = angles;
    }
    Vec result = alt;
    for (i = 0; i < 3; i++) {
        result[i] = wrapAngle(result[i], ref[i] - 3.1415927f, ref[i] + 3.1415927f);
    }
    return result;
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

// 0x80185EF4
// Quaternion from Euler angles
Vec4 rotationFromEuler(const Vec& angles, int order)
{
    // NON-MATCHING: case 4's products are scheduled differently
    float hx = angles.mX * 0.5f;
    float hy = angles.mY * 0.5f;
    float hz = angles.mZ * 0.5f;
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

// 0x801861F0
// Euler angles from a rotation matrix
Vec& eulerFromMatrix(Vec& angles, const Mat& matrix, int order)
{
    // NON-MATCHING: the stores to r[k] and r[j] have their address operands the other way round
    int axisJ = s_orderAxes[order][1];
    int axisI = s_orderAxes[order][0];
    int axisK = s_orderAxes[order][2];
    float* out = &angles.mX;
    float parity = g_orderParity[order];
    if (matrix.getRow(axisJ)[axisK] != 0.0f || matrix.getRow(axisK)[axisK] != 0.0f) {
        out[axisK] = atan2f(parity * matrix.getRow(axisI)[axisJ], matrix.getRow(axisI)[axisI]);
        out[axisJ] = asinf(clampValue(-parity * matrix.getRow(axisI)[axisK], -1.0f, 1.0f));
        out[axisI] = atan2f(parity * matrix.getRow(axisJ)[axisK], matrix.getRow(axisK)[axisK]);
    } else {
        parity = -parity;
        out[axisK] = atan2f(parity * matrix.getRow(axisJ)[axisI], matrix.getRow(axisJ)[axisJ]);
        out[axisJ] = asinf(clampValue(parity * matrix.getRow(axisI)[axisK], -1.0f, 1.0f));
        out[axisI] = 0.0f;
    }
    return angles;
}

// 0x80186538
// Euler angles from a quaternion. NON-MATCHING: the original's stack frame is 0x10 bytes smaller;
// 85 of 132 instructions differ (ours has 2 more), starting before the call to asinf.
Vec& eulerFromRotation(Vec& angles, const Vec4& rot, int order)
{
    int axisI = s_orderAxes[order][0];
    int axisJ = s_orderAxes[order][1];
    int axisK = s_orderAxes[order][2];
    float* out = &angles.mX;
    float parity = g_orderParity[order];
    float qj = rot[axisJ];
    float qw = parity * rot.mW;
    float qk = rot[axisK];
    float qi = rot[axisI];
    float sinTerm = qi * qk - qw * qj;
    float sinTerm2 = sinTerm + sinTerm;
    if (absValue(sinTerm2) <= 0.9999) {
        float termI = qi * qi + qj * qj;
        float termK = qk * qk + qj * qj;
        float termXI = qj * qk + qw * qi;
        float termXK = qi * qj + qw * qk;
        out[axisJ] = asinf(clampValue(-parity * sinTerm2, -1.0f, 1.0f));
        out[axisK] = atan2f(parity * (termXK + termXK), 1.0f - (termK + termK));
        out[axisI] = atan2f(parity * (termXI + termXI), 1.0f - (termI + termI));
    } else {
        float termA = qj * qi - qw * qk;
        float termB = qk * qk + qi * qi;
        parity = -parity;
        out[axisK] = atan2f(parity * (termA + termA), 1.0f - (termB + termB));
        out[axisJ] = asinf(clampValue(sinTerm2 * parity, -1.0f, 1.0f));
        out[axisI] = 0.0f;
    }
    return angles;
}

// 0x80186740
// The smallest of the differences is within tol
int smallestWithin(const Vec& left, const Vec& right, float tol)
{
    float diffX = absValue(left.mX - right.mX);
    float diffY = absValue(left.mY - right.mY);
    float diffZ = absValue(left.mZ - right.mZ);
    // NON-MATCHING: the original's minimums are in the bso form (it keeps x and branches over
    // the copy; see CLAUDE.md's float clamps)
    float smallest = diffX <= diffY ? diffX : diffY;
    smallest = smallest <= diffZ ? smallest : diffZ;
    return smallest <= tol;
}

// 0x801867A4
// Computes the largest angle difference and drops it. NON-MATCHING: a float test the original has
// in the bso form (cror + bso; unsolved, see CLAUDE.md); 8 of 48 instructions differ (ours has 3
// fewer), starting before the call to fmodf.
void dropLargest(const Vec& left, const Vec& right)
{
    float largest = 0.0f;
    for (int i = 0; i < 3; i++) {
        float diff = absValue(wrapAngle((&right.mX)[i] - (&left.mX)[i], -3.1415927f, 6.2831855f - 3.1415927f));
        if (largest < diff) {
            largest = diff;
        }
    }
}

// Applies operator op (see findLogicOp) to n inputs; sel is the selected input in and the chosen
// one out, out the result (and the running sum for selectsum). combineLogic below has the
// NON-MATCHING note.
// a mod b, never negative
static inline int applyLogicOp(int value, unsigned int modulus)
{
    if (value < 0) {
        return modulus - ((modulus - (value + 1)) % modulus + 1);
    }
    return value % modulus;
}

// 0x80186864
void combineLogic(int operation, const float* values, int count, float* sel, float* out, int flag)
{
    // NON-MATCHING: the cases are in the original's order (case 0 shares the default); left:
    // the index clamp's registers, the range case (the original keeps both bounds in separate
    // registers per iteration), nand/nor's first test, and the elevator's modulo
    int selected = (int)*sel;
    int idx;
    if (selected >= 1) {
        idx = count - 1;
        if (count - 1 > selected) {
            idx = selected;
        }
    } else {
        idx = 0;
    }
    int res = idx;
    float result;
    switch (operation) {
    case 1:  // plus
        result = 0.0f;
        for (int i = 0; i < count; i++) {
            result += values[i];
        }
        break;
    case 2:  // minus
        if (count == 0) {
            result = 0.0f;
        } else if (count == 1) {
            result = -values[0];
        } else {
            result = values[0];
            for (int i = 1; i < count; i++) {
                result -= values[i];
            }
        }
        break;
    case 3:  // times
        result = 1.0f;
        for (int i = 0; i < count; i++) {
            result *= values[i];
        }
        break;
    case 4:  // max
        result = values[idx];
        for (int i = 0; i < count; i++) {
            if (values[i] > result) {
                res = i;
                result = values[i];
            }
        }
        break;
    case 5:  // min
        result = values[idx];
        for (int i = 0; i < count; i++) {
            if (values[i] < result) {
                res = i;
                result = values[i];
            }
        }
        break;
    case 22: {  // range
        float low = values[0];
        float high = values[0];
        for (int i = 1; i < count; i++) {
            if (values[i] < low) {
                low = values[i];
            }
            if (values[i] > high) {
                high = values[i];
            }
        }
        result = high - low;
        break;
    }
    case 6:  // or: the first nonzero input
        result = 0.0f;
        res = 0;
        for (int i = 0; i < count; i++) {
            if (values[i] != 0.0f) {
                res = i;
                result = values[i];
                break;
            }
        }
        break;
    case 13:  // nor: 0 at the first nonzero input
        res = 0;
        result = 1.0f;
        for (int i = 0; count > i; i++) {
            if (values[i] != 0.0f) {
                res = i;
                result = 0.0f;
                break;
            }
        }
        break;
    case 7:  // and: 0 at the first zero input
        result = 1.0f;
        res = 0;
        for (int i = 0; i < count; i++) {
            if (values[i] == 0.0f) {
                res = i;
                result = 0.0f;
                break;
            }
        }
        break;
    case 12:  // nand: 1 at the first zero input
        res = 0;
        result = 0.0f;
        for (int i = 0; count > i; i++) {
            if (values[i] == 0.0f) {
                res = i;
                result = 1.0f;
                break;
            }
        }
        break;
    case 8:  // xor
        result = 0.0f;
        for (int i = 0; i < count; i++) {
            if (values[i] != 0.0f) {
                result = 1.0f - result;
            }
        }
        break;
    case 14:  // xnor
        result = 1.0f;
        for (int i = 0; i < count; i++) {
            if (values[i] != 0.0f) {
                result = 1.0f - result;
            }
        }
        break;
    case 9:  // not
        result = (count == 0 || values[0] == 0.0f) ? 1.0f : 0.0f;
        break;
    case 10:  // select
        result = values[idx];
        break;
    case 11:  // selectsum
        result = *out;
        if (flag != 0) {
            result = *out + values[idx];
        }
        break;
    case 15: {  // elevator: the highest of the other inputs, else the next one after the selected
        int best = 0;
        result = 0.0f;
        for (int i = 1; i < count; i++) {
            if (values[i] > result) {
                best = i;
                result = values[i];
            }
        }
        if (best != 0) {
            res = best;
        } else {
            if (values[0] <= 0.0f) {
                result = *out;
                break;
            }
            best = applyLogicOp(idx, count - 1) + 1;
        }
        result = (float)best;
        break;
    }
    case 16:  // equal
    case 17:  // notequal
    case 18:  // greater
    case 19:  // greaterorequal
    case 20:  // less
    case 21:  // lessorequal
        result = 1.0f;
        for (int i = 1; i < count; i++) {
            bool passed = false;
            float prev = values[i - 1];
            float cur = values[i];
            switch (operation) {
            case 16:
                passed = prev == cur;
                break;
            case 17:
                passed = prev != cur;
                break;
            case 18:
                passed = prev > cur;
                break;
            case 19:
                passed = prev >= cur;
                break;
            case 20:
                passed = prev < cur;
                break;
            case 21:
                passed = prev <= cur;
                break;
            }
            if (!passed) {
                res = i;
                result = 0.0f;
                break;
            }
        }
        break;
    case 0:
    default:
        return;
    }
    *out = result;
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

#line 2 "c:/ad/jack/src/elem/bent/expression.cpp"
// The file name is made up (the original's isn't known).
// A stack machine for float expressions: the node programs (elem/bent/intersect.h).
#include <new>
#include <math.h>

float randomFloat(float x);            // elem/bent/utils.cpp
float randomFloat(float lo, float hi);

extern float g_floatHalf;  // 0.5f (elem/bent/quat.cpp)
extern float g_floatThree;  // 3.0f

// real (the strings of getOpcodeName)
enum {
    END,
    ERR,
    LOAD_CONST,
    LOAD_INPUT,
    LOAD_OUTPUT,
    LOAD_VAR,
    STORE_OUTPUT,
    STORE_VAR,
    CTRL_JMP,
    CTRL_JZ,
    CTRL_JNZ,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_MOD,
    OP_CROSS,
    OP_NEG,
    OP_INCR,
    OP_DECR,
    OP_LT,
    OP_LTE,
    OP_GT,
    OP_GTE,
    OP_EQ,
    OP_NE,
    OP_NOT,
    FUNC_ABS,
    FUNC_CEIL,
    FUNC_CLAMP,
    FUNC_DEG_TO_RAD,
    FUNC_EXP,
    FUNC_FLOOR,
    FUNC_FMOD,
    FUNC_LOG,
    FUNC_LOG10,
    FUNC_MAX,
    FUNC_MIN,
    FUNC_POW,
    FUNC_RAD_TO_DEG,
    FUNC_RAND,
    FUNC_RAND2,
    FUNC_SIGN,
    FUNC_SQRT,
    FUNC_TRUNC,
    FUNC_COS,
    FUNC_SIN,
    FUNC_TAN,
    FUNC_ACOS,
    FUNC_ASIN,
    FUNC_ATAN,
    FUNC_ATAN2,
    FUNC_COSD,
    FUNC_SIND,
    FUNC_TAND,
    FUNC_ACOSD,
    FUNC_ASIND,
    FUNC_ATAND,
    FUNC_ATAN2D,
    STACK_DUP,
    STACK_DROP,
};

static inline float squareRoot(float value)  // square root
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float estSq = estimate * estimate;
    float half = estimate * g_floatHalf;
    estimate = -(estSq * value - g_floatThree) * half;
    float result = value * estimate;
    asm("fsel %0,%0,%0,%1" : "+f"(result) : "f"(value));
    return result;
}

static inline float fn_80187000_inline2(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x80187000
// Runs code: a constant count, the constants (from offset 4) and then the instructions (numVars
// is unused; elem/expressionnode.cpp passes it)
void runExpression(const unsigned char* code, const float* inputs, int numInputs, float* outputs, int numOutputs,
                 float* vars, int numVars)
{
    // NON-MATCHING: FUNC_MAX/FUNC_MIN keep the second operand in the result register and skip
    // "b = a" (the original keeps the first and skips "x = b"; a jump around a reversible test
    // becomes fsel). The constants hoisted into f28-f31 are loaded in a different order.
    const float* consts = (const float*)(4 + code);
    const unsigned char* codePtr = code + code[0] * 4 + 4;
    float stack[32];
    float* top = stack;
    const float d2r = 0.017453292f;
    const float zero = 0.0f;
    const float r2d = 57.295776f;
    const float one = 1.0f;
    for (;;) {
        switch (*codePtr++) {
        case END:
        case ERR:
            return;
        case LOAD_CONST:
            *top++ = consts[*codePtr++];
            break;
        case LOAD_INPUT:
            *top++ = inputs[*codePtr++];
            break;
        case LOAD_OUTPUT:
            *top++ = outputs[*codePtr++];
            break;
        case LOAD_VAR:
            *top++ = vars[*codePtr++];
            break;
        case STORE_OUTPUT:
            outputs[*codePtr++] = *--top;
            break;
        case STORE_VAR:
            vars[*codePtr++] = *--top;
            break;
        case CTRL_JMP:
            codePtr += (signed char)*codePtr;
            break;
        case CTRL_JZ:
            if (*--top == zero) {
                codePtr += (signed char)*codePtr;
            } else {
                codePtr++;
            }
            break;
        case CTRL_JNZ:
            if (*--top != zero) {
                codePtr += (signed char)*codePtr;
            } else {
                codePtr++;
            }
            break;
        case OP_ADD:
            top[-2] = top[-2] + top[-1];
            top--;
            break;
        case OP_SUB:
            top[-2] = top[-2] - top[-1];
            top--;
            break;
        case OP_MUL:
            top[-2] = top[-2] * top[-1];
            top--;
            break;
        case OP_DIV:
            top[-2] = top[-2] / top[-1];
            top--;
            break;
        case OP_MOD:
            top[-2] = fmodf(top[-2], top[-1]);
            top--;
            break;
        case OP_CROSS:
            break;
        case OP_NEG:
            top[-1] = -top[-1];
            break;
        case OP_INCR:
            top[-1] = top[-1] + one;
            break;
        case OP_DECR:
            top[-1] = top[-1] - one;
            break;
        case OP_LT:
            top[-2] = top[-2] < top[-1] ? 1.0f : 0.0f;
            top--;
            break;
        case OP_LTE:
            top[-2] = top[-2] <= top[-1] ? 1.0f : 0.0f;
            top--;
            break;
        case OP_GT:
            top[-2] = top[-2] > top[-1] ? 1.0f : 0.0f;
            top--;
            break;
        case OP_GTE:
            top[-2] = top[-2] >= top[-1] ? 1.0f : 0.0f;
            top--;
            break;
        case OP_EQ:
            top[-2] = top[-2] == top[-1] ? 1.0f : 0.0f;
            top--;
            break;
        case OP_NE:
            top[-2] = top[-2] != top[-1] ? 1.0f : 0.0f;
            top--;
            break;
        case OP_NOT:
            top[-1] = !(top[-1] == 0.0f) ? 0.0f : 1.0f;
            break;
        case FUNC_ABS:
            top[-1] = fabsf(top[-1]);
            break;
        case FUNC_CEIL:
            top[-1] = ceilf(top[-1]);
            break;
        case FUNC_CLAMP:
            top[-3] = fn_80187000_inline2(top[-1], top[-3], top[-2]);
            top -= 2;
            break;
        case FUNC_DEG_TO_RAD:
            top[-1] = top[-1] * d2r;
            break;
        case FUNC_EXP:
            top[-1] = expf(top[-1]);
            break;
        case FUNC_FLOOR:
            top[-1] = floorf(top[-1]);
            break;
        case FUNC_FMOD:
            top[-2] = fmodf(top[-2], top[-1]);
            top--;
            break;
        case FUNC_LOG:
            top[-1] = logf(top[-1]);
            break;
        case FUNC_LOG10:
            top[-2] = log10f(top[-1]);
            break;
        case FUNC_MAX:
        {
            float left = top[-2];
            float right = top[-1];
            if (right <= left) {
                right = left;
            }
            top[-2] = right;
            top--;
        }
            break;
        case FUNC_MIN:
        {
            float left = top[-2];
            float right = top[-1];
            if (right >= left) {
                right = left;
            }
            *--top = right;
        }
            break;
        case FUNC_POW:
            top[-2] = powf(top[-2], top[-1]);
            top--;
            break;
        case FUNC_RAD_TO_DEG:
            top[-1] = top[-1] * r2d;
            break;
        case FUNC_RAND:
            top[-1] = randomFloat(top[-1]);
            break;
        case FUNC_RAND2:
            top[-2] = randomFloat(top[-2], top[-1]);
            top--;
            break;
        case FUNC_SIGN:
            top[-1] = top[-1] == 0.0f ? 0.0f : copysignf(1.0f, top[-1]);
            break;
        case FUNC_SQRT:
            top[-1] = squareRoot(top[-1]);
            break;
        case FUNC_TRUNC:
            top[-1] = (int)top[-1];
            break;
        case FUNC_COS:
            top[-1] = cosf(top[-1]);
            break;
        case FUNC_SIN:
            top[-1] = sinf(top[-1]);
            break;
        case FUNC_TAN:
            top[-1] = tanf(top[-1]);
            break;
        case FUNC_ACOS:
            top[-1] = acosf(top[-1]);
            break;
        case FUNC_ASIN:
            top[-1] = asinf(top[-1]);
            break;
        case FUNC_ATAN:
            top[-1] = atanf(top[-1]);
            break;
        case FUNC_ATAN2:
            top[-2] = atan2f(top[-2], top[-1]);
            top--;
            break;
        case FUNC_COSD:
            top[-1] = cosf(top[-1] * d2r);
            break;
        case FUNC_SIND:
            top[-1] = sinf(top[-1] * d2r);
            break;
        case FUNC_TAND:
            top[-1] = tanf(top[-1] * d2r);
            break;
        case FUNC_ACOSD:
            top[-1] = acosf(top[-1]) * r2d;
            break;
        case FUNC_ASIND:
            top[-1] = asinf(top[-1]) * r2d;
            break;
        case FUNC_ATAND:
            top[-1] = atanf(top[-1]) * r2d;
            break;
        case FUNC_ATAN2D:
            top[-2] = atan2f(top[-2], top[-1]) * r2d;
            top--;
            break;
        case STACK_DUP:
            *top = top[-1];
            top++;
            break;
        case STACK_DROP:
            top--;
            break;
        default:
            return;
        }
    }
}

// 0x801876A4
const char* getOpcodeName(int opcode)
{
    switch (opcode) {
    case END:
        return "END";
    case ERR:
        return "ERR";
    case LOAD_CONST:
        return "LOAD_CONST";
    case LOAD_INPUT:
        return "LOAD_INPUT";
    case LOAD_OUTPUT:
        return "LOAD_OUTPUT";
    case LOAD_VAR:
        return "LOAD_VAR";
    case STORE_OUTPUT:
        return "STORE_OUTPUT";
    case STORE_VAR:
        return "STORE_VAR";
    case CTRL_JMP:
        return "CTRL_JMP";
    case CTRL_JZ:
        return "CTRL_JZ";
    case CTRL_JNZ:
        return "CTRL_JNZ";
    case OP_ADD:
        return "OP_ADD";
    case OP_SUB:
        return "OP_SUB";
    case OP_MUL:
        return "OP_MUL";
    case OP_DIV:
        return "OP_DIV";
    case OP_MOD:
        return "OP_MOD";
    case OP_CROSS:
        return "OP_CROSS";
    case OP_NEG:
        return "OP_NEG";
    case OP_INCR:
        return "OP_INCR";
    case OP_DECR:
        return "OP_DECR";
    case OP_LT:
        return "OP_LT";
    case OP_LTE:
        return "OP_LTE";
    case OP_GT:
        return "OP_GT";
    case OP_GTE:
        return "OP_GTE";
    case OP_EQ:
        return "OP_EQ";
    case OP_NE:
        return "OP_NE";
    case OP_NOT:
        return "OP_NOT";
    case FUNC_ABS:
        return "FUNC_ABS";
    case FUNC_CEIL:
        return "FUNC_CEIL";
    case FUNC_CLAMP:
        return "FUNC_CLAMP";
    case FUNC_DEG_TO_RAD:
        return "FUNC_DEG_TO_RAD";
    case FUNC_EXP:
        return "FUNC_EXP";
    case FUNC_FLOOR:
        return "FUNC_FLOOR";
    case FUNC_FMOD:
        return "FUNC_FMOD";
    case FUNC_LOG:
        return "FUNC_LOG";
    case FUNC_LOG10:
        return "FUNC_LOG10";
    case FUNC_MAX:
        return "FUNC_MAX";
    case FUNC_MIN:
        return "FUNC_MIN";
    case FUNC_POW:
        return "FUNC_POW";
    case FUNC_RAD_TO_DEG:
        return "FUNC_RAD_TO_DEG";
    case FUNC_RAND:
        return "FUNC_RAND";
    case FUNC_RAND2:
        return "FUNC_RAND2";
    case FUNC_SIGN:
        return "FUNC_SIGN";
    case FUNC_SQRT:
        return "FUNC_SQRT";
    case FUNC_TRUNC:
        return "FUNC_TRUNC";
    case FUNC_COS:
        return "FUNC_COS";
    case FUNC_SIN:
        return "FUNC_SIN";
    case FUNC_TAN:
        return "FUNC_TAN";
    case FUNC_ACOS:
        return "FUNC_ACOS";
    case FUNC_ASIN:
        return "FUNC_ASIN";
    case FUNC_ATAN:
        return "FUNC_ATAN";
    case FUNC_ATAN2:
        return "FUNC_ATAN2";
    case FUNC_COSD:
        return "FUNC_COSD";
    case FUNC_SIND:
        return "FUNC_SIND";
    case FUNC_TAND:
        return "FUNC_TAND";
    case FUNC_ACOSD:
        return "FUNC_ACOSD";
    case FUNC_ASIND:
        return "FUNC_ASIND";
    case FUNC_ATAND:
        return "FUNC_ATAND";
    case FUNC_ATAN2D:
        return "FUNC_ATAN2D";
    case STACK_DUP:
        return "STACK_DUP";
    case STACK_DROP:
        return "STACK_DROP";
    }
    return "<unknown>";
}

#include "elem/unk_static88.h"

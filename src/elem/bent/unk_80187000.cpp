#line 2 "c:/ad/jack/src/elem/bent/unk_80187000.cpp"
// A stack machine for float expressions (the opcode names are the strings of fn_801876A4). All
// other names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>

float fn_801940CC(float x);            // random in [0, x) (elem/bent/unk_80194040.cpp)
float fn_8019412C(float lo, float hi);  // random in [lo, hi)

extern float lbl_803BF2F4;  // 0.5f (elem/bent/unk_8018D6C8.cpp)
extern float lbl_803BF300;  // 3.0f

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

static inline float fn_80187000_inline(float x)  // square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float t = e * e;
    float h = e * lbl_803BF2F4;
    e = -(t * x - lbl_803BF300) * h;
    float r = x * e;
    asm("fsel %0,%0,%0,%1" : "+f"(r) : "f"(x));
    return r;
}

static inline float fn_80187000_inline2(float x, float lo, float hi)
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// Runs code: a constant count, the constants (from offset 4) and then the instructions (numVars
// is unused; elem/unk_80158FAC.cpp passes it)
void fn_80187000(const unsigned char* code, const float* inputs, int numInputs, float* outputs, int numOutputs,
                 float* vars, int numVars)
{
    // NON-MATCHING: FUNC_MAX/FUNC_MIN keep the second operand in the result register and skip
    // "b = a" (the original keeps the first and skips "x = b"; a jump around a reversible test
    // becomes fsel). The constants hoisted into f28-f31 are loaded in a different order.
    const float* consts = (const float*)(4 + code);
    const unsigned char* pc = code + code[0] * 4 + 4;
    float stack[32];
    float* sp = stack;
    const float d2r = 0.017453292f;
    const float zero = 0.0f;
    const float r2d = 57.295776f;
    const float one = 1.0f;
    for (;;) {
        switch (*pc++) {
        case END:
        case ERR:
            return;
        case LOAD_CONST:
            *sp++ = consts[*pc++];
            break;
        case LOAD_INPUT:
            *sp++ = inputs[*pc++];
            break;
        case LOAD_OUTPUT:
            *sp++ = outputs[*pc++];
            break;
        case LOAD_VAR:
            *sp++ = vars[*pc++];
            break;
        case STORE_OUTPUT:
            outputs[*pc++] = *--sp;
            break;
        case STORE_VAR:
            vars[*pc++] = *--sp;
            break;
        case CTRL_JMP:
            pc += (signed char)*pc;
            break;
        case CTRL_JZ:
            if (*--sp == zero) {
                pc += (signed char)*pc;
            } else {
                pc++;
            }
            break;
        case CTRL_JNZ:
            if (*--sp != zero) {
                pc += (signed char)*pc;
            } else {
                pc++;
            }
            break;
        case OP_ADD:
            sp[-2] = sp[-2] + sp[-1];
            sp--;
            break;
        case OP_SUB:
            sp[-2] = sp[-2] - sp[-1];
            sp--;
            break;
        case OP_MUL:
            sp[-2] = sp[-2] * sp[-1];
            sp--;
            break;
        case OP_DIV:
            sp[-2] = sp[-2] / sp[-1];
            sp--;
            break;
        case OP_MOD:
            sp[-2] = fmodf(sp[-2], sp[-1]);
            sp--;
            break;
        case OP_CROSS:
            break;
        case OP_NEG:
            sp[-1] = -sp[-1];
            break;
        case OP_INCR:
            sp[-1] = sp[-1] + one;
            break;
        case OP_DECR:
            sp[-1] = sp[-1] - one;
            break;
        case OP_LT:
            sp[-2] = sp[-2] < sp[-1] ? 1.0f : 0.0f;
            sp--;
            break;
        case OP_LTE:
            sp[-2] = sp[-2] <= sp[-1] ? 1.0f : 0.0f;
            sp--;
            break;
        case OP_GT:
            sp[-2] = sp[-2] > sp[-1] ? 1.0f : 0.0f;
            sp--;
            break;
        case OP_GTE:
            sp[-2] = sp[-2] >= sp[-1] ? 1.0f : 0.0f;
            sp--;
            break;
        case OP_EQ:
            sp[-2] = sp[-2] == sp[-1] ? 1.0f : 0.0f;
            sp--;
            break;
        case OP_NE:
            sp[-2] = sp[-2] != sp[-1] ? 1.0f : 0.0f;
            sp--;
            break;
        case OP_NOT:
            sp[-1] = !(sp[-1] == 0.0f) ? 0.0f : 1.0f;
            break;
        case FUNC_ABS:
            sp[-1] = fabsf(sp[-1]);
            break;
        case FUNC_CEIL:
            sp[-1] = ceilf(sp[-1]);
            break;
        case FUNC_CLAMP:
            sp[-3] = fn_80187000_inline2(sp[-1], sp[-3], sp[-2]);
            sp -= 2;
            break;
        case FUNC_DEG_TO_RAD:
            sp[-1] = sp[-1] * d2r;
            break;
        case FUNC_EXP:
            sp[-1] = expf(sp[-1]);
            break;
        case FUNC_FLOOR:
            sp[-1] = floorf(sp[-1]);
            break;
        case FUNC_FMOD:
            sp[-2] = fmodf(sp[-2], sp[-1]);
            sp--;
            break;
        case FUNC_LOG:
            sp[-1] = logf(sp[-1]);
            break;
        case FUNC_LOG10:
            sp[-2] = log10f(sp[-1]);
            break;
        case FUNC_MAX:
        {
            float a = sp[-2];
            float b = sp[-1];
            if (b <= a) {
                b = a;
            }
            sp[-2] = b;
            sp--;
        }
            break;
        case FUNC_MIN:
        {
            float a = sp[-2];
            float b = sp[-1];
            if (b >= a) {
                b = a;
            }
            *--sp = b;
        }
            break;
        case FUNC_POW:
            sp[-2] = powf(sp[-2], sp[-1]);
            sp--;
            break;
        case FUNC_RAD_TO_DEG:
            sp[-1] = sp[-1] * r2d;
            break;
        case FUNC_RAND:
            sp[-1] = fn_801940CC(sp[-1]);
            break;
        case FUNC_RAND2:
            sp[-2] = fn_8019412C(sp[-2], sp[-1]);
            sp--;
            break;
        case FUNC_SIGN:
            sp[-1] = sp[-1] == 0.0f ? 0.0f : copysignf(1.0f, sp[-1]);
            break;
        case FUNC_SQRT:
            sp[-1] = fn_80187000_inline(sp[-1]);
            break;
        case FUNC_TRUNC:
            sp[-1] = (int)sp[-1];
            break;
        case FUNC_COS:
            sp[-1] = cosf(sp[-1]);
            break;
        case FUNC_SIN:
            sp[-1] = sinf(sp[-1]);
            break;
        case FUNC_TAN:
            sp[-1] = tanf(sp[-1]);
            break;
        case FUNC_ACOS:
            sp[-1] = acosf(sp[-1]);
            break;
        case FUNC_ASIN:
            sp[-1] = asinf(sp[-1]);
            break;
        case FUNC_ATAN:
            sp[-1] = atanf(sp[-1]);
            break;
        case FUNC_ATAN2:
            sp[-2] = atan2f(sp[-2], sp[-1]);
            sp--;
            break;
        case FUNC_COSD:
            sp[-1] = cosf(sp[-1] * d2r);
            break;
        case FUNC_SIND:
            sp[-1] = sinf(sp[-1] * d2r);
            break;
        case FUNC_TAND:
            sp[-1] = tanf(sp[-1] * d2r);
            break;
        case FUNC_ACOSD:
            sp[-1] = acosf(sp[-1]) * r2d;
            break;
        case FUNC_ASIND:
            sp[-1] = asinf(sp[-1]) * r2d;
            break;
        case FUNC_ATAND:
            sp[-1] = atanf(sp[-1]) * r2d;
            break;
        case FUNC_ATAN2D:
            sp[-2] = atan2f(sp[-2], sp[-1]) * r2d;
            sp--;
            break;
        case STACK_DUP:
            *sp = sp[-1];
            sp++;
            break;
        case STACK_DROP:
            sp--;
            break;
        default:
            return;
        }
    }
}

const char* fn_801876A4(int op)
{
    switch (op) {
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

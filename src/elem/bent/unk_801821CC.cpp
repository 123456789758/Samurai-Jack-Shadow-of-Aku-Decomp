#line 2 "c:/ad/jack/src/elem/bent/unk_801821CC.cpp"
// Circular list splicing, and box-against-planes tests. All names are placeholders
// (see CLAUDE.md).
#include <new>

// Same layout as the node in elem/bent/circular.cpp
class Class_80182020 {
public:
    Class_80182020* next;
    Class_80182020* prev;
};

class Class_8018227C_Vec {
public:
    Class_8018227C_Vec() {}
    Class_8018227C_Vec(const Class_8018227C_Vec& o)
    {
        unk0[0] = o.unk0[0];
        unk0[1] = o.unk0[1];
        unk0[2] = o.unk0[2];
    }
    float& operator[](int i) { return unk0[i]; }
    const float& operator[](int i) const { return unk0[i]; }

    float unk0[3];
};

static inline float fn_8018227C_inline(const Class_8018227C_Vec& a, const Class_8018227C_Vec& b)
{
    return a.unk0[0] * b.unk0[0] + a.unk0[1] * b.unk0[1] + a.unk0[2] * b.unk0[2];
}

struct Struct_8018227C_Plane {
    Class_8018227C_Vec unk0;
    float unkC;
};

struct Struct_8018227C_Planes {
    Struct_8018227C_Plane unk0[16];
    int unk100;
};

struct Struct_8018227C_Box {
    Class_8018227C_Vec unk0;  // min
    Class_8018227C_Vec unkC;  // max
};

// Moves node in front of list
void fn_801821CC(Class_80182020* list, Class_80182020* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->next = list;
    node->prev = list->prev;
    list->prev->next = node;
    list->prev = node;
}

// Moves node behind list
void fn_80182200(Class_80182020* list, Class_80182020* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->prev = list;
    node->next = list->next;
    list->next->prev = node;
    list->next = node;
}

void fn_80182234(Class_80182020* list, Class_80182020* node)
{
    list->next->prev = node->prev;
    node->prev->next = list->next;
    node->prev = list;
    list->next = node;
}

void fn_80182258(Class_80182020* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->next = node;
    node->prev = node;
}

// 0 if the box is completely behind one of the planes
int fn_8018227C(const Struct_8018227C_Planes* planes, const Struct_8018227C_Box* box)
{
    const Class_8018227C_Vec& lo = box->unk0;
    const Class_8018227C_Vec& hi = box->unkC;
    for (int i = 0; i < planes->unk100; i++) {
        const Struct_8018227C_Plane& plane = planes->unk0[i];
        Class_8018227C_Vec v;
        v[0] = plane.unk0[0] < 0.0f ? lo[0] : hi[0];
        v[1] = plane.unk0[1] < 0.0f ? lo[1] : hi[1];
        v[2] = plane.unk0[2] < 0.0f ? lo[2] : hi[2];
        Class_8018227C_Vec n = plane.unk0;
        if (fn_8018227C_inline(n, v) + plane.unkC < 0.0f) {
            return 0;
        }
    }
    return 1;
}

// 0 unless the box is completely in front of all planes
int fn_80182360(const Struct_8018227C_Planes* planes, const Struct_8018227C_Box* box)
{
    // NON-MATCHING: the original hoists all six box loads out of the loop; here the copy of the
    // max corner still loads y and z inside it
    for (int i = 0; i < planes->unk100; i++) {
        const Struct_8018227C_Plane& plane = planes->unk0[i];
        Class_8018227C_Vec v;
        Class_8018227C_Vec lo = box->unk0;
        Class_8018227C_Vec hi = box->unkC;
        if (plane.unk0[0] > 0.0f) {
            v[0] = lo[0];
        } else {
            v[0] = hi[0];
        }
        if (plane.unk0[1] > 0.0f) {
            v[1] = lo[1];
        } else {
            v[1] = hi[1];
        }
        if (plane.unk0[2] > 0.0f) {
            v[2] = lo[2];
        } else {
            v[2] = hi[2];
        }
        Class_8018227C_Vec n = plane.unk0;
        if (fn_8018227C_inline(n, v) + plane.unkC < 0.0f) {
            return 0;
        }
    }
    return 1;
}

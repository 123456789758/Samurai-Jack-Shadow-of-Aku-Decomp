#ifndef ELEM_TWIG_RESTYPE_H
#define ELEM_TWIG_RESTYPE_H
// Resource type registration (fn_8017260C is in elem/twig/Resource.cpp). Most engine files call it
// from their static initializer, once per resource type whose header they include, in include
// order: 'surf' (0x21, 0x80), 'gshd' (9, 0x20), 'rdms' (0x22, 0x20), 'tern' (6, 0x20),
// 'wave' (5, 0x20), 'sdta' (1, 0x20), 'ndbg' (4, 0x20), 'node' (0x85, 0x20), 'levl' (0x23, 0x20),
// 'bmsh' (0x12, 0x20), 'body' (0x1B, 0x20), 'banm' (0xF, 0x20), 'minf' (1, 8);
// `build/matchkit/restypes.py <unit>` lists a unit's registrations from the asm.
// The original has no storage for it (no .sbss byte per registration): the registration object
// has size 0, which GCC gives a class whose only member is a zero-length array (a GNU
// extension; the object becomes `.lcomm name,0`). All names are placeholders (see CLAUDE.md).

void fn_8017260C(unsigned long tag, int a, int b);

class Class_8017260C_Reg {
public:
    Class_8017260C_Reg(unsigned long tag, int a, int b) { fn_8017260C(tag, a, b); }

    char unk0[0];
};

#define ELEM_RESTYPE_CAT2(a, b) a##b
#define ELEM_RESTYPE_CAT(a, b) ELEM_RESTYPE_CAT2(a, b)
#define ELEM_RESTYPE(tag, a, b) static Class_8017260C_Reg ELEM_RESTYPE_CAT(lbl_restype_, __LINE__)(tag, a, b)

#endif

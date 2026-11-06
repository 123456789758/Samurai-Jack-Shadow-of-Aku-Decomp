#line 2 "c:/ad/jack/src/elem/bent/packablepool.cpp"
// See packablepool.h. Class names and the members are placeholders (see CLAUDE.md); make comes
// from __FUNCTION__.
#include <new>
#include <string.h>
#include "elem/bent/memdebug.h"
#include "elem/bent/unk_80180B00.h"

void* operator new[](size_t size, const char* file, int line);

#include "elem/bent/packablepool.h"

// Calls go to the first copy of this helper in the link (elem/mud/ResourceFile.cpp); this file's
// own copy is at its end.
extern "C" int fn_8013C274(int x, int align);

static inline int fn_8018CF24_inline(int size)
{
    return fn_8013C274(size, 32);
}

static inline Class_8018C888_Block* fn_8018C888_inline(Class_80182020* node)
{
    return static_cast<Class_8018C888_Block*>(node);
}

Class_8018C888::Class_8018C888(int size, int count) : unk18(count + 1), unk30(0)
{
    unk8 = unk4 = fn_8013C274(size, 32);
    unkC = (char*)fn_8018BA84(32, unk8);
    unk10 = 0;
    unk14 = 0;
    Class_8018C888_Block* block = unk18.fn_80182020_inline();
    block->fn_8018C64C(unkC, unk8);
    block->unk2C = 0;
    fn_801821CC(&unk28, block);
    unk30 = unk28.begin();
}

Class_8018C888_Block* Class_8018C888::fn_8018CA40(int size)
{
    size = fn_8013C274(size, 32);
    if (unk18.empty()) {
        fn_8018CD94();
        if (unk18.empty()) {
            return 0;
        }
    }
    if (size + unk10 > unk8) {
        fn_8018D1AC();
        return 0;
    }
    for (;;) {
        Class_8018C888_It<Class_8018C888_Block> it = unk30;
        do {
            int n;
            if (it->unk2C == 0 && (n = it->unkC) >= size) {
                if (n > size) {
                    Class_8018C888_Block* rest = unk18.fn_80182020_inline();
                    rest->fn_8018C64C((char*)it->unk8 + size, n - size);
                    rest->unk2C = 0;
                    it->fn_8018C64C(it->unk8, size);
                    fn_80182200(&*it, rest);
                }
                it->unk2C = 1;
                unk30 = it;
                ++unk30;
                if (unk30 == unk28.end()) {
                    unk30 = unk28.begin();
                }
                unk10 += size;
                if (unk10 > unk14) {
                    unk14 = unk10;
                }
                return it.operator->();
            }
            ++it;
            if (it == unk28.end()) {
                it = unk28.begin();
            }
        } while (it != unk30);
        fn_8018CD94();
    }
}

void Class_8018C888::fn_8018CC58(Class_8018C888_Block* block)
{
    block->fn_8018BF70(2);
    int size = block->unkC;
    unk10 -= size;
    if (block != fn_8018C888_inline(unk28.next)) {
        Class_80182020& node = *block;
        Class_8018C888_Block* prev = fn_8018C888_inline(node.prev);
        if (prev->unk2C == 0) {
            prev->fn_8018C64C(prev->unk8, prev->unkC + block->unkC);
            fn_801821CC(&unk18, block);
            block = prev;
        }
    }
    if (block != fn_8018C888_inline(unk28.prev)) {
        Class_80182020& node = *block;
        Class_8018C888_Block* next = fn_8018C888_inline(node.next);
        if (next->unk2C == 0) {
            block->fn_8018C64C(block->unk8, block->unkC + next->unkC);
            fn_801821CC(&unk18, next);
        }
    }
    block->unk2C = 0;
    unk30 = unk28.begin();
}

void Class_8018C888::fn_8018CD94()
{
    char* p = unkC;
    for (Class_8018C888_It<Class_8018C888_Block> it = unk28.begin(); it != unk28.end();) {
        Class_8018C888_It<Class_8018C888_Block> next = it;
        ++next;
        if (it->unk2C != 0) {
            if (it->unk8 != p) {
                bool released = it->unk0 == 0;
                it->fn_8018BF70(2);
                memmove(p, it->unk8, it->unkC);
                it->fn_8018C64C(p, it->unkC);
                if (released) {
                    it->fn_8018BE6C();
                }
            }
            p += it->unkC;
        } else {
            fn_801821CC(&unk18, it.operator->());
        }
        it = next;
    }
    int rest = unk8 - (p - unkC);
    if (rest != 0) {
        Class_8018C888_Block* block = unk18.fn_80182020_inline();
        block->fn_8018C64C(p, rest);
        block->unk2C = 0;
        fn_801821CC(&unk28, block);
    }
    unk30 = unk28.end();
    --unk30;
}

char* Class_8018C888::fn_8018CF24(int size)
{
    size = fn_8018CF24_inline(size);
    Class_8018C888_List<Class_8018C888_Block>* list = &unk28;
    Class_8018C888_Block* block = list->fn_8018CF24_inline();
    if (block->unk2C != 0 || block->fn_8018C5B0_inline3() < size) {
        fn_8018CD94();
        block = list->fn_8018CF24_inline();
        if (block->unk2C != 0 || block->fn_8018C5B0_inline3() < size) {
            return 0;
        }
    }
    block->fn_8018C64C(block->fn_8018C5B0_inline2(), block->fn_8018C5B0_inline3() - size);
    unk8 -= size;
    return block->fn_8018CF24_inline5();
}

Class_8018C888::~Class_8018C888()
{
    fn_8018BAD8(unkC);
}

Class_8018C888* Class_8018C888::make(int size, int count)
{
#line 103
    ELEM_SCOPE();
    return new Class_8018C888(size, count);
}

void Class_8018C888::fn_8018D1AC() {}

int fn_8018D1B0(int x, int align)
{
    return (x + align - 1) & -align;
}

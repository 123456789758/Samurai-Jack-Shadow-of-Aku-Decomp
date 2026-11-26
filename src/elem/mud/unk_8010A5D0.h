#ifndef ELEM_MUD_UNK_8010A5D0_H
#define ELEM_MUD_UNK_8010A5D0_H
// The debug menus (elem/mud/unk_8010A5D0.cpp): reference-counted items that hold items, pages (an
// item drawn in a window of its own, with a selection) and the stack of open pages. All names are
// placeholders (see CLAUDE.md).
#include <vector>
#include "elem/unk_801960B8_list.h"

// Reference counted, deleted through the virtual destructor (its vtable is at 0x80228978)
class Class_80107B24 {
public:
    Class_80107B24() : unk0(0) {}
    virtual ~Class_80107B24() {}

    int unk0;  // references
};

template <class T>
class Class_80107B24_Ref {
public:
    Class_80107B24_Ref(T* p) : unk0(p)
    {
        if (unk0) {
            unk0->Class_80107B24::unk0++;
        }
    }
    Class_80107B24_Ref(const Class_80107B24_Ref& o) : unk0(o.unk0)
    {
        if (unk0) {
            unk0->Class_80107B24::unk0++;
        }
    }
    ~Class_80107B24_Ref()
    {
        T* p = unk0;
        if (p && --p->Class_80107B24::unk0 == 0) {
            delete p;
        }
        unk0 = 0;
    }
    Class_80107B24_Ref& operator=(const Class_80107B24_Ref& o)
    {
        T* p = o.unk0;
        if (unk0 != p) {
            if (p) {
                p->Class_80107B24::unk0++;
            }
            T* q = unk0;
            if (q && --q->Class_80107B24::unk0 == 0) {
                delete q;
            }
            unk0 = p;
        }
        return *this;
    }
    Class_80107B24_Ref& operator=(T* p)
    {
        if (unk0 != p) {
            if (p) {
                p->Class_80107B24::unk0++;
            }
            T* q = unk0;
            if (q && --q->Class_80107B24::unk0 == 0) {
                delete q;
            }
            unk0 = p;
        }
        return *this;
    }
    T* operator->() const { return unk0; }

    T* unk0;
};

template <class T>
inline bool operator==(const Class_80107B24_Ref<T>& a, const Class_80107B24_Ref<T>& b)
{
    return a.unk0 == b.unk0;
}

template <class T>
inline bool operator==(const Class_80107B24_Ref<T>& a, T* const& b)
{
    return a.unk0 == b;
}

class Class_8010DED8;
class Class_8010AC9C;

// An item's name
struct Struct_8010DA44 {
    char unk0[0x64];
};

typedef void (*Func_8010DED8)(Class_8010DED8* item);  // called with the item and its data

// An item. Its list base holds the pages' weak pointers to it (their selection).
class Class_8010DED8 : public Class_80107B24, public Class_801960B8_List {
public:
    Class_8010DED8();
    Class_8010DED8(const char* name);  // fn_8010DF38
    Class_8010DED8(char* name);        // fn_8010DFD0
    virtual ~Class_8010DED8() {}
    virtual Class_8010AC9C* fn_8010DA18();  // the page it is, if it is one
    virtual int fn_8010DAC0();              // whether it can be selected
    virtual void fn_8010E2F4();              // chosen
    virtual void fn_8010E328(int a);         // (un)highlighted
    virtual void fn_8010DAC8();
    virtual void fn_8010E378();              // update (with its items)
    virtual int fn_v07(int open);

    void fn_8010A5D0();                       // removes the items
    void fn_8010A660(Class_8010DED8* item);   // adds an item
    Class_8010DED8* fn_8010A908(const char* fmt, ...);  // adds an item with that text
    Class_8010DED8* fn_8010AA38(const char* fmt, ...);  // sets the name
    int fn_8010AAE8(const float* pos, const struct Struct_8010AC9C_Style* style, int skip, int n);  // draws
    Class_8010DED8* fn_8010DA10() const;      // parent
    int fn_8010DA20() const;                  // number of items
    Class_8010DED8* fn_8010DA34(int i) const;
    Class_8010DED8& fn_8010DA44(const Struct_8010DA44& name);
    char* fn_8010DA98();                      // name
    void fn_8010DAA0(int c);
    void fn_8010DAA8(int c);
    void fn_8010DAB0(Func_8010DED8 f, int data);
    int fn_8010DACC() const;                  // open
    void fn_8010DAD4();                       // opens it
    int fn_8010DB1C();                        // closes it
    int fn_8010DB68();                        // toggles it
    void fn_8010E068();                       // sorts the items
    void fn_8010E09C(int first, int last);    // sorts some of them
    int fn_8010E0DC();                        // number of lines from here on
    Class_8010DED8* fn_8010E120();            // the next line
    Class_8010DED8* fn_8010E170();            // the previous line
    Class_8010DED8* fn_8010E1A8(Class_8010DED8* item);  // the line after an item's
    Class_8010DED8* fn_8010E21C(Class_8010DED8* item);  // the line before an item
    Class_8010DED8* fn_8010E274();            // its last line
    int fn_8010E28C();                        // its line
    Class_8010AC9C* fn_8010E484();            // the page it is on
    Class_8010AC9C* fn_8010E4E0();            // the root page

    Class_8010DED8* unkC;  // parent
    std::vector<Class_80107B24_Ref<Class_8010DED8> > unk10;
    char unk20[0x64];   // name
    int unk84;          // color
    int unk88;          // its fixed color, or -1
    Func_8010DED8 unk8C;  // called when chosen
    int unk90;          // its data
    int unk94;          // open
};

Class_8010DED8* fn_8010DBEC(int c);
Class_8010DED8* fn_8010DC24(int c, int fixed);
Class_8010DED8* fn_8010DC68(int c, Func_8010DED8 f, int data);
Class_8010DED8* fn_8010DCB4(int c, int fixed, Func_8010DED8 f, int data);
void fn_8010E3FC(Class_8010DED8* item);  // opens a submenu

struct Struct_8010AC9C_Color {
    Struct_8010AC9C_Color() {}

    float unk0;
    float unk4;
    float unk8;
    float unkC;
};

class Class_800FFE88;

struct Struct_8010AC9C_Style {
    Struct_8010AC9C_Color unk0[8];  // by item color: 4 background, 5 frame
    float unk80;  // margins
    float unk84;
    Class_800FFE88* unk88;  // font
    float unk8C;
    float unk90;
    float unk94;  // indent, in spaces
    float unk98;
};

class Class_8010C294;  // the stack of open pages
// What a page's pad handler gets each frame (Class_8010AC9C::fn_8010B454)
struct Struct_8010B454_Pad {
    float unk0;  // the frame time
    float unk4;  // stick x
    float unk8;  // stick y
    int unkC;    // choose pressed
    int unk10;   // back pressed
    int unk14;   // up held
    int unk18;   // down held
};

typedef void (*Func_8010E56C)(const Struct_8010B454_Pad* pad, int data);

// A page: a menu shown in a window of its own
class Class_8010AC9C : public Class_8010DED8 {
public:
    Class_8010AC9C();
    virtual ~Class_8010AC9C() {}
    virtual Class_8010AC9C* fn_8010DA18() { return this; }
    virtual int fn_8010DAC0() { return 0; }

    void fn_8010AEF4();            // draws it
    void fn_8010B454(float dt);    // reads the pad
    void fn_8010B9C8(int n);       // moves the selection
    void fn_8010BD28(Class_80107B24_Ref<Class_8010DED8> item);  // scrolls to an item
    void fn_8010E548(const char* title);
    void fn_8010E56C(Func_8010E56C f, int data);
    void fn_8010E578();

    Struct_8010AC9C_Style unk98;
    int unk134;    // state
    float unk138;  // repeat timer
    Class_801960B8_Ref<Class_8010DED8> unk13C;  // the selection
    int unk144;    // its line
    int unk148;    // the first line shown
    std::vector<Class_80107B24_Ref<Class_8010DED8> > unk14C;  // to scroll to
    int unk15C;    // lines per page
    Func_8010DED8 unk160;  // called when it's closed, with unk164
    int unk164;
    Func_8010E56C unk168;  // reads the pad instead, with unk16C
    int unk16C;
    Class_8010C294* unk170;  // the stack it is on
    char unk174[0x4];
};

// The open pages
class Class_8010C294 {
public:
    void fn_8010BFCC(Class_80107B24_Ref<Class_8010AC9C> page);  // opens a page
    void fn_8010C294(Class_80107B24_Ref<Class_8010AC9C> page);  // closes it
    void fn_8010C430(float dt);
    void fn_8010C4DC();
    void fn_8010E588();  // closes the top one

    std::vector<Class_80107B24_Ref<Class_8010AC9C> > unk0;
};

#endif

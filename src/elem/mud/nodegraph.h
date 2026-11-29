#ifndef ELEM_MUD_NODEGRAPH_H
#define ELEM_MUD_NODEGRAPH_H
#pragma interface
#include <vector>
#include <map>
// The node graph and its nodes (elem/mud/nodegraph.cpp); the virtual functions' parameters are
// mostly unknown. The names that are known come from asserts and profiler scopes; all others are
// placeholders (see CLAUDE.md).

class Class_80110DEC;

struct Struct_80110F74;  // what an init gets

struct Struct_8010EB24 {  // a read cursor
    const char* unk0;
    const char* unk4;  // end
};

// The type of a node (in the graph resource). Offsets are self-relative; 1 means none.
struct Struct_80110DEC_Type {
    int unk0;   // the type name
    int unk4;   // the node's name
    int unk8;   // the attributes' initial values
    int unkC;   // the string attributes and the names of the last attributes
    int unk10;  // outputs (an array)
    unsigned short unk14;  // number of attributes
    unsigned short unk16;  // number of outputs
    int unk18;  // inputs (a list)
    int unk1C;  // the attribute that names a linked node, or -1
    unsigned char unk20[0x32];
    char unk52;
};

// The graph resource
struct Struct_8011127C_Def {
    int unk0;   // number of nodes
    int unk4;   // the nodes' types (an array of offsets)
    char unk8[0x4];
    int unkC;   // number of nodes whose state is saved
    int unk10;  // their indices
    int unk14;  // number of named nodes
    int unk18;  // their indices and names
    int unk1C;  // the debug info
};

// A named node of the graph
struct Struct_8011127C_Name {
    const char* unk0;
    Class_80110DEC* unk4;
};

// What a graph allocates its nodes and arrays from
class Class_80111804 {
public:
    virtual void* fn_v01(unsigned long size);
    virtual void fn_v02();
    virtual void fn_v03(void* p);  // frees
};

#include "elem/unk_801960B8_list.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/unk_80107BB0.h"

// The graph's map (a map with no constructor of its own: its synthesized one is out of line)
class Class_801119A4 : public std::map<int, int> {
};

// The graph: a timer task, with the list of its nodes' Lua handles as a second base
class Class_8011127C : public Class_80191558, public Class_801960B8_List {
public:
    Class_8011127C(Class_80192DE8* mgr, int priority);
    virtual ~Class_8011127C();     // fn_8010ED10
    virtual void fn_801916B8();    // fn_801112FC: update
    virtual void* fn_80110CDC();   // the instance data, if it's an instance

    int init(const Struct_8011127C_Def* def, Struct_8010EB24* state, const Class_80107BB0_Vec4& cells,
             int a, Class_80111804* alloc);
    void fn_8010F35C();                         // frees the nodes
    void fn_8010F48C(std::vector<char>& out);   // saves the nodes' state
    int fn_8010F7CC(Struct_8010EB24& in);       // loads it
    void updateNodegraph();
    void fn_8010FBC0(unsigned long flags);      // clears flags
    void fn_80110C78(int id);                   // marks a node dirty
    void fn_80110CA8();
    int fn_80110CB4() const;
    const Struct_8011127C_Def* fn_80110CBC() const;
    unsigned long fn_80110CCC() const;
    std::map<int, int>* fn_80110CD4();
    const char* fn_80110CE4(Class_80110DEC* n);  // a node's name, or "NULL"
    const char* fn_80110D18(int id);
    Class_80111804* fn_80110D50() const;
    int fn_80111360() const;                // number of nodes
    Class_80110DEC* fn_80111374(int id);    // a node by its index
    Class_80110DEC* fn_80111384(int id);
    void fn_80111394(const void* arg);
    const char* fn_80111410();              // name
    Class_80110DEC* fn_8011144C(const char* name);  // a node by name
    int fn_801114BC(const char* name);
    Class_80110DEC* fn_80111554(const char* name);  // a node whose name contains that
    void fn_801115E0(unsigned long flags);  // sets flags
    Class_80110DEC* fn_80111634(const char* name);  // a named node
    class Class_8011BA24* fn_801116B4(const char* name);
    const struct Struct_8011175C* getDebugGraph();  // fn_8011175C: the names and source, if loaded

    Class_80110DEC** unk1C;  // the nodes
    Class_80110DEC** unk20;  // their end
    unsigned long unk24;     // flags
    int unk28;               // number of named nodes
    Struct_8011127C_Name* unk2C;
    const Struct_8011127C_Def* unk30;  // the resource
    int unk34;               // up to date
    char unk38[0x4];
    unsigned long* unk3C;    // a bit per node: dirty
    float* unk40;            // the attribute values
    Class_80111804* unk44;   // the allocator
    Class_801119A4 unk48;
};

// A node's fn_801109DC returns it as a transform node (elem/mud/unk_80116DBC.h), or null
class Class_800FD1E0;
class Class_8011BA24;

// A node. GCC 2.95 puts the vtable pointer after the data: 0x18.
class Class_80110DEC {
public:
    Class_80110DEC();
    virtual ~Class_80110DEC();
    virtual int fn_80110F74(Struct_80110F74* ctx);  // init
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_8010E930(std::vector<char>& out);   // saves its state
    virtual int fn_8010EB24(Struct_8010EB24& in);        // loads it
    virtual void fn_v06(unsigned long flags) = 0;  // update
    virtual void fn_801109C0(const void* arg);
    virtual int fn_801109C4();
    virtual int fn_801109CC();
    virtual int fn_801109D4();
    virtual Class_8011BA24* fn_801109DC();
    virtual int fn_801109E4();
    virtual int fn_801109EC();
    virtual int fn_801109F4();
    virtual int fn_801109FC();
    virtual int fn_80110A04();
    virtual int fn_80110A0C();
    virtual int fn_80110A14();
    virtual int fn_80110A1C();
    virtual int fn_80110A24();
    virtual int fn_80110A2C();
    virtual int fn_80110A34();

    Class_8011127C* fn_80110958() const;
    void* fn_80110960() const;
    Struct_80110DEC_Type* fn_80110968() const;
    float* fn_80110970(int i);
    const float* fn_80110980(int i) const;
    float fn_80110990(int i) const;
    float& fn_801109A0(int i);
    const float& fn_801109B0(int i) const;
    int fn_80110A3C();
    int fn_80110A70();
    Class_8011BA24* fn_80110AA4();
    int fn_80110AD8();
    int fn_80110B0C();
    int fn_80110B40();
    int fn_80110B74();
    int fn_80110BA8();
    int fn_80110BDC();
    int fn_80110C10();
    int fn_80110C44();
    unsigned short fn_80110CC4() const;            // index
    void fn_80110D58(unsigned long flags);         // marks it dirty
    void fn_80110D9C(int i, float v);
    void fn_80110DAC(int i);
    void fn_80110DCC(int i);
    const char* fn_80110E50();                     // name
    void fn_80110E60();                            // resets the attributes
    void fn_80110EA8(const float* values, int nValues);
    float* fn_80110F38(int* n);
    int fn_80110F84(int attr, float v);            // whether the value is valid
    void fn_80111008(int attr, float v);           // sets an attribute
    int fn_801110B4(unsigned char attr);           // whether an output reads it
    int numAttributes() const;                     // fn_80111118
    int fn_80111124(const char* name);             // an attribute's index, or -1
    const char* fn_801111F0(int attr);             // an attribute's name
    const char* fn_8010EC44(const char* name);     // a string attribute

    Class_8011127C* unk0;          // graph
    int unk4;                      // index
    float* unk8;                   // attribute values
    unsigned long unkC;            // dirty flags
    void* unk10;
    Struct_80110DEC_Type* unk14;   // type
};

// The header's inline functions; nodegraph.cpp emits them all (#pragma implementation). Files
// that include this header have an unreferenced "NULL" string right after "bad_alloc": the one of
// fn_80110CE4.

inline Class_8011127C* Class_80110DEC::fn_80110958() const { return unk0; }
inline void* Class_80110DEC::fn_80110960() const { return unk10; }
inline Struct_80110DEC_Type* Class_80110DEC::fn_80110968() const { return unk14; }
inline float* Class_80110DEC::fn_80110970(int i) { return &unk8[i]; }
inline const float* Class_80110DEC::fn_80110980(int i) const { return &unk8[i]; }
inline float Class_80110DEC::fn_80110990(int i) const { return unk8[i]; }
inline float& Class_80110DEC::fn_801109A0(int i) { return unk8[i]; }
inline const float& Class_80110DEC::fn_801109B0(int i) const { return unk8[i]; }
inline void Class_80110DEC::fn_801109C0(const void* arg) {}
inline int Class_80110DEC::fn_801109C4() { return 0; }
inline int Class_80110DEC::fn_801109CC() { return 0; }
inline int Class_80110DEC::fn_801109D4() { return 0; }
inline Class_8011BA24* Class_80110DEC::fn_801109DC() { return 0; }
inline int Class_80110DEC::fn_801109E4() { return 0; }
inline int Class_80110DEC::fn_801109EC() { return 0; }
inline int Class_80110DEC::fn_801109F4() { return 0; }
inline int Class_80110DEC::fn_801109FC() { return 0; }
inline int Class_80110DEC::fn_80110A04() { return 0; }
inline int Class_80110DEC::fn_80110A0C() { return 0; }
inline int Class_80110DEC::fn_80110A14() { return 0; }
inline int Class_80110DEC::fn_80110A1C() { return 0; }
inline int Class_80110DEC::fn_80110A24() { return 0; }
inline int Class_80110DEC::fn_80110A2C() { return 0; }
inline int Class_80110DEC::fn_80110A34() { return 0; }
inline int Class_80110DEC::fn_80110A3C() { return fn_801109CC(); }
inline int Class_80110DEC::fn_80110A70() { return fn_801109D4(); }
inline Class_8011BA24* Class_80110DEC::fn_80110AA4() { return fn_801109DC(); }
inline int Class_80110DEC::fn_80110AD8() { return fn_801109E4(); }
inline int Class_80110DEC::fn_80110B0C() { return fn_801109EC(); }
inline int Class_80110DEC::fn_80110B40() { return fn_801109F4(); }
inline int Class_80110DEC::fn_80110B74() { return fn_801109FC(); }
inline int Class_80110DEC::fn_80110BA8() { return fn_80110A04(); }
inline int Class_80110DEC::fn_80110BDC() { return fn_80110A0C(); }
inline int Class_80110DEC::fn_80110C10() { return fn_80110A14(); }
inline int Class_80110DEC::fn_80110C44() { return fn_80110A34(); }

inline void Class_8011127C::fn_80110C78(int id)
{
    unk3C[id >> 5] |= 1 << (id & 31);
    unk34 = 0;
}

inline void Class_8011127C::fn_80110CA8() { unk34 = 1; }
inline int Class_8011127C::fn_80110CB4() const { return unk34; }
inline const Struct_8011127C_Def* Class_8011127C::fn_80110CBC() const { return unk30; }
inline unsigned short Class_80110DEC::fn_80110CC4() const { return unk4; }
inline unsigned long Class_8011127C::fn_80110CCC() const { return unk24; }
inline std::map<int, int>* Class_8011127C::fn_80110CD4() { return &unk48; }
inline void* Class_8011127C::fn_80110CDC() { return 0; }
inline const char* Class_8011127C::fn_80110CE4(Class_80110DEC* n) { return n ? n->fn_80110E50() : "NULL"; }
inline const char* Class_8011127C::fn_80110D18(int id) { return fn_80110CE4(fn_80111384(id)); }
inline Class_80111804* Class_8011127C::fn_80110D50() const { return unk44; }

// Marks the node dirty
inline void Class_80110DEC::fn_80110D58(unsigned long flags)
{
    unkC |= flags;
    Class_8011127C* g = unk0;
    g->unk3C[unk4 >> 5] |= 1 << (unk4 & 31);
    g->unk34 = 0;
}

inline void Class_80110DEC::fn_80110D9C(int i, float v) { unk8[i] = v; }
inline void Class_80110DEC::fn_80110DAC(int i) { unk8[i] += 1.0f; }
inline void Class_80110DEC::fn_80110DCC(int i) { unk8[i] -= 1.0f; }

#endif

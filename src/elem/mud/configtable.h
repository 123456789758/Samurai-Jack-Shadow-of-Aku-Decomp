#ifndef ELEM_MUD_CONFIGTABLE_H
#define ELEM_MUD_CONFIGTABLE_H
// A Lua configuration table (elem/mud/configtable.cpp, which declares the class itself). All
// names are placeholders (see CLAUDE.md).

struct lua_State;

class Class_800FBE84 {
public:
    Class_800FBE84();  // the globals
    Class_800FBE84(lua_State* L, int stkid);  // the table at stkid, which is the top
    Class_800FBE84(const char* path);  // a table in the globals
    Class_800FBE84(const Class_800FBE84& t, const char* path);  // a table in t
    ~Class_800FBE84();
    int fn_800FBD6C(const char* path);  // goes down a dotted path of tables
    void fn_800FC078();  // the globals
    int fn_800FC0D4(const char* path);  // a table in the globals
    int fn_800FC140(const char* key, int def);
    float fn_800FC214(const char* key, float def);
    // A whole number read as a float (the default is converted at run time, through a register)
    int fn_800FBE84_inline(const char* key, int def) { return (int)fn_800FC214(key, def); }
    // A float with a whole-number default (jackmain/species.cpp)
    float fn_800FBE84_inline2(const char* key, int def) { return fn_800FC214(key, def); }
    const char* fn_800FC2A4(const char* key, const char* def);
    int fn_800FC338();
    int fn_800FC3C4(int i);  // 0 none, 1 string, 2 number, 3 boolean, 4 table
    int fn_800FC48C(int i, int def);
    float fn_800FC51C(int i, float def);
    const char* fn_800FC5A4(int i, const char* def);

    int unk0;  // registry reference

private:
    Class_800FBE84(const Class_800FBE84&);  // not copied (declared only)
};

#endif

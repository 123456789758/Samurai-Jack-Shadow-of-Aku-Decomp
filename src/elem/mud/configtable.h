#ifndef ELEM_MUD_CONFIGTABLE_H
#define ELEM_MUD_CONFIGTABLE_H
// The file name is made up (the original's isn't known).
// A Lua configuration table (elem/mud/configtable.cpp, which declares the class itself)

struct lua_State;

class ConfigTable {
public:
    ConfigTable();  // the globals
    ConfigTable(lua_State* L, int stkid);  // the table at stkid, which is the top (stkid: real (assert))
    ConfigTable(const char* path);  // a table in the globals
    ConfigTable(const ConfigTable& parent, const char* path);  // a table in parent
    ~ConfigTable();
    int descend(const char* path);  // down a dotted path of tables; 0 if one is missing
    void setGlobals();
    int setGlobalTable(const char* path);
    int getBool(const char* key, int def);
    float getFloat(const char* key, float def);
    // A whole number read as a float (the default is converted at run time, through a register)
    int getInt(const char* key, int def) { return (int)getFloat(key, def); }
    // A float with a whole-number default (jackmain/species.cpp)
    float getFloatFromInt(const char* key, int def) { return getFloat(key, def); }
    const char* getString(const char* key, const char* def);
    int getSize();  // the number of entries
    int getType(int index);  // 0 none, 1 string, 2 number, 3 boolean, 4 table
    int getBoolAt(int index, int def);
    float getFloatAt(int index, float def);
    const char* getStringAt(int index, const char* def);

    /* 0x00 */ int mRef;  // the table's registry reference

private:
    ConfigTable(const ConfigTable&);  // not copied (declared only)
};

#endif

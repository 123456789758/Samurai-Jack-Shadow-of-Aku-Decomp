#line 2 "c:/ad/jack/src/elem/mud/luanodes.cpp"
// The file name is made up (the original's isn't known).
// Lua access to nodes (userdata handles with __index/__newindex/__gc/__tostring) and the Lua
// script node.
#include "elem/macros.h"
#include <new>
#include "elem/mud/elua.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'u', 'a', '!'), 0, 4);

// A node type (elem/nodetypeinfo.cpp)
class NodeTypeInfo {
public:
    int* findAttribute(const char* name) const;  // an attribute by name
};
int startScriptRef(TaskManager* manager, int priority, int ref);  // elem/mud/luacoroutine.cpp

// A node's Lua handle: it is in the graph's list until the graph goes away
class NodeHandle : public RefLink {
public:
    NodeHandle()
    {
        mList = 0;
        mNext = 0;
    }
    void relink(RefList* list)
    {
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
        if (list) {
            mList = list;
            mNext = list->mFirst;
            list->mFirst = this;
        } else {
            mList = 0;
            mNext = 0;
        }
    }
    NodeGraph* getGraph()  // 0 once the graph is gone
    {
        RefList* list = mList;
        return static_cast<NodeGraph*>(list);
    }

    /* 0x08 */ int mIndex;  // the node's index in the graph
};

static int s_handleMetatable = LUA_NOREF;

static int handleToString(lua_State* L);
static int handleIndex(lua_State* L);
static int handleNewIndex(lua_State* L);
static int handleGc(lua_State* L);

// 0x80108FD0
// Pushes a handle to the node
void pushNodeHandle(lua_State* L, Node* node)
{
    if (s_handleMetatable == LUA_NOREF) {
        lua_newtable(L);
        lua_pushstring(L, "__tostring");
        lua_pushcfunction(L, handleToString);
        lua_settable(L, -3);
        lua_pushstring(L, "__index");
        lua_pushcfunction(L, handleIndex);
        lua_settable(L, -3);
        lua_pushstring(L, "__newindex");
        lua_pushcfunction(L, handleNewIndex);
        lua_settable(L, -3);
        lua_pushstring(L, "__gc");
        lua_pushcfunction(L, handleGc);
        lua_settable(L, -3);
        s_handleMetatable = luaL_ref(L, LUA_REGISTRYINDEX);
    }
    NodeHandle* handle = new (lua_newuserdata(L, sizeof(NodeHandle))) NodeHandle;
    handle->relink(node->mGraph);
    handle->mIndex = (unsigned short)node->mIndex;
    lua_rawgeti(L, LUA_REGISTRYINDEX, s_handleMetatable);
    lua_setmetatable(L, -2);
}

// An attribute's index by name, or a property's (the node type's)
static inline int findAttribute(Node* node, const char* key)
{
    int index = node->getAttributeIndex(key);
    if (index < 0) {
        int* property = ((const NodeTypeInfo*)node->mType)->findAttribute(key);
        if (property) {
            index = *property;
        }
    }
    return index;
}

// 0x8010918C
// __index: an attribute's value, or a string property
static int handleIndex(lua_State* L)
{
    const char* key = lua_tostring(L, 2);
    NodeHandle* handle = (NodeHandle*)lua_touserdata(L, 1);
    if (!key || !handle) {
        return 0;
    }
    if (!handle->getGraph()) {
        return 0;
    }
    Node* node = handle->getGraph()->getNode(handle->mIndex);
    int index = findAttribute(node, key);
    if (index >= 0) {
        lua_pushnumber(L, node->mAttributes[index]);
        return 1;
    }
    const char* text = node->getStringAttribute(key);
    if (text) {
        lua_pushstring(L, text);
        return 1;
    }
    return 0;
}

// 0x80109288
// __newindex: sets an attribute
static int handleNewIndex(lua_State* L)
{
    NodeHandle* handle = (NodeHandle*)lua_touserdata(L, 1);
    const char* key = lua_tostring(L, 2);
    float value = lua_tonumber(L, 3);
    if (!key) {
        return 0;
    }
    if (!handle || !handle->getGraph()) {
        return 0;
    }
    Node* node = handle->getGraph()->getNode(handle->mIndex);
    int index = findAttribute(node, key);
    if (index < 0) {
        return 0;
    }
    node->setAttribute(index, value);
    return 0;
}

// A node that runs a Lua script
class LuaScriptNode : public Node {
public:
    // 0x801095A0: the implicit destructor
    LuaScriptNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ int mScriptRef;  // the script's registry reference
    /* 0x20 */ int mStarted;
};

// 0x801095C0
// __gc: takes the handle out of the graph's list
static int handleGc(lua_State* L)
{
    NodeHandle* handle = (NodeHandle*)lua_touserdata(L, 1);
    if (handle && handle->mList) {
        RefLink** link = (RefLink**)handle->mList;
        while (*link != handle) {
            link = &(*link)->mNext;
        }
        *link = handle->mNext;
    }
    return 0;
}

// 0x80109624
// __tostring: the node's name
static int handleToString(lua_State* L)
{
    NodeHandle* handle = (NodeHandle*)lua_touserdata(L, 1);
    if (handle && handle->getGraph()) {
        lua_pushstring(L, handle->getGraph()->getNode(handle->mIndex)->getName());
    } else {
        lua_pushstring(L, "<deleted node>");
    }
    return 1;
}

// A self-relative offset
static inline void* relative(int* offset)
{
    return (char*)offset + *offset;
}

// The same, 1 meaning none
// The script node's data
struct LuaScriptNodeDef {
    /* 0x00 */ char unk0[0x1C];  // the NodeDef (elem/mud/nodegraph.h)
    /* 0x1C */ int mScript;  // self-relative or 1: its LuaScriptData
};

// A compiled script
struct LuaScriptData {
    /* 0x00 */ unsigned long mSize;
    /* 0x04 */ int mText;  // self-relative: the chunk (the original adds it as script + 4 + mText)
};

static inline void* relativeOrNull(int* offset)
{
    return *offset == 1 ? 0 : relative(offset);
}

// 0x80109370
// Loads the script, in an environment made by import_parent
int LuaScriptNode::init(NodeInitContext* ctx)
{
    lua_State* L = g_luaState;
    const LuaScriptData* script = (const LuaScriptData*)relativeOrNull(&((LuaScriptNodeDef*)mDef)->mScript);
    unsigned long size = script->mSize;
    if (luaL_loadbuffer(L, script->mText + 4 + (const char*)script, size, (const char*)(getName())) == 0) {
        int base = lua_gettop(L);
        lua_pushliteral(L, "_TRACEBACK");
        lua_rawget(L, LUA_GLOBALSINDEX);
        lua_insert(L, base);
        int status = lua_pcall(L, 0, 1, base);
        lua_remove(L, base);
        lua_pushstring(L, "import_parent");
        lua_gettable(L, LUA_GLOBALSINDEX);
        lua_pushstring(L, mGraph->getName());
        lua_pcall(L, 1, 1, 0);
        lua_setfenv(L, -2);
        if (status == 0) {
            mScriptRef = luaL_ref(L, LUA_REGISTRYINDEX);
        }
    }
    return 1;
}

// 0x801096B4
LuaScriptNode::LuaScriptNode() : mScriptRef(LUA_NOREF), mStarted(0)
{
}

// 0x80109700
// Runs the script as a coroutine once its first attribute is set
void LuaScriptNode::updateNode(unsigned long flags)
{
    if (mAttributes[0] != 0.0f && !mStarted) {
        mStarted = 1;
        pushNodeHandle((lua_State*)(g_luaState), this);
        lua_pushstring(g_luaState, "bob_the_nodegraph");
        startScriptRef(mGraph->mManager, mGraph->mPriority, mScriptRef);
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"

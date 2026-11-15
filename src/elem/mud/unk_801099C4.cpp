#line 2 "c:/ad/jack/src/elem/mud/unk_801099C4.cpp"
// A timer task that runs a Lua function as a coroutine: it resumes it each time it is due, and the
// coroutine yields the number of frames until the next time. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include "elem/mud/elua.h"
#include "elem/bent/unk_80190F58.h"

class Class_80109D80 : public Class_80191558 {
public:
    Class_80109D80(Class_80192DE8* mgr, int priority)
        : Class_80191558(mgr, priority), unk18(0), unk1C(0), unk20(LUA_NOREF)
    {
    }
    virtual ~Class_80109D80();
    virtual void fn_801916B8();
    virtual void fn_80191640();

    lua_State* unk18;  // the coroutine
    int unk1C;         // the number of arguments for the next resume
    int unk20;         // the coroutine's registry reference
};

// Class_80191558::fn_80191498, inlined
static inline void fn_801099C4_inline(Class_80191558* t, int delay)
{
    Class_80192DE8* mgr = t->unk8;
    int frame = mgr->unk0 + delay;
    t->unkC = frame;
    if (delay == 0) {
        if (mgr->unk8 >= 0) {
            t->fn_80191558_inline4(mgr->unk1C + t->unk10_b);
        } else {
            t->fn_80191558_inline4(mgr->unk31C + (frame & 63));
        }
    } else if ((unsigned long)delay >= 64) {
        t->fn_80191558_inline4(&mgr->unk91C);
    } else {
        t->fn_80191558_inline4(mgr->unk31C + (frame & 63));
    }
}

// Moves the function (and its arguments) on the stack to a new coroutine and starts it next frame
static inline void fn_801099C4_inline2(lua_State* L, Class_80192DE8* mgr, int priority)
{
    Class_80109D80* t = new Class_80109D80(mgr, priority);
    t->unk18 = lua_newthread(L);
    t->unk20 = luaL_ref(L, LUA_REGISTRYINDEX);
    lua_xmove(L, t->unk18, 1);
    t->unk1C = lua_gettop(L);
    lua_xmove(L, t->unk18, t->unk1C);
    t->unkC = t->unk8->unk0 + 1;
    t->fn_80191558_inline4(&t->unk8->unk31C[t->unkC & 63]);
}

// Starts the global function name
int fn_801099C4(Class_80192DE8* mgr, int priority, const char* name)
{
    // NON-MATCHING: first draft (the creators are deferred here, not in the original)
    lua_State* L = lbl_803C00A4;
    lua_pushstring(lbl_803C00A4, name);
    lua_gettable(L, LUA_GLOBALSINDEX);
    int type = lua_type(L, 1);
    if (type != LUA_TNIL) {
        fn_801099C4_inline2(L, mgr, priority);
    } else {
        lua_settop(L, -2);
    }
    return type != LUA_TNIL;
}

// Starts the function with registry reference ref
int fn_80109AF4(Class_80192DE8* mgr, int priority, int ref)
{
    // NON-MATCHING: first draft (the creators are deferred here, not in the original)
    lua_State* L = lbl_803C00A4;
    if (ref != LUA_NOREF) {
        lua_rawgeti(lbl_803C00A4, LUA_REGISTRYINDEX, ref);
        if (lua_type(L, 1) != LUA_TNIL) {
            fn_801099C4_inline2(L, mgr, priority);
            return 1;
        }
        lua_settop(L, -2);
    }
    return 0;
}

void Class_80109D80::fn_801916B8()
{
    // NON-MATCHING: first draft (the creators are deferred here, not in the original)
    int status = lua_resume(unk18, unk1C);
    unk1C = 0;
    if (0 != status) {
        delete this;
    } else {
        if (lua_gettop(unk18) == 1 && lua_isnumber(unk18, 1)) {
            int delay = (int)lua_tonumber(unk18, 1);
            if (delay < 1) {
                delay = 1;
            }
            fn_801099C4_inline(this, delay);
        } else {
            delete this;
        }
    }
}

Class_80109D80::~Class_80109D80()
{
    if (unk18) {
        luaL_unref(unk18, LUA_REGISTRYINDEX, unk20);
    }
}

void Class_80109D80::fn_80191640()
{
    delete this;
}

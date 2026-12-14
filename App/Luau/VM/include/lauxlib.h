#pragma once

#include "lualib.h"

#define RBX_EXPAND(x) x
#define RBX_GET_MACRO_3(_1, _2, _3, NAME, ...) NAME
#define RBX_GET_MACRO_4(_1, _2, _3, _4, NAME, ...) NAME

#undef lua_pushcfunction
#define lua_pushcfunction_2(L, fn) lua_pushcclosurek(L, fn, #fn, 0, NULL)
#define lua_pushcfunction_3(L, fn, name) lua_pushcclosurek(L, fn, name, 0, NULL)
#define lua_pushcfunction(...) RBX_EXPAND(RBX_GET_MACRO_3(__VA_ARGS__, lua_pushcfunction_3, lua_pushcfunction_2)(__VA_ARGS__))

#undef lua_pushcclosure
#define lua_pushcclosure_3(L, fn, nup) lua_pushcclosurek(L, fn, #fn, nup, NULL)
#define lua_pushcclosure_4(L, fn, name, nup) lua_pushcclosurek(L, fn, name, nup, NULL)
#define lua_pushcclosure(...) RBX_EXPAND(RBX_GET_MACRO_4(__VA_ARGS__, lua_pushcclosure_4, lua_pushcclosure_3)(__VA_ARGS__))

#define lua_resume_2(L, narg) (lua_resume)(L, NULL, narg)
#define lua_resume_3(L, from, narg) (lua_resume)(L, from, narg)
#define lua_resume(...) RBX_EXPAND(RBX_GET_MACRO_3(__VA_ARGS__, lua_resume_3, lua_resume_2)(__VA_ARGS__))

inline int lua_getgccount(lua_State* L)
{
    return lua_gc(L, LUA_GCCOUNT, 0);
}

#ifndef lua_open
#define lua_open() luaL_newstate()
#endif

#ifndef luaL_reg
#define luaL_reg luaL_Reg
#endif

#ifndef LUA_NUMBER
#define LUA_NUMBER double
#endif

#ifndef luaL_typerror
#define luaL_typerror luaL_typeerror
#endif

#ifndef LUA_QS
#define LUA_QS "'%s'"
#endif

#ifndef LUA_QL
#define LUA_QL(x) "'" x "'"
#endif

#ifndef LUA_GCSETPAUSE
#define LUA_GCSETPAUSE LUA_GCSETGOAL
#endif

inline int luaL_ref(lua_State* L, int t)
{
    (void)t;
    int r = lua_ref(L, -1);
    lua_pop(L, 1);
    return r;
}

inline void luaL_unref(lua_State* L, int t, int ref)
{
    (void)t;
    lua_unref(L, ref);
}

#ifndef LUAI_GCPAUSE
#define LUAI_GCPAUSE 200
#endif

#ifndef LUAI_GCMUL
#define LUAI_GCMUL 200
#endif

#ifndef lua_tolstringsecure
#define lua_tolstringsecure(L, idx, len) lua_tolstring(L, idx, len)
#endif

#define lua_getinfo_3(L, what, ar) (lua_getinfo)(L, 0, what, ar)
#define lua_getinfo_4(L, level, what, ar) (lua_getinfo)(L, level, what, ar)
#define lua_getinfo(...) RBX_EXPAND(RBX_GET_MACRO_4(__VA_ARGS__, lua_getinfo_4, lua_getinfo_3)(__VA_ARGS__))

inline int lua_getstack(lua_State* L, int level, lua_Debug* ar)
{
    if (!L || !ar) return 0;
    return (lua_getinfo)(L, level, "l", ar);
}

#ifndef LUA_HOOKCALL
#define LUA_HOOKCALL 0
#define LUA_HOOKRET 1
#define LUA_HOOKLINE 2
#define LUA_HOOKCOUNT 3
#define LUA_HOOKTAILRET 4
#define LUA_MASKCALL (1 << LUA_HOOKCALL)
#define LUA_MASKRET (1 << LUA_HOOKRET)
#define LUA_MASKLINE (1 << LUA_HOOKLINE)
#define LUA_MASKCOUNT (1 << LUA_HOOKCOUNT)
#endif

inline int lua_sethook(lua_State*, lua_Hook, int, int) { return 0; }
inline lua_Hook lua_gethook(lua_State*) { return NULL; }
inline int lua_gethookmask(lua_State*) { return 0; }
inline int lua_gethookcount(lua_State*) { return 0; }

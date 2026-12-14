#include "stdafx.h"
#include "script/LuaVM.h"
#include "util/ProtectedString.h"

#include "Luau/Compiler.h"
#include "lua.h"
#include "lualib.h"

namespace LuaVM
{
    std::string compile(const std::string& source)
    {
        return Luau::compile(source);
    }

    std::string compileLegacy(const std::string& source)
    {
        return Luau::compile(source);
    }

    int load(lua_State* L, const RBX::ProtectedString& source, const char* chunkname, unsigned int modkey)
    {
        (void)modkey;
        if (!source.getSource().empty())
        {
            std::string bytecode = Luau::compile(source.getSource());
            return luau_load(L, chunkname, bytecode.data(), bytecode.size(), 0);
        }
        const std::string& bytecode = source.getBytecode();
        return luau_load(L, chunkname, bytecode.data(), bytecode.size(), 0);
    }

    unsigned int getKey()
    {
        return LUAVM_KEY_DUMMY;
    }

    std::string compileCore(const std::string& source)
    {
        return Luau::compile(source);
    }

    unsigned int getKeyCore()
    {
        return LUAVM_KEY_DUMMY;
    }

    unsigned int getModKeyCore()
    {
        return LUAVM_MODKEY_DUMMY;
    }

    bool useSecureReplication()
    {
        return false;
    }

    bool canCompileScripts()
    {
        return true;
    }

    std::string getBytecodeCore(const std::string& name)
    {
        (void)name;
        return "";
    }

    boost::unordered_map<std::string, std::string> getBytecodeCoreModules()
    {
        return boost::unordered_map<std::string, std::string>();
    }

    unsigned int rbxOldEncode(unsigned int i, int pc, unsigned int key)
    {
        (void)pc; (void)key;
        return i;
    }

    unsigned int rbxDaxEncode(unsigned int i, int pc, unsigned int key)
    {
        (void)pc; (void)key;
        return i;
    }
}

RBX_ALIGN(16) int LuaSecureDouble::luaXorMask[4] = {};

void LuaSecureDouble::initDouble()
{
}

#ifdef _WIN32
namespace RBX { namespace Security {
    extern volatile const uintptr_t rbxTextBase = 0x00400000;
    extern volatile const size_t rbxTextSize = 0xFFFFFFFF;
}
}
#endif

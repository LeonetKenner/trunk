#pragma once

#include "lua.h"
#include "rbx/Intrusive/Set.h"
#include "security/SecurityContext.h"
#include "script/ThreadRef.h"

namespace RBX
{
	class ScriptContext;
	class BaseScript;
}

class RobloxExtraSpace : public RBX::Intrusive::Set<RobloxExtraSpace>::Hook
{
	typedef RBX::Intrusive::Set<RobloxExtraSpace> AllThreads;

	struct Shared
	{
		int threadCount;
		RBX::ScriptContext* context;
		AllThreads allThreads;
		Shared() : threadCount(0), context(NULL) {}
	};
	const boost::shared_ptr<Shared> shared;
	typedef RBX::Lua::WeakThreadRef::Node Node;
	boost::intrusive_ptr<Node> node;

public:
	RBX::Security::Identities identity : 5;
	bool yieldCaptured : 1;
	boost::weak_ptr<RBX::BaseScript> script;
	boost::scoped_ptr<RBX::Lua::Continuations> continuations;

	RBX::ScriptContext* context() const { return shared->context; }
	size_t getThreadCount() const { return (size_t)shared->threadCount; }

	void setContext(RBX::ScriptContext* context) { shared->context = context; }

	Node* getNode() const { return node.get(); }

	void createNewNode()
	{
		node = new Node();
	}

	void eraseRefsFromAllNodes()
	{
		for (AllThreads::Iterator iter = shared->allThreads.begin(); iter != shared->allThreads.end(); ++iter)
			iter->node->eraseAllRefs();
	}

	template<class Func>
	inline void forEachThread(Func func)
	{
		for (AllThreads::Iterator iter = shared->allThreads.begin(); iter != shared->allThreads.end(); ++iter)
			iter->node->forEachRefs(func);
	}

	static RobloxExtraSpace* get(struct lua_State* L)
	{
		if (!L)
			return NULL;
		RobloxExtraSpace* space = static_cast<RobloxExtraSpace*>(lua_getthreaddata(L));
		if (!space)
		{
			space = new RobloxExtraSpace();
			lua_setthreaddata(L, space);
		}
		return space;
	}

	static void constructRoot(lua_State* L)
	{
		if (L && !lua_getthreaddata(L))
			lua_setthreaddata(L, new RobloxExtraSpace());
	}

	static void destroyRoot(lua_State* L)
	{
		if (L)
		{
			RobloxExtraSpace* space = static_cast<RobloxExtraSpace*>(lua_getthreaddata(L));
			if (space)
			{
				lua_setthreaddata(L, NULL);
				delete space;
			}
		}
	}

	static void constructChild(lua_State* L, RobloxExtraSpace* parent)
	{
		if (L && !lua_getthreaddata(L))
			lua_setthreaddata(L, new RobloxExtraSpace(parent));
	}

	static void destroyChild(lua_State* L)
	{
		destroyRoot(L);
	}

	static void userthreadCallback(lua_State* LP, lua_State* L)
	{
		if (LP)
			constructChild(L, get(LP));
		else
			destroyChild(L);
	}

	static void preresumeCallback(lua_State* L)
	{
		if (RobloxExtraSpace* space = get(L))
			space->yieldCaptured = false;
	}

private:
	RobloxExtraSpace()
		: shared(new Shared())
		, identity(RBX::Security::Anonymous)
		, yieldCaptured(false)
		, node(0)
	{
		shared->threadCount++;
		shared->allThreads.insert(*this);
	}

	RobloxExtraSpace(RobloxExtraSpace* parent)
		: shared(parent->shared)
		, identity(parent->identity)
		, yieldCaptured(false)
		, script(parent->script)
		, node(parent->node)
	{
		shared->threadCount++;
		shared->allThreads.insert(*this);
	}

	~RobloxExtraSpace()
	{
		shared->allThreads.remove_element(*this);
		shared->threadCount--;
		RBXASSERT(shared->threadCount >= 0);
	}
};

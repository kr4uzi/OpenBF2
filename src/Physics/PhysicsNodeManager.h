#ifndef PHYSICS_PHYSICSNODEMANAGER_H
#define PHYSICS_PHYSICSNODEMANAGER_H

#include "../Core/Ids.h"
#include <list>
#include <string>

#include "../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

class IPhysicsNode;

class IPhysicsNodeManager : public IBase
{
public:

    IPhysicsNodeManager() {}

    virtual ~IPhysicsNodeManager() {}

    virtual std::list<IPhysicsNode*>& getPhysicsNodeList()          = 0;
    virtual void addPhysicsNode(IPhysicsNode* node)                 = 0;
    virtual void removePhysicsNode(IPhysicsNode* node)              = 0;

    virtual void update(float deltaTime, int unused, IPhysicsNode* node) = 0;

    virtual void postFrameUpdate()                                  = 0;

    virtual std::string listProperties()                            = 0;

    virtual int getUpdateCount()                                    = 0;
};

class PhysicsNodeManager : public IPhysicsNodeManager
{
public:
    PhysicsNodeManager();
    virtual ~PhysicsNodeManager();

    virtual void  addRef() {
        ++m_refCount;
    }
    virtual int   getRef() {
        return m_refCount;
    }
    virtual int   release() {
        int count = m_refCount;
        --count;
        m_refCount = count;
        if (count == 0 && this != 0)
            delete this;
        return count;
    }
    virtual void* queryInterface(unsigned int iid) const {
        if (iid == IID_IBase)
            return const_cast<PhysicsNodeManager*>(this);
        if (iid == IID_IPhysicsNodeManager)
            return const_cast<PhysicsNodeManager*>(this);
        return 0;
    }

    virtual std::list<IPhysicsNode*>& getPhysicsNodeList() { return m_physicsNodeList; }
    virtual void addPhysicsNode(IPhysicsNode* node);
    virtual void removePhysicsNode(IPhysicsNode* node);
    virtual void update(float deltaTime, int unused, IPhysicsNode* node);
    virtual void postFrameUpdate();
    virtual std::string listProperties();
    virtual int  getUpdateCount() {
        return m_updateCount;
    }

private:
    volatile int                      m_refCount;
    std::list<IPhysicsNode*> m_physicsNodeList;
    int                      m_updateCount;
};

}
}
}

#endif

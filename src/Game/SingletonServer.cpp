#line 1 "Game/SingletonServer.cpp"
 
 
 

#include "SingletonServer.h"

#include "../Core/ClassManager.h"

#include <map>
#include <string>

namespace dice {
namespace hfe {

extern ClassManager* classManager;
namespace geom { class NametagItem; }

 
 
 
namespace {

class NullNametagManager : public INametagManager
{
public:
    NullNametagManager() {}

     
    virtual void  addRef()                                  {}
    virtual int   getRef()                                  { return 1; }
    virtual int   release()                                 { return 1; }
    virtual void* queryInterface(unsigned int) const        { return 0; }    

     
    virtual void  init(const std::string&, const std::string&)      {}
    virtual void  update()                                          {}
    virtual void  draw()                                            {}
     
    virtual bool  addTouchItem(world::IPlayer*)                     { return false; }
    virtual void  addTouchItem(world::ControlPoint*)                {}
    virtual void  addTouchItem(world::IObject*)                     {}
    virtual void  addTouchItem(SquadOrder*, int, const Vec3&)       {}
    virtual void  addTouchItem(SquadOrder*, int, world::IObject*)   {}
    virtual void  addTouchItem(world::IObject*, int)                {}
    virtual void* getColors(int)                                    { return 0; }
    virtual void* getTransformations(int)                           { return 0; }
    virtual void* getAlphaArray(int)                                { return 0; }
    virtual void  rebufferAll()                                     {}
    virtual void  enableBuffering()                                 {}
    virtual void  clearAll()                                        {}
    virtual void  removeItem(int, void*)                            {}
    virtual void  removeItem(int, void*, int)                       {}
     
     
    virtual const void* getItems() const                            { return &m_nametags; }
    virtual bool  get3dMapOn() const                                { return false; }
    virtual void  set3dMapOn(bool)                                  {}
     
    virtual void  setSpectatedPlayer(world::IPlayer*)               {}
     
    virtual world::IPlayer* getSpectatedPlayer() const              { return 0; }
     
    virtual bool  isDemoPlayback() const                            { return false; }

     
     
     
    virtual ~NullNametagManager() {}
     
     
     
    virtual bool addTouchItem(world::TargetObject*) { return false; }
     
     
     
     
    virtual void* getNametagRenderer() { return 0; }
    virtual void* getOrderMarkertagRenderer() { return 0; }
     
     
     
    virtual bool testAngleToCrosshair(world::IObject*, float) const { return false; }

private:
     
      std::map<int, geom::NametagItem*> m_nametags;
};

}  

 
 
INametagManager* SingletonServer::m_iNametagManager = 0;      

void SingletonServer::init()
{
    m_iNametagManager = static_cast<INametagManager*>(
        classManager->getSingleton("NametagManager"));

    if (!m_iNametagManager)
        m_iNametagManager = new NullNametagManager();
}

}  
}  

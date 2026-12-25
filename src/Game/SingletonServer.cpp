/* RECON: partial 33:2957 */ #line 1 "Game/SingletonServer.cpp"
 
 
 

#include "SingletonServer.h"

#include "../Core/ClassManager.h"

#include <map>
#include <string>

namespace dice {
namespace hfe {

extern ClassManager* classManager;
namespace geom { class NametagItem; }

 
 
 
}
}

namespace {
using namespace dice::hfe;
class NullNametagManager : public INametagManager
{
public:
    NullNametagManager() /* RECON: unverified */ {}

     
    virtual void  addRef()                                  /* RECON: different 33:53262 */ {}
    virtual int   getRef()                                  { return 1; }
    virtual int   release()                                 { return 1; }
    virtual void* queryInterface(unsigned int) const        { return 0; }    

     
    virtual void  init(const std::string&, const std::string&)      /* RECON: different 33:55646 */ {}
    virtual void  update()                                          {}
    virtual void  draw()                                            {}
     
    virtual bool  addTouchItem(world::IPlayer*)                     { return false; }
    virtual void  addTouchItem(world::ControlPoint*)                /* RECON: different 33:20901 */ {}
    virtual void  addTouchItem(world::IObject*)                     /* RECON: different 33:46569 */ {}
    virtual void  addTouchItem(SquadOrder*, int, const Vec3&)       /* RECON: different 33:13793 */ {}
    virtual void  addTouchItem(SquadOrder*, int, world::IObject*)   /* RECON: different 33:21316 */ {}
    virtual void  addTouchItem(world::IObject*, int)                /* RECON: different 33:32166 */ {}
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

     
     
     
    virtual ~NullNametagManager() /* RECON: different 33:35997 */ {}
     
     
     
    virtual bool addTouchItem(world::TargetObject*) { return false; }
     
     
     
     
    virtual void* getNametagRenderer() { return 0; }
    virtual void* getOrderMarkertagRenderer() { return 0; }
     
     
     
    virtual bool testAngleToCrosshair(world::IObject*, float) const { return false; }

private:
     
      std::map<int, geom::NametagItem*> m_nametags;
};

}  

namespace dice {
namespace hfe {

 
 
INametagManager* SingletonServer::m_iNametagManager = 0;      

void SingletonServer::init()
/* RECON: unverified 33:40801 */ {
    m_iNametagManager = static_cast<INametagManager*>(
        classManager->getSingleton("NametagManager"));

    if (!m_iNametagManager)
        m_iNametagManager = new NullNametagManager();
}

}  
}  

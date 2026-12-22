/* RECON: partial 33:2957 */ #line 1 "Game/SingletonServer.cpp"
 
 
 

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
    NullNametagManager() /* RECON: unverified */ {}

     
    virtual void  addRef()                                  /* RECON: unverified */ {}
    virtual int   getRef()                                  /* RECON: unverified */ { return 1; }
    virtual int   release()                                 /* RECON: unverified */ { return 1; }
    virtual void* queryInterface(unsigned int) const        /* RECON: unverified */ { return 0; }    

     
    virtual void  init(const std::string&, const std::string&)      /* RECON: unverified */ {}
    virtual void  update()                                          /* RECON: unverified */ {}
    virtual void  draw()                                            /* RECON: unverified */ {}
     
    virtual bool  addTouchItem(world::IPlayer*)                     /* RECON: unverified */ { return false; }
    virtual void  addTouchItem(world::ControlPoint*)                /* RECON: unverified */ {}
    virtual void  addTouchItem(world::IObject*)                     /* RECON: unverified */ {}
    virtual void  addTouchItem(SquadOrder*, int, const Vec3&)       /* RECON: unverified */ {}
    virtual void  addTouchItem(SquadOrder*, int, world::IObject*)   /* RECON: unverified */ {}
    virtual void  addTouchItem(world::IObject*, int)                /* RECON: unverified */ {}
    virtual void* getColors(int)                                    /* RECON: unverified */ { return 0; }
    virtual void* getTransformations(int)                           /* RECON: unverified */ { return 0; }
    virtual void* getAlphaArray(int)                                /* RECON: unverified */ { return 0; }
    virtual void  rebufferAll()                                     /* RECON: unverified */ {}
    virtual void  enableBuffering()                                 /* RECON: unverified */ {}
    virtual void  clearAll()                                        /* RECON: unverified */ {}
    virtual void  removeItem(int, void*)                            /* RECON: unverified */ {}
    virtual void  removeItem(int, void*, int)                       /* RECON: unverified */ {}
     
     
    virtual const void* getItems() const                            /* RECON: unverified */ { return &m_nametags; }
    virtual bool  get3dMapOn() const                                /* RECON: unverified */ { return false; }
    virtual void  set3dMapOn(bool)                                  /* RECON: unverified */ {}
     
    virtual void  setSpectatedPlayer(world::IPlayer*)               /* RECON: unverified */ {}
     
    virtual world::IPlayer* getSpectatedPlayer() const              /* RECON: unverified */ { return 0; }
     
    virtual bool  isDemoPlayback() const                            /* RECON: unverified */ { return false; }

     
     
     
    virtual ~NullNametagManager() /* RECON: unverified */ {}
     
     
     
    virtual bool addTouchItem(world::TargetObject*) /* RECON: unverified */ { return false; }
     
     
     
     
    virtual void* getNametagRenderer() /* RECON: unverified */ { return 0; }
    virtual void* getOrderMarkertagRenderer() /* RECON: unverified */ { return 0; }
     
     
     
    virtual bool testAngleToCrosshair(world::IObject*, float) const /* RECON: unverified */ { return false; }

private:
     
      std::map<int, geom::NametagItem*> m_nametags;
};

}  

 
 
INametagManager* SingletonServer::m_iNametagManager = 0;      

void SingletonServer::init()
/* RECON: different 33:40801 */ {
    m_iNametagManager = static_cast<INametagManager*>(
        classManager->getSingleton("NametagManager"));

    if (!m_iNametagManager)
        m_iNametagManager = new NullNametagManager();
}

}  
}  

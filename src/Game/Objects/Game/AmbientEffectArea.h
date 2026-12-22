/* RECON: partial */ #line 1 "Game/Objects/Game/AmbientEffectArea.h"
 
 

#ifndef GAME_OBJECTS_GAME_AMBIENTEFFECTAREA_H      
#define GAME_OBJECTS_GAME_AMBIENTEFFECTAREA_H

#include <list>
#include <string>

#include "../../../Core/WeakPtr.h"
#include "../Base/Bundle.h"
#include "../Base/BundleTemplate.h"

namespace dice {
namespace hfe {
class AmbientEffectAreaEvent;
namespace world {

class IPlayer;

 
 
class AmbientEffectAreaTemplate : public BundleTemplate
{
public:
    AmbientEffectAreaTemplate();                              
    virtual unsigned int getClassID() const;
    virtual ~AmbientEffectAreaTemplate();                     
    virtual void* queryImplementation(unsigned int classId);  
    virtual IObject* createObject() const;                    
    virtual bool  makeScript(io::IStream*);                   

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    float getRadius() const                          /* RECON: unverified */ { return m_radius; }
    int   getTriggerId() const                       /* RECON: unverified */ { return m_triggerId; }
    int   getNumNetworkedEffects() const             /* RECON: unverified */ { return m_numNetworkedEffects; }

     
      volatile int         m_refCount;               
      float       m_radius;                 
      int         m_triggerId;              
      bool        m_playAtEventPosition;    
                                                      
                                                      
      char        _pad189[3];
      int         m_numNetworkedEffects;    
      std::string m_linkedEffectContainer;  
      bool        m_projectOnHeightmap;     
      bool        m_attachToEventObject;    
      char        _pad196[2];
};

 
class AmbientEffectArea : public Bundle
{
    friend class AmbientEffectAreaManager;  
    friend class dice::hfe::AmbientEffectAreaEvent;  
public:
    explicit AmbientEffectArea(const AmbientEffectAreaTemplate* objectTemplate);    
    virtual ~AmbientEffectArea();                     

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual void  init();                             
    virtual void  destroy(bool force);                

     
    virtual void  trigger(IPlayer* player, const Vec3& position);

     
     
     
    void  handleAmbientMessage(TemplateMessage message, IPlayer* player, const Vec3& position);
     
     
     
    void  playEffect(Vec3& position, int effectIndex, IObject* eventObject);
    int   getTriggerId() const;                       
    bool  isNetworked() const;                        
    float getRadius() const;                          

protected:
     
      volatile int   m_refCount;                     
      const AmbientEffectAreaTemplate* m_template;    
      std::list<WeakPtr<IObject> > m_effects;    
                                                      
                                                      
      int   m_lastRandom;                   
      int   m_id;                           
                                                      
                                                      
      IObject* m_effectContainer;            
      IObjectTemplate* m_effectTemplate;     
};

 
 
extern int ambientEffectAreaNextId;                   

}  
}  
}  

#endif  

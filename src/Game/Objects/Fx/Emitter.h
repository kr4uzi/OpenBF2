#line 1 "Game/Objects/Fx/Emitter.h"
 
 
 
 

#ifndef GAME_OBJECTS_FX_EMITTER_H      
#define GAME_OBJECTS_FX_EMITTER_H

#include "../Base/SimpleObject.h"

namespace dice {
namespace hfe {
namespace world {

class EmitterTemplate;
class EffectBundle;

 
void clipParams(float& value, float& variation);

class Emitter : public SimpleObject
{
public:
     
     
    explicit Emitter(const EmitterTemplate* objectTemplate);
     
    virtual ~Emitter();

     
    virtual void init();                                               
    virtual void handleVisualUpdate(float deltaTime, float distance);  
    virtual void handleFrameUpdate(float deltaTime);                   
    virtual void handleUpdate(float deltaTime, unsigned int flags);    
    virtual void handleMessage(TemplateMessage message, IPlayer* player,
                               bool recursive);                       

     
     
     
     
    float calcInvItensity(const EmitterTemplate* objectTemplate, float speed) const;

     
     
     
     
    void playParticleCollisionSound(const Vec3& position, int material, int otherMaterial);

     
     
    static bool mDebugNoOldParticles;

protected:
     
     
    friend class EffectBundle;

     
     
     
     
     
    IObjectTemplate* m_particleTemplate;  
                                          
                                          
    float m_unknown13C;                   
                                          
    float m_delay;                        
                                          
                                          
    float m_timeToLive;                   
                                          
                                          
    float m_age;                          
                                          
                                          
    float m_nextEmitTime;                 
                                          
    Vec3  m_lastPosition;                 
                                          
    unsigned int m_visibleFrame;          
                                          
                                          
                                          
    float m_lodDistance;                  
                                          
    bool  m_hasFrameUpdate;               
                                          
    float m_startTime;                    
                                          
                                          
};

}  
}  
}  

#endif  

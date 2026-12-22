#line 1 "Game/Objects/Game/GroundContactSound.h"
 
 
 
 
#ifndef GAME_OBJECTS_GAME_GROUNDCONTACTSOUND_H
#define GAME_OBJECTS_GAME_GROUNDCONTACTSOUND_H

#include "../../../Math/Math.h"
#include "../../../Sound/ObjectSoundNode.h"

namespace dice { namespace hfe {
class ISound;
namespace world {
class PlayerControlObject;

 
 
class GroundContactSound
{
public:
#if !DEDICATED
    GroundContactSound(IObject* owner, float volume);
#endif
    void updateState();

private:
    friend class PlayerControlObject;
    ISound* m_sound;                   
    bool m_hasContact;                 
    bool m_materialChanged;            
    int m_material;                    
    int m_otherMaterial;               
    float m_input;                     
    float m_volume;                    
    ObjectSoundNodeFixed m_node;       
    int m_state;                       
    int m_ticks;                       
    PController m_controller;          
};

} } }



 


#endif

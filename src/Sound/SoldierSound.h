#line 1 "Sound/SoldierSound.h"
 

 


#ifndef SOUND_SOLDIERSOUND_H      
#define SOUND_SOLDIERSOUND_H

#include "ISoundNode.h"
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {

class ISound;

namespace world { class Soldier; class SimpleObjectTemplate; }

class SoldierSound : public ISoundNode
{
public:
    explicit SoldierSound(world::Soldier* soldier);
    virtual ~SoldierSound();

     
     
     
     
    virtual const Mat4& getTransform();
    virtual const Vec3* getVelocity();

     
     
    static void initTemplates(world::SimpleObjectTemplate* objectTemplate);
    void update(float dt, int* out);
    void updateContactMaterial(int material);

    void jump();
    void trigger3PLanding();
    void trigger1PLanding();
    void playJumpSample();
    bool allowMovementSounds() const;

    void die(bool firstPersonOnly);
    void revive();
    void dieHit(int material, float unused);
    void bulletFlyBy(int material, const Vec3& at);

    void playDrowningSound();
    void stopDrowningSound();

     
     
    Vec3 getSwimStrokePos(bool leftStroke) const;

private:

     

      world::Soldier* m_soldier;
      ISound* m_sounds[9];       
                                           
      int   m_lastMaterial;      
      float m_movementSpeedEvaluator;  
                                                 
      bool  m_phaseLatch;         
      bool  m_drowningPlaying;   
};

}  
}  

#endif  

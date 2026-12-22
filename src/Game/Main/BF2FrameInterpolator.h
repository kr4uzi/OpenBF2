/* RECON: partial */ #line 1 "Game/Main/BF2FrameInterpolator.h"
 
 
 

#ifndef GAME_MAIN_BF2FRAMEINTERPOLATOR_H        
#define GAME_MAIN_BF2FRAMEINTERPOLATOR_H

#include <vector>

#include "../../Math/Mat4.h"       

namespace dice {
namespace hfe {

namespace world { class IObject; }

 
 
 
 
class BF2FrameInterpolator
{
public:
    BF2FrameInterpolator();                           
    ~BF2FrameInterpolator() /* RECON: unverified */ {}                        
                                                      
                                                      
    void update(int ticks);                           

     
    void interpolate(float exactTime, float prevTickTime);     

#if DEDICATED
     
    void setExtrapolateFrame(bool);
    void interpolateObjectStates(float, float);
#endif

     
     
     
    void postRender();                                

     
     
     
     
    float getInterpolationFraction() const /* RECON: unverified */ { return m_fraction; }    

private:
     
     
     
    void snapshotObject(world::IObject* object);                      
    void interpolateObject(world::IObject* object, float fraction);   

     
     
     
    struct Entry
    {
        world::IObject* object;                       
        Mat4            transform;                    
    };

      bool                           m_enabled;       
                                                                
      int                            m_ticks;         
      float                          m_fraction;      
      std::vector<world::IObject*>   m_objects;       
                                                                
      std::vector<Entry> m_entries;   
};

}  
}  

#endif  

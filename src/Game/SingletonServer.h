#line 1 "Game/SingletonServer.h"
 
 
 
 
 

#ifndef GAME_SINGLETONSERVER_H      
#define GAME_SINGLETONSERVER_H

#include <string>

#include "../Core/IBase.h"
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {

struct SquadOrder;                       
namespace world {
class IPlayer;
class IObject;
class ControlPoint;
class TargetObject;
}

class INametagManager : public IBase
{
public:
    virtual void  init(const std::string&, const std::string&) = 0;             
    virtual void  update() = 0;                                                 
    virtual void  draw() = 0;                                                   
    virtual bool  addTouchItem(world::IPlayer*) = 0;                            
    virtual void  addTouchItem(world::ControlPoint*) = 0;                       
                                                                                
                                                                                
    virtual void  addTouchItem(world::IObject*) = 0;                            
    virtual void  addTouchItem(SquadOrder*, int, const Vec3&) = 0;              
    virtual void  addTouchItem(SquadOrder*, int, world::IObject*) = 0;          
    virtual void  addTouchItem(world::IObject*, int) = 0;                       
    virtual void* getColors(int) = 0;                                           
    virtual void* getTransformations(int) = 0;                                  
    virtual void* getAlphaArray(int) = 0;                                       
    virtual void  rebufferAll() = 0;                                            
    virtual void  enableBuffering() = 0;                                        
    virtual void  clearAll() = 0;                                               
    virtual void  removeItem(int type, void* item) = 0;                         
                                                                                
                                                                                
    virtual void  removeItem(int type, void* item, int) = 0;                    
    virtual const void* getItems() const = 0;                                   
                                                                                
    virtual bool  get3dMapOn() const = 0;                                       
    virtual void  set3dMapOn(bool) = 0;                                         
    virtual void  setSpectatedPlayer(world::IPlayer*) = 0;                      
    virtual world::IPlayer* getSpectatedPlayer() const = 0;                     
    virtual bool  isDemoPlayback() const = 0;                                   
};

 
class SingletonServer
{
public:
    static void init();                           

     
     
    static INametagManager* m_iNametagManager;
};

}  
}  

#endif  

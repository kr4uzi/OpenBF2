#line 1 "Game/Objects/IStrategicObjectComp.h"
 
 

#ifndef GAME_OBJECTS_ISTRATEGICOBJECTCOMP_H      
#define GAME_OBJECTS_ISTRATEGICOBJECTCOMP_H

#include <cstdint>
#include <string>
#include <type_traits>

#include "IObjectComponent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

#if defined(_M_IX86)


#endif

class IStrategicObjectComp : public IObjectComponent
{
public:
     
    virtual const std::string& getStrategicObjectName() = 0;       
    virtual const std::string& getIntactIconName() = 0;            
    virtual const std::string& getDestroyedIconName() = 0;         
     
     
     
    virtual intptr_t getIntactIconPtr() = 0;                  
    virtual intptr_t getDestroyedIconPtr() = 0;               
    virtual int   getPart() = 0;                                   
     
    virtual int   getIndex() = 0;                                  
    virtual void  setIndex(int) = 0;                               
    virtual void* getHudInfo() = 0;                                
    virtual void* getHudIcons() = 0;                               
    virtual bool  has3dMapIcon() const = 0;                        
    virtual int   get3dMapIcon() const = 0;                        
    virtual bool  isOnePiece() const = 0;                          
     
    virtual bool  isPartOfDestroyedHolder() const = 0;             
    virtual const Vec3& getHolderPosition() const = 0;             
};

}  
}  
}  

#endif  

#line 1 "AI/AIInterface/BFKnowledge/AIObjectShared.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTSHARED_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTSHARED_H

#include "AIObject.h"

namespace dice {
namespace hfe {
namespace ai {

class AIObjectShared : public AIObject
{
public:
    AIObjectShared(AITemplate* aiTemplate, int side, world::IObject* object);
    virtual ~AIObjectShared();

    virtual void addRef();                                       
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void setObject(world::IObject* object);              

    virtual void init();                                         
    virtual void update();                                       
    virtual const std::string& getName() const;                  
    virtual const std::string& getAIName() const;                
    virtual const std::string& getObjectTypeName() const;        
    virtual int getPlayerControlObjectId();                      
    virtual void addPlugIn(IAIObjectPlugIn* plugIn);             
    virtual bool isOfType(InformationType type) const;           
    virtual unsigned int createInformation(int side, bool addToGrid);            
    virtual unsigned int createInformation(double time, int side, bool addToGrid);    
    virtual unsigned int forceGetInformation(int side, bool addToGrid);          
    virtual unsigned int getInformation(int side);               
    virtual void deleteInformation(int side);                    
    virtual void deleteAllInformation();                         
    virtual unsigned int getHandle(int side) const;              
    virtual const Vec3& getPosition() const;                     
    virtual bool setPosition(const Vec3& position, int side);    
    virtual const Mat4& getTransformation() const;               
    virtual bool setTransformation(const Mat4& transformation, int side);    
    virtual float getBoundingRadius();                           
    virtual void setSide(int side);                              
    virtual void releaseObjectFromSpawner();                     
    virtual bool getObjectSpawnerHolding() const;                
    virtual IAIObject* getObjectSpawner() const;                 
    virtual void striveForRotationalSpeed(int axis, float target, float step);    
    virtual int getFlags() const;                                

protected:
      volatile int m_refCount;
      unsigned int m_handle;
};

}  
}  
}  

#endif  

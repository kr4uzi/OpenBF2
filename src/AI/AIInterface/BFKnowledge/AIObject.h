#line 1 "AI/AIInterface/BFKnowledge/AIObject.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECT_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECT_H

#include "IAIObject.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplate;

class AIObject : public IAIObject
{
public:
    explicit AIObject(AITemplate* aiTemplate);
    virtual ~AIObject();

     
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual world::IObject* getObject() const;                   

     
    virtual void lockInit();                                     
    virtual void unlockInit();                                   
    virtual bool isArmament() const;                             
    virtual bool isCover() const;                                
    virtual bool isPhysical() const;                             
    virtual bool isMobile() const;                               
    virtual bool isUnit() const;                                 
    virtual IAIObjectPlugIn* getPlugIn(IAIObjectFlags which) const;    
    virtual void borrowArmament(IAIObject* from);                
    virtual void resetArmament();                                
    virtual IAIObjectArmament* getArmament() const;              
    virtual IAIObjectControlInfo* getControlInfo() const;        
    virtual IAIObjectCover* getCover() const;                    
    virtual IAIObjectMobile* getMobile() const;                  
    virtual IAIObjectPhysical* getPhysical() const;              
    virtual IAIObjectUnit* getUnit() const;                      
    virtual void setIsAllowedByBots(bool allowed);               
    virtual bool getIsAllowedByBots();                           
    virtual bool isSame(int flags) const;                        
    virtual unsigned int getObjectId() const;                    
    virtual SoldierPose getSoldierPose() const;                  
    virtual const Vec3& getSoldierPoseCameraPosition(SoldierPose pose) const;    
    virtual int getKitType() const;                              
    virtual IAIObject* getPrimaryObject();                       
    virtual void setPrimaryObject(IAIObject* primary);           
    virtual void positionChanged();                              
    virtual bool hasSecondaryPosition() const;                   
    virtual void registrateSecondaryPosition(IAIObject* secondary);    
    virtual void unregisterSecondaryPosition(IAIObject* secondary);    
    virtual IAIObject* getSecondaryObject(int& iterator);        
    virtual const IAIObject* getSecondaryObject(int& iterator) const;    
    virtual IAIObject* getFirstSecondaryObject(int& iterator);   
    virtual const IAIObject* getFirstSecondaryObject(int& iterator) const;    
    virtual int getFirstSecondaryObjectIterator() const;         
    virtual int getSide() const;                                 
    virtual bool hasSameParentObject(const IAIObject* other) const;    
    virtual bool isRootObject() const;                           
    virtual int getPlayerId() const;                             
    virtual IAIObject* getWreckObject(world::IObject* wreck) const;    

     
    virtual void createInfoPlugins(unsigned int handle, bool real, int side);    
     
     
    virtual int getFlags() const = 0;                            

     
     
    static bool isLinked(IAIObjectFlags which);
    static bool m_plugInLinkVec[6];                              

protected:
    void IAIObjectInit();
    void aiObjectUpdate();
    void aiObjectPositionChanged();
    void aiObjectAddPlugIn(IAIObjectPlugIn* plugIn);
    bool checkIfInfoExists(unsigned int handle);
    unsigned int createInformationInternal(bool real, double time, int side, bool addToGrid);
    void addInfoToGrid(unsigned int handle, int side);
    bool isLocked();

      volatile int  m_refCount;
      bool m_isAllowedByBots;
      int  m_initLock;
      int  m_side;
      bool m_ownSideInGrid;
      world::IObject* m_object;
      AITemplate* m_template;
      IAIObjectPlugIn* m_plugIns[6];
};

}  
}  
}  

#endif  

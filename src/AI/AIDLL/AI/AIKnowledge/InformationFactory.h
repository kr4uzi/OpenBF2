#line 1 "AI/AIDLL/AI/AIKnowledge/InformationFactory.h"
 
 
 
 

#ifndef AI_AIDLL_AI_AIKNOWLEDGE_INFORMATIONFACTORY_H
#define AI_AIDLL_AI_AIKNOWLEDGE_INFORMATIONFACTORY_H

#include <string>
#include <vector>
#include <list>
#include <set>
#include <map>

#include "../Main/AIDllTypes.h"
#include "../../../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace ai {

 
 
const unsigned int IID_IInformationFactory = 9990007u;

 
class IInformationFactory : public IBase
{
public:
    IInformationFactory();
    virtual ~IInformationFactory();            
    virtual unsigned int requestInformationReal(unsigned int handle, IAIObject* object,
                                                unsigned int types, float basicTemp, double time,
                                                float allowedTimeDiff) const = 0;           
    virtual unsigned int requestInformationKnown(unsigned int handle, IAIObject* object,
                                                 unsigned int types, double time, float degeneration,
                                                 float basicTemp, float allowedTimeDiff,
                                                 int side) const = 0;                        
    virtual bool requestInformationPlugin(unsigned int handle, int type, bool real) const = 0;    
    virtual bool requestInformationPlugin(unsigned int sourceHandle, unsigned int targetHandle,
                                          int type, bool real) const = 0;                   
    virtual bool updateInformationPlugin(unsigned int handle, int type) const = 0;           
    virtual unsigned int requestWeaponInfo(unsigned int handle, IWeapon* weapon,
                                           bool real) const = 0;                             
    virtual bool checkIfInfoExists(unsigned int handle) const = 0;                           
    virtual bool checkIfWeaponInfoExists(unsigned int handle) const = 0;                     
};

 
 
class InformationFactory : public IInformationFactory
{
public:
    InformationFactory();
    virtual ~InformationFactory();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual unsigned int requestInformationReal(unsigned int handle, IAIObject* object,
                                                unsigned int types, float basicTemp, double time,
                                                float allowedTimeDiff) const;
    virtual unsigned int requestInformationKnown(unsigned int handle, IAIObject* object,
                                                 unsigned int types, double time, float degeneration,
                                                 float basicTemp, float allowedTimeDiff,
                                                 int side) const;
    virtual bool requestInformationPlugin(unsigned int handle, int type, bool real) const;
    virtual bool requestInformationPlugin(unsigned int sourceHandle, unsigned int targetHandle,
                                          int type, bool real) const;
    virtual bool updateInformationPlugin(unsigned int handle, int type) const;
    virtual unsigned int requestWeaponInfo(unsigned int handle, IWeapon* weapon,
                                           bool real) const;
    virtual bool checkIfInfoExists(unsigned int handle) const;
    virtual bool checkIfWeaponInfoExists(unsigned int handle) const;

     
    virtual unsigned int registerInformation(unsigned int handle, Information* information) const;
    virtual unsigned int registerWeapon(unsigned int handle, WeaponInfo* weaponInfo) const;

private:
      int m_refCount;                 
};

}  
}  
}  

#endif  

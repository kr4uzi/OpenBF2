#line 1 "Game/Objects/RemoteControlledObjectTemplate.h"
 
 

#ifndef GAME_OBJECTS_REMOTECONTROLLEDOBJECTTEMPLATE_H      
#define GAME_OBJECTS_REMOTECONTROLLEDOBJECTTEMPLATE_H

#include "Base/BundleTemplate.h"

#include <iosfwd>
#include <string>

namespace dice {
namespace hfe {
class GameLogic;
class ServerConnection;
namespace world {

class UAVVehicleManager;
class UAVVehicle;
class CommanderToolsManager;
class ArtilleryHandler;
class TurnableRemoteControlledObject;
struct GameTemplateConsoleAccess;

 
 
 

#ifndef ENUMDEF_RemoteControlledObjectType
#define ENUMDEF_RemoteControlledObjectType
enum RemoteControlledObjectType {
    RCNone = 0,
    RCArtillery = 1,
    RCSatellite = 2,
    RCUav = 3,
    RCHorizontalTurn = 4,
    RCVerticalTurn = 5
};
#endif


std::ostream& operator<<(std::ostream&, RemoteControlledObjectType);
std::istream& operator>>(std::istream&, RemoteControlledObjectType&);

class RemoteControlledObjectTemplate : public BundleTemplate
{
public:
    friend class hfe::GameLogic;               
    friend class hfe::ServerConnection;        
    friend class UAVVehicleManager;             
    friend class UAVVehicle;                    
    friend class CommanderToolsManager;         
    friend class ArtilleryHandler;              
    friend struct GameTemplateConsoleAccess;    
    RemoteControlledObjectTemplate();
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual ~RemoteControlledObjectTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool  makeScript(io::IStream*);       

protected:
      int   m_refCount;                  

     
      int   rcType;
      float minTimeBetweenActivation;    

     
      std::string uavVehicleTemplate;    
                                                   
                                                   
                                                   
      float uavVehicleSpeed;             
      float uavVehicleRadius;            
      float uavVehicleFlightHeight;      
     
     
      float uavVehicleSampleResolution;
};

 
class TurnableRemoteControlledObjectTemplate : public RemoteControlledObjectTemplate
{
public:
    friend class TurnableRemoteControlledObject;  
    friend struct GameTemplateConsoleAccess;      
    TurnableRemoteControlledObjectTemplate();      

    virtual void  addRef();                        
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual ~TurnableRemoteControlledObjectTemplate();
    virtual void* queryImplementation(unsigned int);     
    virtual IObject* createObject() const;         
                                                   
    virtual bool  makeScript(io::IStream*);        

protected:
      int   m_refCount;                  
      float turnVelocity;                
                                                   
};

}  
}  
}  

#endif  

#line 1 "Game/Objects/Base/FreeCamera.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_FREECAMERA_H      
#define GAME_OBJECTS_GAME_FREECAMERA_H

#include <list>
#include <map>
#include <string>
#include <vector>

#include "../Base/Bundle.h"
#include "../FreeCameraTemplate.h"
#include "../ICameraObject.h"
#include "../IEntryPointObject.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Core/WeakPtr.h"
#include "../../../Math/Mat4.h"

namespace dice {
namespace hfe {

class FreeCameraNetworkable;       
class GameClient;                  

namespace world {

class FreeCamera : public Bundle,
                   public ICameraObject,
                   public IEntryPointObject,
                   protected IPlayerControlObject      
{
public:
    explicit FreeCamera(const FreeCameraTemplate* objectTemplate);
    virtual ~FreeCamera();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

     
    virtual void init();
    virtual void destroy(bool force);
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
    virtual void initNetworkableComp();

     
    virtual int getSubPos();                          
    virtual int getSonarPos();                        

     
    virtual const Mat4& getTransformation(float);     
                                                      
    virtual void setInterpolatedMode(bool);           
    virtual bool setViewMode(CameraViewMode, IObject*, bool);    
    virtual CameraViewMode getViewMode() const;       
    virtual bool isActive() const;                    
    virtual void setIsActive(bool);
    virtual void setCameraId(int);                    
    virtual int  getCameraId();                       
    virtual void prevViewMode();                      
    virtual void setTraceObjectId(unsigned int);      
    virtual unsigned int getTraceObjectId();
    virtual void setExternCameraTrans(Mat4);          
    virtual Mat4* getExternCameraTrans();             
    virtual bool getToggleMouseLook();                
    virtual int  getPcoId();                          
    virtual void handleExplosion(float);              
    virtual void resetCameraView(bool);
    virtual void updateCameraView(bool);              
    virtual float getActiveFOV() const;               
    virtual const Vec3& getStaticSunDirection() const;    
    virtual const Vec3& getStaticSunColor() const;        
    virtual const Vec3& getStaticSunDamageColor() const;  
    virtual const Vec3& getStaticSunAmbientColor() const; 
    virtual bool allowCameraModeCycle();              

     
    virtual bool enter(IPlayer* player, int& seat);
    virtual bool exit(IPlayer* player);
    virtual IPlayer* getPlayer() const;
    virtual IPlayerControlObject* getLinkedPlayerControlObject();

     
    virtual IPlayer* getOccupingPlayer() const;       
    virtual bool isOccupied() const;                  
    virtual bool enter(IPlayer* player);
    virtual void exit();
    virtual void exitPlayer();
    virtual void onEnter(IObject*);                   
    virtual void onExit();                            
    virtual int  getPcoId() const;                    
    virtual void setPcoId(int id);                    
    virtual std::map<int, ICameraObject*>* getCameras();      
    virtual std::map<int, ICameraObject*>* getOwnCameras();   
    virtual void nextCamera();                        
    virtual ICameraObject* getActiveCamera();         
    virtual void setActiveCamera(int);                
    virtual std::map<int, IPlayerControlObject*>* getPcos();
    virtual const std::vector<int>* getPcoPosId();    
    virtual void addWeapon(IObject*);                 
    virtual void* getWeapons();                       
    virtual IObject* getActiveWeapon(int) const;      
    virtual void* getWeapons(int);                    
    virtual void setActiveWeapon(IObject*, int);      
    virtual void toggleOnWeaponLock(IObject*);        
    virtual int  getArtPos();                         
    virtual void setTeam(int);                        
    virtual void setDefaultTeam(int);                 
    virtual int  getTeam();                           
    virtual void setTimeToLiveUnused(float);          
    virtual void addPlayerInputObject(IObject*);      
    virtual void removePlayerInputObject(IObject*);   
    virtual void setObjectSpawnerId(int);             
    virtual int  getObjectSpawnerId() const;          
    virtual void setObjectSpawnerHolding(bool);       
    virtual bool getObjectSpawnerHolding() const;     
    virtual const Vec3& getNameTagOffset();           
    virtual const Vec3& getRidingWithOffset();        
    virtual float getRidingWithDistMod();             
    virtual void addVehicleMod(VehicleMod);           
    virtual void removeVehicleMod(VehicleMod);        
    virtual int  getVehicleMod(VehicleMod);           
    virtual const std::string& getSoundFilter() const;    
    virtual float getShakeFactor() const;             
    virtual bool getIsSprinting() const;              
    virtual bool getIsSprintingPossible() const;      
    virtual float getSprintStamina() const;           
    virtual void setSprintStamina(float);             
    virtual void setSprintStaminaDissipationFactor(float);    
    virtual float getSprintFactor();                  
    virtual bool getIsUnderwater() const;             
    virtual float getNormalizedUnderwaterTime() const;    
    virtual float getListenerObstruction() const;     
    virtual void setListenerObstruction(float);       
    virtual void setMenuVisibleForTeam(unsigned char);    
    virtual unsigned char getMenuVisibleForTeam();    
    virtual std::list<std::string>* getPrimWeaponIcons();    
    virtual std::list<std::string>* getSecWeaponIcons();     
    virtual std::string getVehicleIcon();             

     
    void handlePlayerInputDefault(IPlayer*, const io::PlayerInput&, float,
                                  unsigned int);
    void handlePlayerInputCVMTrace(IPlayer*, const io::PlayerInput&, float,
                                   unsigned int);
    const Mat4& getTransformationFollowPlayer(float);
    const Mat4& getTransformationDeath(float);
    IObject* getTraceObject();
     
    void setTraceObject(IObject*);
    void resetTraceCamera();
     
    void followNextPlayer(bool);                      

private:
     
    friend class dice::hfe::FreeCameraNetworkable;
     
     
     
       
       
       
      int   m_refCount;                     
      std::vector<IObject*> m_weapons;      
      std::list<std::string> m_primWeaponIcons;    
      std::list<std::string> m_secWeaponIcons;     
      std::string m_vehicleIcon;            
      WeakPtr<IPlayer> m_occupingPlayer;    
      bool  m_isActive;                     
      std::map<int, ICameraObject*> m_ownCameras;          
      std::map<int, IPlayerControlObject*> m_playerControlObjs;    
      std::vector<int> m_pcoPosIds;         
      int   m_viewMode;                     
      float _float194;                      
                                                      
                                                      
      bool  m_viewModeToggleArmed;          
      float m_nameTagOffset[3];             
                                                      
      int   m_followedPlayerId;             
      float _mat1AC[16];                    
      unsigned int m_traceObjectId;         
      bool  _bool1F0;                       
      float _vec1F4[3];                     
     
      float m_cameraSpeedThreshold;         
      bool  _bool204;                       
      float m_cameraSpeed;                  
      std::string m_soundFilter;            
      float m_transformation[16];           
      float _dword250;                      
      float _dword254;                      
      float _float258;                      
      float _dword25C;                      
      float _vec260[3];                     
      float _float26C;                      
      float _vec270[3];                     
      float _float27C;                      
      float _vec280[3];                     
     
     
      WeakPtr<IObject> m_traceObject;        
     
      bool  m_clampToGround;                
};

}  
}  
}  

#endif  

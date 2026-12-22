#line 1 "Game/Objects/PlayerControlObjectTemplate.h"
 
 

#ifndef GAME_OBJECTS_PLAYERCONTROLOBJECTTEMPLATE_H      
#define GAME_OBJECTS_PLAYERCONTROLOBJECTTEMPLATE_H

#include "Base/BundleTemplate.h"
#include "IPlayerControlObjectTemplate.h"
#include "../../Math/Vec3.h"
#include <set>
#include <string>
#include <vector>

namespace dice {
namespace anim { class AnimationSystemTemplate; }
namespace hfe {
class Player;
class ServerGameLogic;     
namespace world {

 
struct SeatTemplateInformation
{
     
    SeatTemplateInformation();
      std::string seatInformation;                
      Mat4 seatTransformation;
      anim::AnimationSystemTemplate* seatAnimationSystem;
      float seatLeftRotationLimit;                
      float seatRightRotationLimit;
};

class PlayerControlObject;                        
                                                  
struct GameTemplateConsoleAccess;
class PlayerControlObjectTemplate : public BundleTemplate, public IPlayerControlObjectTemplate
{
public:
    friend class PlayerControlObject;             
                                                  
    friend class ::dice::hfe::Player;              
     
     
     
     
     
    friend class ::dice::hfe::ServerGameLogic;
    friend struct GameTemplateConsoleAccess;      

     
     
    PlayerControlObjectTemplate();
#if !DEDICATED
    void setRegulateYaw(const Vec2& value);
    void setRegulatePitch(const Vec2& value);
    void setRegulateRoll(const Vec2& value);
    void setRegulateVerticalPos(const Vec2& value);
    Vec3 getAltSoldierExitPosition() const;
#endif
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual ~PlayerControlObjectTemplate();
    virtual void  templateInitialize();                               
                                                                      
                                                                      
    virtual void* queryImplementation(unsigned int classId);          
    virtual unsigned int getClassID() const;                          
    virtual IObject* createObject() const;                            
    virtual bool makeScript(io::IStream*);                            
                                                                      
                                                                      
                                                                      

    virtual void  setPcoId(int);                                      
    virtual int   getPcoId();                                         
    virtual void  setPcoFlags(int);                                   
    virtual unsigned int getPcoFlags() const;                         
    virtual void  setVehicleCategory(VehicleCategory);                
    virtual int   getVehicleCategory() const;                         
    virtual void  setControlsCategory(VehicleCategory);               
    virtual int   getControlsCategory() const;                        
    virtual void  setVehicleType(VehicleType);                        
    virtual int   getVehicleType();                                   
    virtual void  setToolTipType(ToolTipType);                        
    virtual int   getToolTipType();                                   

    virtual void  setSoldierExitLocation(const Vec3&, const Vec3&);   
    virtual void  setSoldierExitPosition(const Vec3&);                
    virtual Vec3  getSoldierExitPosition();                           
    virtual void  setSoldierExitRotation(const Vec3&);                
    virtual Vec3  getSoldierExitRotation();                           

    virtual void  setArtPos(bool);                                    
    virtual bool  getArtPos();                                        

     
    virtual void  setDirBarXScale(float);                             
    virtual float getDirBarXScale();                                  
    virtual void  setDirBarYScaleAbove(float);                        
    virtual float getDirBarYScaleAbove();                             
    virtual void  setDirBarYScaleBelow(float);                        
    virtual float getDirBarYScaleBelow();                             
    virtual void  setDirBarRotate(float);                             
    virtual float getDirBarRotate();                                  
    virtual void  setDirBarYScaleMin(float);                          
    virtual float getDirBarYScaleMin();                               
    virtual void  setDirBarYScaleMax(float);                          
    virtual float getDirBarYScaleMax();                               

     
    virtual void  addPcoPosId(int);                                   

    virtual void  setNameTagOffset(Vec3);                             
    virtual const Vec3& getNameTagOffset();                           
    virtual void  setRidingWithOffset(Vec3);                          
    virtual const Vec3& getRidingWithOffset();                        
    virtual void  setRidingWithDistMod(float);                        
    virtual float getRidingWithDistMod();                             

    virtual void  setVehicleCameraShake(CameraShakeTriggers);         
    virtual int   getVehicleCameraShake();                            
    virtual void  setVehicleFov(float);                               
    virtual float getVehicleFov();                                    

    virtual void  setSeatLeftRotationLimit(float);                    
    virtual float getSeatLeftRotationLimit() const;                   
    virtual void  setSeatRightRotationLimit(float);                   
    virtual float getSeatRightRotationLimit() const;                  

     
    virtual void  seatInformation(const std::string&, const Vec3&,
                                  const Vec3&);                       

    virtual void  setSeatAnimationSystem(const std::string&);         
    virtual const std::string& getSeatAnimationSystem();              
    virtual void  setSeatParent(const std::string&);                  
    virtual const std::string& getSeatParent() const;                 
    virtual void  setSeatPosition(const Vec3&);                       
    virtual const Vec3& getSeatPosition() const;                      
     
    virtual void  setSeatRotation(const Vec3&);                       
    virtual const Vec3& getSeatRotation() const;                      
    virtual const Mat4& getSeatTransformation() const;                

    virtual const std::string& getSoundFilter() const;  
    virtual void  setSoundFilter(const std::string&);                 
    virtual float getListenerObstruction() const;                     
    virtual void  setListenerObstruction(float);                      

    virtual void  setMaintainCameraOnExit(bool);                      
    virtual bool  getMaintainCameraOnExit();                          
    virtual void  setMaintainCameraOnEnter(bool);                     
    virtual bool  getMaintainCameraOnEnter();                         
    virtual void  setNeverDrawAs1p(bool);                             
    virtual bool  getNeverDrawAs1p() const;  

     
    bool watchesTargetObjectType(int type) const;
    void addTargetObjectTypeToWatch(int type);

protected:
     
     
      int   m_refCount3;

      SeatTemplateInformation m_seatParent;      

     
      Vec3 m_soldierExitPosition;          
      Vec3 m_soldierExitRotation;          

     
      Vec3 m_nameTagOffset;                
      Vec3 m_ridingWithOffset;             
     
     
      float m_ridingWithDistMod;                 
      float m_damageForBeingOutSideWorld;  

      bool  m_dontClearTeamOnExit;
      bool  m_destroyOnExit;
      bool  m_dontAllowExit;
      bool  m_hasRestrictedExit;

      Vec3 m_altSoldierExitPosition;       
     
      float m_regWhenMinInput;                   

     
      int   m_regulateYawInput;
      int   m_regulatePitchInput;
      int   m_regulateRollInput;
      int   m_regulateVerticalPosInput;
      Vec2 m_regulateYaw;                  
      Vec2 m_regulatePitch;                
      Vec2 m_regulateRoll;                 
      Vec2 m_regulateVerticalPos;          
      float m_maxVertRegAngle;
      float m_noVertRegAngle;

     
      int   m_pcoId;
      unsigned int m_pcoFlags;
      int   _dword260;                           
      int   _dword264;
      std::string _string268;  
      int   _dword26C;
      int   m_vehicleCategory;
      int   m_controlsCategory;
      int   m_vehicleType;
      int   m_toolTipType;

      bool  m_artPos;
      bool  _byte281;                            
      bool  _byte282;
      bool  _byte283;

     
     
      std::vector<int> m_pcoPosIds;

     
      float m_dirBarXScale;
      float m_dirBarYScaleAbove;
      float m_dirBarYScaleBelow;
      float m_dirBarRotate;
      float m_dirBarYScaleMax;
      float m_dirBarYScaleMin;

      float m_positionalSpeedModifier;           
      bool  m_disableSpawnPointsOnEnter;
      bool  _byte2AD;                            
      bool  _byte2AE;
      bool  _byte2AF;

      int   m_vehicleCameraShake;
      float m_vehicleFoV;

      bool  m_toggleWeapon;
      bool  _byte2B9;                            
      bool  _byte2BA;
      bool  _byte2BB;

     
      unsigned int m_cockpitLod;
      unsigned int m_cockpitSubGeom;
      std::string m_soundFilter;  
     
      std::set<int> m_targetObjectTypesToWatch;

      float m_shakeFactor;                       

     
      float m_sprintRecoverTime;
      float m_sprintDissipationTime;
      float m_sprintLimit;
      float m_sprintFactor;

      bool  m_allowDucking;
      bool  m_disableInputWhileDucking;
      bool  m_autoUseAbility;
      char  _pad2EB[1];

      int   m_specialToggleWeaponInput;
      float m_listenerObstruction;
      float m_groundContactVolume;
      float m_damagedAmbientSoundLimit;
      int   m_crewKitIndex;

      bool  m_maintainCameraOnExit;
      bool  m_maintainCameraOnEnter;
      bool  m_neverDrawAs1p;
      bool  m_isOpenVehicle;                     

      float m_boundingRadiusModifierWhenOccupied;
};

}  
}  
}  

#endif  

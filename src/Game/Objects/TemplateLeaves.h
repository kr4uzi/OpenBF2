/* RECON: partial */ #line 1 "Game/Objects/TemplateLeaves.h"
 
 
 

#ifndef GAME_OBJECTS_TEMPLATELEAVES_H      
#define GAME_OBJECTS_TEMPLATELEAVES_H

 
#include "AnimatedBundleTemplate.h"
#include "AntennaObjectTemplate.h"
#include "DestroyableObjectTemplate.h"
#include "ForceObjectTemplate.h"
#include "FreeCameraTemplate.h"
#include "GrapplingHookRopeTemplate.h"
#include "OverheadCameraTemplate.h"
#include "RemoteControlledObjectTemplate.h"
#include "SupplyObjectTemplate.h"
#include "TargetObjectTemplate.h"
#include "Game/Trigger.h"  
#include "Game/AmbientEffectArea.h"  
#include "Game/SupplyDepot.h"

#include "Base/BundleTemplate.h"
#include "Base/SimpleObjectTemplate.h"
#include "PlayerControlObjectTemplate.h"
#include <list>
#include "../../Core/Random.h"
#include "../../Core/OverTimeDistribution.h"

namespace dice {
namespace anim { class IAnimationSystemTemplate; }
namespace hfe {
namespace world {

class Soldier;

 
#define BF2_TEMPLATE_LEAF(cls)                                      \
    virtual unsigned int getClassID() const;                        \
    virtual ~cls();                                                 \
    virtual void* queryImplementation(unsigned int classId);        \
    virtual IObject* createObject() const

 
#define BF2_TEMPLATE_LEAF_IBASE                                     \
    virtual void  addRef();                                         \
    virtual int   getRef();                                         \
    virtual int   release();                                        \
    virtual void* queryInterface(unsigned int) const;               \
    int m_refCount

 

class DestroyableWindowTemplate : public SimpleObjectTemplate
{ public: DestroyableWindowTemplate();
          BF2_TEMPLATE_LEAF(DestroyableWindowTemplate); BF2_TEMPLATE_LEAF_IBASE;
          virtual bool makeScript(io::IStream*);
          int _dword168;                                            
          int _dword16C; };                                         

 
class EmitterTemplate : public SimpleObjectTemplate
{ public: EmitterTemplate();
          BF2_TEMPLATE_LEAF(EmitterTemplate);
          virtual void preCache() const;                              
          virtual bool makeScript(io::IStream*);

          void setStartProbability(float);
          void updateNumAlternateTemplates();
           
          void setIntensity(ContRandDist distribution, float value, float variation, bool relative);
          void setDelay(ContRandDist distribution, float value, float variation, bool relative);
          void setTimeToLive(ContRandDist distribution, float value, float variation, bool relative);
          void setRelativePositionInDof(ContRandDist distribution, float value, float variation, bool relative);
          void setRelativePositionInUp(ContRandDist distribution, float value, float variation, bool relative);
          void setRelativePositionInRight(ContRandDist distribution, float value, float variation, bool relative);
          void setPositionalSpeedInDof(ContRandDist distribution, float value, float variation, bool relative);
          void setPositionalSpeedInUp(ContRandDist distribution, float value, float variation, bool relative);
          void setPositionalSpeedInRight(ContRandDist distribution, float value, float variation, bool relative);
          void setRotationalSpeedInDof(ContRandDist distribution, float value, float variation, bool relative);
          void setRotationalSpeedInUp(ContRandDist distribution, float value, float variation, bool relative);
          void setRotationalSpeedInRight(ContRandDist distribution, float value, float variation, bool relative);
          void setIntensityOverTime(int index, float value);
          void clearIntensityOverTime(int first, int last);

           
           
          float m_emitterSpeedScale;            
          bool m_startAtCreation;               
          bool m_looping;                       
          bool m_addEmitterSpeed;               
          float m_startProbability;             
          float m_intensityAtSpeed;             
          float m_lodDistance;                  
          RandomDistribution m_delay;           
          RandomDistribution m_timeToLive;      
          RandomDistribution m_intensity;       
          OverTimeDistribution m_intensityOverTime;  
          std::string m_template;               
          std::string m_alternateTemplates[5];  
          IObjectTemplate* m_alternateTemplateCache[5];  
          bool m_useCameraOrientation;          
          RandomDistribution m_relativePosition[3];  
          RandomDistribution m_positionalSpeed[3];   
          RandomDistribution m_rotationalSpeed[3];   
          RandomDistribution m_startRotation;   
          RandomDistribution m_zRotation;       
          float m_zRotationSnap;                
          bool m_hasOverDamage;                 
          bool m_noPhysics;                     
          bool m_addChild;                      
          bool m_showInFirstPerson;             
          bool m_showInThirdPerson;             
          bool m_moveToWaterSurface;            
          bool m_unknown476;                    
          int m_numAlternateTemplates;          
          bool m_randomizeGeomPart;             
          int m_geometryPartId;                 
};

class EntryPointTemplate : public SimpleObjectTemplate
{ public: BF2_TEMPLATE_LEAF(EntryPointTemplate);
          EntryPointTemplate();                                       
          virtual bool makeScript(io::IStream*);
          float getEntryRadius() const /* RECON: unverified */ { return m_entryRadius; }
          float m_entryRadius; };                                     

 
 
class EnvMapTemplate : public SimpleObjectTemplate
{ public: BF2_TEMPLATE_LEAF(EnvMapTemplate); BF2_TEMPLATE_LEAF_IBASE;
          EnvMapTemplate();                                          
          virtual void templateInitialize();                          
          virtual bool writeBinary(io::IStream*) const;               
          virtual bool readBinary(io::IStream*);                      
          virtual bool makeScript(io::IStream*);
          void setSize(float size);
          float getSize();
          void setIsStatic(bool isStatic);
          bool getIsStatic() const;
          void* m_envMap; };                                         

 
class GroundEffectBundleTemplate : public SimpleObjectTemplate
{ public: BF2_TEMPLATE_LEAF(GroundEffectBundleTemplate);
          GroundEffectBundleTemplate();
          virtual void templateInitialize();                          
          virtual bool makeScript(io::IStream*);                      
          float m_maxTriggerDistance; };                             

class HookLinkTemplate : public SimpleObjectTemplate
{ public: HookLinkTemplate();                                         
          BF2_TEMPLATE_LEAF(HookLinkTemplate); BF2_TEMPLATE_LEAF_IBASE; };

class LadderTemplate : public SimpleObjectTemplate                    
{
public:
    LadderTemplate();
    BF2_TEMPLATE_LEAF(LadderTemplate);
    BF2_TEMPLATE_LEAF_IBASE;

    void setSeatAnimationSystem(const std::string& name);
    const std::string& getSeatAnimationSystem();

private:
    friend class Ladder;
    friend class LadderContainer;
    friend class PlayerControlObject;

     
    anim::IAnimationSystemTemplate* m_seatAnimationSystem;
};

class RopeLinkTemplate : public SimpleObjectTemplate
{ public: RopeLinkTemplate();                                         
          BF2_TEMPLATE_LEAF(RopeLinkTemplate); BF2_TEMPLATE_LEAF_IBASE; };

 

class ZiplineRopeTemplate : public SimpleObjectTemplate
{ public: ZiplineRopeTemplate();                                      
          BF2_TEMPLATE_LEAF(ZiplineRopeTemplate); BF2_TEMPLATE_LEAF_IBASE;
           
           
          std::string m_ropeName;                                     
          float       m_lengthScale;                                  
};

 
 
class ZiplineTemplate : public SimpleObjectTemplate
{ public: ZiplineTemplate();                                          
          BF2_TEMPLATE_LEAF(ZiplineTemplate); BF2_TEMPLATE_LEAF_IBASE;

          void setZiplineSoldierHeight(float h);

            std::string _string168;       
            float m_searchRadius;         
                                                    
            float m_entryRadius;          
            float m_collisionStartRadius; 
            float m_ziplineSoldierHeight; 
            float _float17C;              
                                                    
                                                    
            float m_creationHeightOffset; 
                                                    
            float m_minZiplineLength;     
                                                    
            IPlayer* m_player;            

           
           
           
          bool createZiplineObject(IPlayer*, Mat4&, IObject*);
          bool checkForRopeCreation(IPlayer*, const Mat4&, const Vec3&, Vec3&,
                                    bool, IObject*) const;
          bool findRopeCollisionPoint(IPlayer*, const Vec3&, const Vec3&, Vec3&,
                                      bool, IObject*) const;
          bool checkForVerticalObstruction(Soldier*) const;

           
           
          void checkForEntry(IPlayer* player) const;
};

class DropVehicle;

 
 
class DropVehicleTemplate : public SimpleObjectTemplate               
{
public:
    DropVehicleTemplate();
    BF2_TEMPLATE_LEAF(DropVehicleTemplate);

private:
    friend class DropVehicle;
    friend struct GameTemplateConsoleAccess;      
      int m_destroyVehicleTime;    
};

 

class AreaObjectTemplate : public BundleTemplate
{ public: AreaObjectTemplate();
          BF2_TEMPLATE_LEAF(AreaObjectTemplate);
          virtual bool makeScript(io::IStream*);
          void addLinePoint(const Vec2&);
          void setTriggerRadius(float);
          float getTriggerRadius();
          std::vector<Vec2> m_linePoints;        
          float m_triggerRadius;                
          LocalBoundingBox m_areaBounds;         
};

 
class DestroyableWindowsBundleTemplate : public BundleTemplate        
{ public: DestroyableWindowsBundleTemplate();                         
          BF2_TEMPLATE_LEAF(DestroyableWindowsBundleTemplate); BF2_TEMPLATE_LEAF_IBASE;    
          virtual bool makeScript(io::IStream*);
          IObjectTemplate* getEffectTemplate(const LocalBoundingBox&);
#if !DEDICATED
          void setWindowSizeVector(Vec3 value);
          Vec3 getWindowSizeVector() const;
#endif
            float       respawnDelay;               
            bool        clientHitDetection;         
            char        _pad185[3];
            int         numWindows;                 
            Vec3  windowSizeVector;           
                                                              
                                                              
            std::string effectTemplateBaseName;     
            IObjectTemplate* m_effectTemplates[9];   
};

class DynamicBundleTemplate : public BundleTemplate
{ public: DynamicBundleTemplate();                                    
          BF2_TEMPLATE_LEAF(DynamicBundleTemplate);
          virtual void templateInitialize();                          
          virtual bool makeScript(io::IStream*);
            float respawnDelay;                             
                                                                      
};

 
class ObstacleTemplate : public BundleTemplate
{ public: ObstacleTemplate();
          BF2_TEMPLATE_LEAF(ObstacleTemplate);
          float m_unknown17C;                    
};

 
class SpringTemplate : public BundleTemplate
{ public: BF2_TEMPLATE_LEAF(SpringTemplate);
          SpringTemplate();                                           
          virtual void templateInitialize();                          
          virtual void setPhysicsNodeComponent(IObject*) const;       
          virtual bool makeScript(io::IStream*);
          float getStrength() const /* RECON: unverified */ { return m_strength; }            
          float getDamping() const /* RECON: unverified */ { return m_damping; }              
           
           
          void  setStrength(float v) /* RECON: unverified */ { m_strength = v; }              
           
          void  setDamping(float v)  /* RECON: unverified */ { m_damping = v; }               
           
            Vec3  m_positionalFixation;                     
            Vec3  m_axisFixation;                           
            float m_damping;                                
            float m_strength;                               
            bool  m_rotateUV;                               
            bool  m_fixAxisSpring; };                       


class TriggerableTargetTemplate : public BundleTemplate
{ public: BF2_TEMPLATE_LEAF(TriggerableTargetTemplate); BF2_TEMPLATE_LEAF_IBASE;
          TriggerableTargetTemplate();                              
          virtual bool makeScript(io::IStream*);
          int m_unresolved180;                                      
          unsigned int m_targetType;                                
          float m_movementSpeed;                                    
          int m_movementType;                                       
          bool m_clockwise;                                         
          float m_delayBeforeStart;                                 
          float m_delayBeforeCycle;                                 
          float m_delayBeforeEnd;                                   
          int m_cycles;                                             
          std::string m_unresolved1A4; };                           

class TriggerableTemplate : public BundleTemplate
{ public: BF2_TEMPLATE_LEAF(TriggerableTemplate); BF2_TEMPLATE_LEAF_IBASE;
          TriggerableTemplate();                                    
          virtual bool makeScript(io::IStream*);
          void setChance(float);
          void addTriggerableTarget(std::string);
           
          std::list<std::string> m_targetNames;
          int m_types;                                              
          float m_radius;                                           
          int m_triggerId;                                          
          float m_float190, m_float194, m_float198;                   
          bool m_bool19C, m_bool19D, m_bool19E; };                    

 
class UAVVehicleTemplate : public BundleTemplate
{ public: UAVVehicleTemplate();                                       
          BF2_TEMPLATE_LEAF(UAVVehicleTemplate); };

 
class RotorTemplate : public BundleTemplate                           
{ public: BF2_TEMPLATE_LEAF(RotorTemplate);
          RotorTemplate();                                            
          virtual bool makeScript(io::IStream*);
           
           
           
          void setRotationAxle(int axis);
            float m_changeLodAt;                            
            float m_tolerance;                              
            std::string m_engineName;                       
            float m_rotationSpeedMod;                       
            float m_rotationSpeedModBlur;                   
            int   m_rotationAxle; };                        

 
class LadderContainerTemplate : public PlayerControlObjectTemplate    
{ public: BF2_TEMPLATE_LEAF(LadderContainerTemplate); BF2_TEMPLATE_LEAF_IBASE;
          LadderContainerTemplate(); };

 
class ParachuteTemplate : public PlayerControlObjectTemplate          
{ public: BF2_TEMPLATE_LEAF(ParachuteTemplate);
          ParachuteTemplate();
          virtual bool makeScript(io::IStream*); };


 
 
 
 
class ZiplineContainerTemplate : public PlayerControlObjectTemplate   
{ public: BF2_TEMPLATE_LEAF(ZiplineContainerTemplate); BF2_TEMPLATE_LEAF_IBASE;
          ZiplineContainerTemplate(); };

 
 
class GrapplingHookRopeContainerTemplate : public PlayerControlObjectTemplate
{
public:
    BF2_TEMPLATE_LEAF(GrapplingHookRopeContainerTemplate);
    BF2_TEMPLATE_LEAF_IBASE;
    GrapplingHookRopeContainerTemplate();

private:
    friend class GrapplingHookRopeContainer;
      float m_float30C;                 
};

}  
}  
}  

#endif  

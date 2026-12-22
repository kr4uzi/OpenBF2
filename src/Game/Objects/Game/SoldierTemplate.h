/* RECON: partial */ #line 1 "Game/Objects/Game/SoldierTemplate.h"
 
 

#ifndef GAME_OBJECTS_SOLDIERTEMPLATE_H      
#define GAME_OBJECTS_SOLDIERTEMPLATE_H

#include "../Base/BundleTemplate.h"
#include "../ISoldierTemplate.h"
#include <string>
#include "../../../Math/Vec3.h"      

namespace dice {

 
namespace anim { class Skeleton; }

namespace hfe {
class Player;
namespace world {

struct GameTemplateConsoleAccess;

class SoldierTemplate : public BundleTemplate, public ISoldierTemplate
{
public:
     
    static bool m_drawSkeleton;
    static bool m_drawCollision;
    static int m_debugCharacterMode;

     
    friend class Soldier;
    friend class ::dice::hfe::Player;
    friend struct GameTemplateConsoleAccess;      

protected:
     
     
      volatile int   m_refCount3;

      float m_ridingWithDistMod;
      Vec3  m_ridingWithOffset;               

     
      Vec3  m_nameTagOffset;                  

      int   m_itemContainerType;

public:
     
     
     
     
     
      int   m_inventorySize;

protected:

     
      Vec3  m_poseCameraPosition[4];          

      float m_manDownCameraOffsetInDof;
      float m_manDownCameraOffsetInUp;

     
     
      float m_sprintRecoverTime;
      float m_sprintDissipationTime;
      float m_sprintLimit;
      float m_sprintLossAtJump;
      float m_gasMaskSprintFactor;
     
     
      unsigned int m_unresolved1F4[4];
     
     
      std::string m_unresolved204;
      mutable IObjectTemplate* m_unresolved208;
      unsigned int m_unresolved20C[3];

     
      anim::Skeleton* m_skeleton1P;
      void*       m_animationSystem1P;
      std::string m_geometry1P;               
      anim::Skeleton* m_skeleton3P;
      void*       m_animationSystem3P;
      std::string m_geometry3P;               
      int   _dword230;                        
     
      Mat4  m_bone0InverseTransform;          

     
      IObjectTemplate* m_weapObjTemplate;
      float m_ragdollLandedDelay;             
      std::string m_soundFilter;

     
     
    void resolveTemplateCache() const;

public:
     
     
     
    virtual ~SoldierTemplate() ;

     
     
    virtual void addRef() ;
    virtual int getRef() ;
    virtual int release() ;
    virtual void* queryInterface(unsigned int iid) const ;
    virtual bool makeScript(io::IStream* stream) ;

     
    virtual void templateInitialize() ;

     
    SoldierTemplate()
        : m_refCount3(1)
        , m_ridingWithDistMod(1.0f)
        , m_itemContainerType(-1)
        , m_inventorySize(6)
        , m_manDownCameraOffsetInDof(0.06f)
        , m_manDownCameraOffsetInUp(0.05f)
        , m_sprintRecoverTime(30.0f)
        , m_sprintDissipationTime(20.0f)
        , m_sprintLimit(0.2f)
        , m_sprintLossAtJump(0.0f)
        , m_gasMaskSprintFactor(1.5f)
         
         
        , m_unresolved204()
        , m_unresolved208(0)
        , m_skeleton1P(0)
        , m_animationSystem1P(0)
        , m_skeleton3P(0)
        , m_animationSystem3P(0)
        , m_weapObjTemplate(0)
        , m_ragdollLandedDelay(4.0f)
    /* RECON: unverified */ {
        m_unresolved1F4[0] = 0x41A00000u;
        m_unresolved1F4[1] = 0x40A00000u;
        m_unresolved1F4[2] = 0x3F000000u;
        m_unresolved1F4[3] = 0x3E4CCCCDu;
        m_unresolved20C[0] = 0x3CA3D70Au;
        m_unresolved20C[1] = 0x3F733333u;
        m_unresolved20C[2] = 0x3E4CCCCDu;
        m_ridingWithOffset.x = 0.0f; m_ridingWithOffset.y = 0.0f; m_ridingWithOffset.z = 0.0f;
         
        m_nameTagOffset.x = 0.0f; m_nameTagOffset.y = 0.7f; m_nameTagOffset.z = 0.0f;

        for (int i = 0; i < 4; ++i)
        {
            m_poseCameraPosition[i].x = 0.0f;
            m_poseCameraPosition[i].y = 0.0f;
            m_poseCameraPosition[i].z = 0.0f;
        }
         
        m_poseCameraPosition[3].y = 0.3f;

         
         
        for (int i = 0; i < 16; ++i)
            m_bone0InverseTransform.m[i] = 0.0f;
        m_bone0InverseTransform.m[0]  = 1.0f;
        m_bone0InverseTransform.m[5]  = 1.0f;
        m_bone0InverseTransform.m[10] = 1.0f;
        m_bone0InverseTransform.m[15] = 1.0f;

        initAnimation();
    }

     
    virtual void setNameTagOffset(Vec3 value);
    virtual const Vec3& getNameTagOffset() { return m_nameTagOffset; }
    virtual void setRidingWithOffset(Vec3 value);
    virtual const Vec3& getRidingWithOffset() { return m_ridingWithOffset; }
     
    virtual void setRidingWithDistMod(float value) { m_ridingWithDistMod = value; }
    virtual float getRidingWithDistMod() { return m_ridingWithDistMod; }
     
    virtual void setManDownCameraOffsetInDof(float value) { m_manDownCameraOffsetInDof = value; }
    virtual float getManDownCameraOffsetInDof() const { return m_manDownCameraOffsetInDof; }
    virtual void setManDownCameraOffsetInUp(float value) { m_manDownCameraOffsetInUp = value; }
    virtual float getManDownCameraOffsetInUp() const { return m_manDownCameraOffsetInUp; }
    virtual int getInventorySize()  { return m_inventorySize; }
    virtual float getListenerObstruction() const { return 0.0f; }
    virtual void setListenerObstruction(float) {}

     
    const Vec3& getNameTagOffset() const      /* RECON: unverified */ { return m_nameTagOffset; }
    const Vec3& getRidingWithOffset() const   /* RECON: unverified */ { return m_ridingWithOffset; }
    float getRidingWithDistMod() const        /* RECON: unverified */ { return m_ridingWithDistMod; }
    int   getItemContainerType() const        /* RECON: unverified */ { return m_itemContainerType; }
    int   getInventorySize() const            /* RECON: unverified */ { return m_inventorySize; }    
     
    const std::string& getSoundFilter() const /* RECON: unverified */ { return m_soundFilter; }
     
    void setSoundFilter(const std::string& f) /* RECON: unverified */ { m_soundFilter = f; }

     
     
     
     
    void poseCameraPosition(int pose, const Vec3& p)
    /* RECON: unverified */ {
        m_poseCameraPosition[pose].x = 0.0f;
        m_poseCameraPosition[pose].y = p.y;
        m_poseCameraPosition[pose].z = 0.0f;
    }
    const Vec3& getPoseCameraPosition(int pose) const /* RECON: unverified */ { return m_poseCameraPosition[pose]; }

     
     
     
    anim::Skeleton* getSkeleton1P() const /* RECON: unverified */ { return m_skeleton1P; }
    anim::Skeleton* getSkeleton3P() const /* RECON: unverified */ { return m_skeleton3P; }
    float getSprintRecoverTime() const     /* RECON: unverified */ { return m_sprintRecoverTime; }       
    float getSprintDissipationTime() const /* RECON: unverified */ { return m_sprintDissipationTime; }   
    float getSprintLimit() const           /* RECON: unverified */ { return m_sprintLimit; }             

    void* getAnimationSystem1P() const   /* RECON: unverified */ { return m_animationSystem1P; }
    void* getAnimationSystem3P() const   /* RECON: unverified */ { return m_animationSystem3P; }

     
     
    void skeleton1P(const std::string& name);
    void skeleton3P(const std::string& name);

     
     
    void setSkeletonCollisionBone(const std::string& name, int material, const Vec3& offset,
                                  float radius, float length);

     
     
    void animationSystem1P(const std::string& name);
    void animationSystem3P(const std::string& name);

     
     
    void initAnimation();
    void releaseAnimation();

     
    virtual void* queryImplementation(unsigned int classId);

     
    virtual unsigned int getClassID() const;                            

    virtual IObject* createObject() const;
};

}  
}  
}  

#endif  

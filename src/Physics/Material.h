/* RECON: partial */ #line 1 "Physics/Material.h"
 
 
 

#ifndef PHYSICS_MATERIAL_H      
#define PHYSICS_MATERIAL_H

#include <string>

namespace dice {
namespace hfe {
namespace world {

class IMaterial
{
public:
    virtual ~IMaterial() {}                                             
    virtual int   getType() const = 0;                                  
    virtual void  setType(int type) = 0;                                
    virtual void  setName(const std::string& name) = 0;                 
    virtual std::string getName() = 0;                                  
    virtual void  setFriction(float v) = 0;                             
    virtual float getFriction() const = 0;                              
    virtual void  setElasticity(float v) = 0;                           
    virtual float getElasticity() const = 0;                            
    virtual void  setResistance(float v) = 0;                           
    virtual float getResistance() const = 0;                            
    virtual void  setProjectileCollisionHardness(float v) = 0;          
    virtual float getProjectileCollisionHardness() const = 0;           
    virtual void  setDamageLoss(float v) = 0;                           
    virtual float getDamageLoss() const = 0;                            
    virtual void  setMinDamageLoss(float v) = 0;                        
    virtual float getMinDamageLoss() const = 0;                         
    virtual void  setMaxDamageLoss(float v) = 0;                        
    virtual float getMaxDamageLoss() const = 0;                         
    virtual void  setPenetrationDeviation(float v) = 0;                 
    virtual float getPenetrationDeviation() const = 0;                  
    virtual void  setOverrideNeverPenetrate(bool b) = 0;                
    virtual bool  getOverrideNeverPenetrate() const = 0;                
    virtual void  setHasWaterPhysics(bool b) = 0;                       
    virtual bool  getHasWaterPhysics() const = 0;                       
    virtual void  setIsBarbwire(bool b) = 0;                            
    virtual bool  getIsBarbwire() const = 0;                            
    virtual void  setIsOneSided(bool b) = 0;                            
    virtual bool  getIsOneSided() const = 0;                            
    virtual void  setIsSeeThrough(bool b) = 0;                          
    virtual bool  getIsSeeThrough() const = 0;                          
};

class Material : public IMaterial
{
public:
    Material()
        : m_type(1), m_friction(1.0f), m_elasticity(0.0f), m_resistance(0.01f),
          m_projectileCollisionHardness(0.0f), m_damageLoss(-1.0f), m_minDamageLoss(0.0f),
          m_maxDamageLoss(100000.0f), m_penetrationDeviation(0.1f),
          m_overrideNeverPenetrate(false), m_hasWaterPhysics(false), m_isBarbwire(false),
          m_isOneSided(false), m_isSeeThrough(false)
    /* RECON: unverified */ {}
     
    virtual ~Material() /* RECON: different 33:43221 33:67037 */ {}

    virtual int   getType() const                       { return m_type; }
    virtual void  setType(int type)                     { m_type = type; }
    virtual void  setName(const std::string& name)      { m_name = name; }
    virtual std::string getName()                       { return m_name; }
    virtual void  setFriction(float v)                  { m_friction = v; }
    virtual float getFriction() const                   { return m_friction; }
    virtual void  setElasticity(float v)                { m_elasticity = v; }
    virtual float getElasticity() const                 { return m_elasticity; }
    virtual void  setResistance(float v)                { m_resistance = v; }
    virtual float getResistance() const                 { return m_resistance; }
    virtual void  setProjectileCollisionHardness(float v) { m_projectileCollisionHardness = v; }
    virtual float getProjectileCollisionHardness() const  { return m_projectileCollisionHardness; }
    virtual void  setDamageLoss(float v)                { m_damageLoss = v; }
    virtual float getDamageLoss() const                 { return m_damageLoss; }
    virtual void  setMinDamageLoss(float v)             { m_minDamageLoss = v; }
    virtual float getMinDamageLoss() const              { return m_minDamageLoss; }
    virtual void  setMaxDamageLoss(float v)             { m_maxDamageLoss = v; }
    virtual float getMaxDamageLoss() const              { return m_maxDamageLoss; }
    virtual void  setPenetrationDeviation(float v)      { m_penetrationDeviation = v; }
    virtual float getPenetrationDeviation() const       { return m_penetrationDeviation; }
    virtual void  setOverrideNeverPenetrate(bool b)     { m_overrideNeverPenetrate = b; }
    virtual bool  getOverrideNeverPenetrate() const     { return m_overrideNeverPenetrate; }
    virtual void  setHasWaterPhysics(bool b)            { m_hasWaterPhysics = b; }
    virtual bool  getHasWaterPhysics() const            { return m_hasWaterPhysics; }
    virtual void  setIsBarbwire(bool b)                 { m_isBarbwire = b; }
    virtual bool  getIsBarbwire() const                 /* RECON: different 33:55936 */ { return m_isBarbwire; }
    virtual void  setIsOneSided(bool b)                 { m_isOneSided = b; }
    virtual bool  getIsOneSided() const                 { return m_isOneSided; }
    virtual void  setIsSeeThrough(bool b)               { m_isSeeThrough = b; }
    virtual bool  getIsSeeThrough() const               { return m_isSeeThrough; }

private:
    std::string m_name;                           
    int   m_type;                                 
    float m_friction;                             
    float m_elasticity;                           
    float m_resistance;                           
    float m_projectileCollisionHardness;          
    float m_damageLoss;                           
    float m_minDamageLoss;                        
    float m_maxDamageLoss;                        
    float m_penetrationDeviation;                 
    bool  m_overrideNeverPenetrate;               
    bool  m_hasWaterPhysics;                      
    bool  m_isBarbwire;                           
    bool  m_isOneSided;                           
    bool  m_isSeeThrough;                         
};

}  
}  
}  

#endif  

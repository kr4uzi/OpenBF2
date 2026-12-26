#line 1 "Game/Objects/Projectiles/GenericProjectileTemplate.h"
 
 
 
 

#ifndef GAME_OBJECTS_PROJECTILES_GENERICPROJECTILETEMPLATE_H    
#define GAME_OBJECTS_PROJECTILES_GENERICPROJECTILETEMPLATE_H

#include <string>
#include "../Base/BundleTemplate.h"
#include "../../../Core/Random.h"

namespace dice {
namespace hfe {
namespace world {

class Material;       

 
 
 
 
class IProjectileObjectTemplate
{
public:
    virtual void  addRef() = 0;                                           
    virtual int   getRef() = 0;                                           
    virtual int   release() = 0;                                          
    virtual void* queryInterface(unsigned int) const = 0;                 
    virtual RandomDistribution& getTimeToLive() = 0;                      
    virtual void  setDamageMandownSoldiers(bool) = 0;                     
    virtual bool  getDamageMandownSoldiers() const = 0;                   
    virtual void  setTracerTemplateName(const std::string&) = 0;          
    virtual const std::string& getTracerTemplateName() const = 0;         
    virtual IObjectTemplate* getTracerTemplate() const = 0;               
    virtual void  setTracerInterval(int) = 0;                             
    virtual int   getTracerInterval() const = 0;                          
    virtual void  setLocalPredictOnClient(bool) = 0;                      
    virtual bool  getLocalPredictOnClient() const = 0;
};

 
 
class GenericProjectileTemplate : public BundleTemplate, public IProjectileObjectTemplate
{
     
    friend class GenericProjectile;

public:
    GenericProjectileTemplate();                               

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;      

    virtual unsigned int getClassID() const;                   
    virtual ~GenericProjectileTemplate();                      
    virtual void templateInitialize();                         
    virtual void* queryImplementation(unsigned int classId);   
    virtual IObject* createObject() const;                     
    virtual void preCache() const;                             
                                                               
    virtual bool makeScript(io::IStream*);

     
     
    virtual void setGeometry(const std::string& geometry);

     
    virtual RandomDistribution& getTimeToLive();               
    virtual void  setDamageMandownSoldiers(bool);
    virtual bool  getDamageMandownSoldiers() const;
    virtual void  setLocalPredictOnClient(bool);
    virtual bool  getLocalPredictOnClient() const;
    virtual void  setTracerTemplateName(const std::string&);   
    virtual const std::string& getTracerTemplateName() const;
    virtual IObjectTemplate* getTracerTemplate() const;        
                                                               
                                                               
    virtual void  setTracerInterval(int);                      
    virtual int   getTracerInterval() const;

     
    IObjectTemplate* getWaterTracerTemplate() const;           
                                                               
    void  setArmingDelay(float seconds);                       
                                                               
    float getMinDamage() const;                                

     
    int             m_refCount;                                
    RandomDistribution m_timeToLive;                           
     
    Material*       m_field198;                                
     
     
    float           m_maxTracerScaler;                         
    float           m_minTracerScaler;                         
    float           m_tracerScaler;                            
                                                               
    float           m_tracerSizeModifier;                      
    float           m_timeToRemoveTK;                          
                                                               
    float           m_field1B0;                                
     
     
     
     
    std::string     m_tracerTemplateName;                      
    mutable IObjectTemplate* m_tracerTemplate;                 
    std::string     m_waterTracerTemplateName;                 
    mutable IObjectTemplate* m_waterTracerTemplate;            
    int             m_tracerInterval;                          
     
    float           m_tracerConvergeDistance;                  
    float           m_armingDelay;                             
    int             m_armingDelayTicks;                        
    float           m_field1D4;                                
    int             m_field1D8;                                
                                                               
    float           m_projectileDamage;                        
                                                               
                                                               
    float           m_minDamage;                               
     
    float           m_distToStartLoseDamage;                   
    float           m_distToMinDamage;                         
    float           m_field1EC, m_field1F0;                    
     
    unsigned char   m_hasOnTimeEffect;                         
    unsigned char   m_invisible;                               
    unsigned char   m_addToProjectileList;                     
    unsigned char   m_useProjectileCamera;                     
    unsigned char   m_byte1F8;                                 
    unsigned char   m_damageMandownSoldiers;                   
    unsigned char   m_byte1FA;                                 
    int             m_field1FC;                                
    unsigned char   m_localPredictOnClient;                    
    float           m_field204;                                
     
     
    std::string     m_string208;                               
    std::string     m_string20C;                               
    IObjectTemplate* m_field210;                               
    IObjectTemplate* m_field214;                               
     
    unsigned char   m_detonateAfterProjectileStopped;          
    float           m_detonateAfterProjectileStoppedMinSpeed;  
    unsigned char   m_canPickup;                               
};

}  
}  
}  

#endif

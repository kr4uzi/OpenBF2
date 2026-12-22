#line 1 "Game/Objects/Fx/EffectBundleTemplate.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_FX_EFFECTBUNDLETEMPLATE_H      
#define GAME_OBJECTS_FX_EFFECTBUNDLETEMPLATE_H

#include <string>
#include <vector>
#include "../../../Core/Random.h"        
#include "EffectProperties.h"
#include "../Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class EffectBundle;

class EffectBundleTemplate : public BundleTemplate, public EffectProperties
{
public:
     
     
    class EffectInfo : public TemplateInfo
    {
    public:
        explicit EffectInfo(const std::string& templateName);
        int m_field54;                              
        int m_field58;                              
    };

    EffectBundleTemplate();                                    

    virtual unsigned int getClassID() const;                   
    virtual ~EffectBundleTemplate();                           
                                                               
    virtual void templateInitialize();                         
                                                               
    virtual void* queryImplementation(unsigned int classId);   
    virtual IObject* createObject() const;                     
    virtual void preCache() const;                             
    virtual bool makeScript(io::IStream*);                     
    virtual bool makeMemberScript(const TemplateInfo*, io::IStream*);    
    virtual TemplateInfo* createTemplateInfo(const std::string&);        

    virtual void  setEmitFrequencyScaleFactorLowerBound(float);    
    virtual float getEmitFrequencyScaleFactorLowerBound() const;

    bool physicsUsed() const;
    void preCacheGeoms() const;                               
    void addBundleInstances(EffectBundle*) const;              
    friend class EffectBundle;  

     
    float           m_field2D8, m_field2DC;                    
     
     
     
    RandomDistribution m_dist2E0;                              
    RandomDistribution m_dist2F4;                              
    float           m_field308;                                
    float           m_emitFrequencyScaleFactorLowerBound;      
    float           m_field310;                                
    unsigned char   m_byte314;
    std::vector<unsigned int> m_vec318;                        
    struct Elem64 { char _opaque[64]; };                       
    std::vector<Elem64> m_vec324;
    int             m_field330, m_field334;
    unsigned char   m_byte338, m_byte339, m_byte33A;
    int             m_field33C;
};

}  
}  
}  

#endif

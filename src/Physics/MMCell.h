/* RECON: partial */ #line 1 "Physics/MMCell.h"
 
 
 
 
 

#ifndef PHYSICS_MMCELL_H               
#define PHYSICS_MMCELL_H

#include <map>

namespace dice {
namespace hfe {
namespace world {

class IObjectTemplate;

class IMMCell
{
public:
     
     
     
    virtual ~IMMCell() = 0;                                                      

    virtual void  setDamageMod(float mod)                               = 0;     
    virtual float getDamageMod()                                        = 0;     

    virtual void  setEffectTemplate(IObjectTemplate* t)                 = 0;     
    virtual void  setEffectTemplate(int index, IObjectTemplate* t)      = 0;     
    virtual IObjectTemplate* getEffectTemplate(int index, bool b)       = 0;     

    virtual void  setDecalTemplate(IObjectTemplate* t)                  = 0;     
    virtual void  setDecalTemplate(int index, IObjectTemplate* t)       = 0;     
    virtual IObjectTemplate* getDecalTemplate(int index, bool b)        = 0;     

    virtual void  setSoundTemplate(IObjectTemplate* t)                  = 0;     
    virtual void  setSoundTemplate(int index, IObjectTemplate* t)       = 0;     
    virtual IObjectTemplate* getSoundTemplate(int index, bool b)        = 0;     

     
     
    virtual void* getSound(int index, bool b)                           = 0;     
};

inline IMMCell::~IMMCell() /* RECON: unverified */ {}

 
class MMCell : public IMMCell
{
public:
     
     
    struct CellSound
    {
        IObjectTemplate* soundTemplate;      
        void*            sound;              
    };

    MMCell();
    virtual ~MMCell();

    virtual void  setDamageMod(float mod);
    virtual float getDamageMod();

    virtual void  setEffectTemplate(IObjectTemplate* t);                         
    virtual void  setEffectTemplate(int index, IObjectTemplate* t);
    virtual IObjectTemplate* getEffectTemplate(int index, bool fallback);

    virtual void  setDecalTemplate(IObjectTemplate* t);                          
    virtual void  setDecalTemplate(int index, IObjectTemplate* t);
    virtual IObjectTemplate* getDecalTemplate(int index, bool fallback);

    virtual void  setSoundTemplate(IObjectTemplate* t);                          
    virtual void  setSoundTemplate(int index, IObjectTemplate* t);
    virtual IObjectTemplate* getSoundTemplate(int index, bool fallback);

    virtual void* getSound(int index, bool fallback);

private:
     
     
    friend class MaterialManager;

     
     
    CellSound* getCellSound(int index, bool fallback);

    std::map<unsigned int, IObjectTemplate*> m_effectTemplates;      
    std::map<unsigned int, IObjectTemplate*> m_decalTemplates;       
    std::map<unsigned int, CellSound>        m_soundTemplates;       
    float                                    m_damageMod;            
};

 
 
void killMMCell(const IMMCell* cell);

}  
}  
}  

#endif  

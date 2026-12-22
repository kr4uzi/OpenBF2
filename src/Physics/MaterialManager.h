/* RECON: partial */ #line 1 "Physics/MaterialManager.h"
 
 
 

#ifndef PHYSICS_MATERIALMANAGER_H      
#define PHYSICS_MATERIALMANAGER_H

#include <map>
#include <string>

#include "../Core/IBase.h"
#include "../Core/Ids.h"
#include "../Core/Hash.h"      

namespace dice {
namespace hfe {

namespace io { class IStream; }

namespace world {

class IMMCell;
class Material;
class IObjectTemplate;

 
 
class IMaterialManager : public IBase
{
protected:
    ~IMaterialManager() /* RECON: unverified */ {}
};

class MaterialManager : public IMaterialManager
{
public:
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    MaterialManager();

     
    virtual void  setAttMaterial(unsigned int id);               
     
     
    virtual Material* createMaterial(const std::string& n);
    virtual unsigned int getAttMaterial() const;                 
    virtual void  removeMaterial(unsigned int id);
    virtual unsigned int getMaterialId(const std::string& n);
     
     
    virtual Material* getMaterialPtr(unsigned int id);

     
     
    virtual Material* getMaterialPtr();                          

     
    virtual const std::map<unsigned int, Material*>& getMaterialMap();   

    virtual void  setSpeedDamage(float v);                       
    virtual float getSpeedDamage() const;                        
    virtual void  setDefaultDamage(float v);                     
    virtual float getDefaultDamage() const;                      
    virtual void  setDefMaterial(unsigned int id);
    virtual unsigned int getDefMaterial() const;                 

     
     
     
     
    virtual IMMCell* getCreateCell(unsigned int a, unsigned int b);   
    virtual IMMCell* getCreateCell();
    virtual IMMCell* getCell(unsigned int a, unsigned int b);
    virtual IMMCell* getCell();

    virtual float getDamageMod(unsigned int a, unsigned int b);
    virtual void* getEffectTemplate(unsigned int a, unsigned int b, int i);
    virtual void* getDecalTemplate(unsigned int a, unsigned int b, int i);
    virtual IObjectTemplate* getSoundTemplate(unsigned int a, unsigned int b, int i);
    virtual void* getSound(unsigned int a, unsigned int b, int i, bool f);

    virtual float getFrictionForMaterial(unsigned int id);
    virtual float getElasticityForMaterial(unsigned int id);
    virtual float getResistanceForMaterial(unsigned int id);

     
     
    virtual void  removeAll();                                        
    virtual bool  saveMaterials(io::IStream* out);
    virtual bool  saveCells(io::IStream* out);
    virtual Material* getMaterialByName(const std::string& n);
    virtual Material* getMaterialById(unsigned int id);

     
    virtual ~MaterialManager();

    static IBase* create(unsigned int iid, IBase* outer);

private:
     
     
     
     
     
      volatile int m_refCount;                        

     
     
      std::map<unsigned int, Material*> m_materials;    
                                                                  

      int m_unknown10;     

      unsigned int m_attMaterial;     
      unsigned int m_defMaterial;     
      float m_speedDamage;            
      float m_defaultDamage;          

     
     
    Hash<unsigned int, IMMCell*, UIntHashFunc> m_cells;
};

}  
}  
}  

#endif  

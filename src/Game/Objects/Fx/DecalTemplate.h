#line 1 "Game/Objects/Fx/DecalTemplate.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_FX_DECALTEMPLATE_H      
#define GAME_OBJECTS_FX_DECALTEMPLATE_H

#include "../ObjectTemplate.h"
#include "../../../Geom/DecalSystem/IDecalTemplate.h"    

namespace dice {
namespace hfe {
namespace world {

class DecalTemplate : public ObjectTemplate
{
public:
    DecalTemplate();                                           

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                                   
    virtual void* queryInterface(unsigned int iid) const;      
                                                               
    virtual unsigned int getClassID() const;                   
    virtual ~DecalTemplate();                                  
    virtual void templateInitialize();                         
    virtual bool writeBinary(io::IStream*) const;              
    virtual bool readBinary(io::IStream*);                     
    virtual void* queryImplementation(unsigned int classId);   
    virtual IObject* createObject() const;                     
    virtual bool makeScript(io::IStream*);                     

     
     
     
    void  setSize(float size);                                 
    float getSize();                                           
    void  setRotation(float rotation);                         
    float getRotation() const;                                 
    void  setRandomRotation(float randomRotation);             
    float getRandomRotation() const;                           
    void  setColor(const Vec3& color);                         
    Vec3  getColor() const;                                    
    void  setRandomSize(float randomSize);                     
    float getRandomSize() const;                               
    void  setUsedOnTransparentMaterials(bool used);            
    bool  getUsedOnTransparentMaterials() const;               
    void  setIsStatic(bool isStatic);                          
    bool  getIsStatic() const;                                 
    void  setDecalTextureName(const std::string& name);        
    const std::string& getDecalTextureName() const;            
    void  setRandomColorIntensity(float intensity);            
    float getRandomColorIntensity() const;                     
    void  setAnimationEnable(bool enable);                     
    bool  getAnimationEnable() const;                          
    void  setAnimationRandomizedStartFrame(bool randomized);   
    bool  getAnimationRandomizedStartFrame() const;            
    void  setAnimationSpeed(float speed);                      
    float getAnimationSpeed() const;                           
    void  setAnimationFrameWidth(unsigned int width);          
    unsigned int getAnimationFrameWidth() const;               
    void  setAnimationFrameHeight(unsigned int height);        
    unsigned int getAnimationFrameHeight() const;              
    void  setAnimationFrameWidthRelative(float width);         
    void  setAnimationFrameHeightRelative(float height);       
    void  setAnimationFrameCount(unsigned int count);          
    unsigned int getAnimationFrameCount() const;               
    void  setAnimationFrameCountX(unsigned int count);         
    unsigned int getAnimationFrameCountX() const;              

    volatile int    m_refCount;                                         
     
     
     
    geom::IDecalTemplate* m_decal;
};

}  
}  
}  

#endif

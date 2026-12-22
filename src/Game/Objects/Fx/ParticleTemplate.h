#line 1 "Game/Objects/Fx/ParticleTemplate.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_FX_PARTICLETEMPLATE_H      
#define GAME_OBJECTS_FX_PARTICLETEMPLATE_H

#include <string>
#include <utility>
#include <vector>
#include "../ObjectTemplate.h"
#include "../../../Math/Vec3.h"
#include "../../../Core/Random.h"
#include "../../../Core/OverTimeDistribution.h"  

namespace dice {
namespace hfe {

namespace world {

 
 
 
 
 
class IParticleTemplate
{
public:
    virtual void  addRef() = 0;                               
    virtual int   getRef() = 0;                               
    virtual int   release() = 0;                              
    virtual void* queryInterface(unsigned int) const = 0;     
    virtual void  setGeometry(const std::string&) = 0;        
    virtual const std::string& getGeometry() = 0;             
};

 
 
class ParticleTemplate : public ObjectTemplate, public IParticleTemplate
{
public:

    ParticleTemplate();                                        

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                                   
    virtual void* queryInterface(unsigned int iid) const;      
    virtual unsigned int getClassID() const;                   
    virtual ~ParticleTemplate();                               
    virtual void* queryImplementation(unsigned int classId);   
    virtual IObject* createObject() const;                     
                                                               

     
     
    virtual void setPhysicsNodeComponent(IObject*) const;
    virtual void setResponsePhysicsComponent(IObject*) const;

     
     
    virtual void setCollisionMesh(const std::string& mesh);
    virtual const std::string& getCollisionMesh() const;

    virtual std::vector<std::pair<std::string, unsigned int> >* getMaterialVector();
    virtual void setMaterial(int material);
    virtual int  getMaterial() const;                          
                                                               
     
     
     
    virtual bool makeScript(io::IStream*);                     

    virtual void setGeometry(const std::string& geometry);     
    virtual const std::string& getGeometry();
    virtual void setGeometryPart(int part);
    virtual void setCollisionPart(int part);
    virtual void mapMaterial(unsigned int index, const std::string& name,
                             unsigned int material);           

     
    void setTransparencyGraph(const Vec4& v);
    const Vec4& getTransparencyGraph() const;
#if !DEDICATED
     
    void setDragOffset(const Vec3& value);
    void setCenterOfMassOffset(const Vec3& value);
    void setCenterOfCollisionOffset(const Vec3& value);
    void setInertiaModifier(const Vec3& value);
    void setSizeModifier(const Vec3& value);
#endif

     
     
     
    void checkPhysicsTypes();

     
    void setTimeToLive(ContRandDist distribution, float value, float variation, bool relative);
    void setSize(ContRandDist distribution, float value, float variation, bool relative);
    void setGravityModifier(ContRandDist distribution, float value, float variation, bool relative);
    void setDrag(ContRandDist distribution, float value, float variation, bool relative);
     
    void setSizeOverTime(int index, float value);
    void setGravityModifierOverTime(int index, float value);
    void setDragOverTime(int index, float value);
    void clearSizeOverTime(int first, int last);
    void clearGravityModifierOverTime(int first, int last);
    void clearDragOverTime(int first, int last);

     
     
     
     
    const IObjectTemplate* getCollisionEffectTemplate() const;

     
    int             m_refCount;                                
    std::string     m_geometry;                                
     
     
     
     
    IBase*          m_geometryTemplate;                        
    std::string     m_collisionMesh;                           
     
     
    bool            m_hasCollisionPhysics;                     
     
     
     
     
    unsigned int    m_collisionGroups;                         
     
     
     
    bool            m_hasPointPhysics;                         
    bool            m_hasRotationalPointPhysics;               
    bool            m_hasResponsePhysics;                      
     
    int             m_physicsType;                             
     
    bool            m_hasMobilePhysics;                        
     
    int             m_permanentGrip;                           
    int             m_geometryPart;                            
    int             m_collisionPart;                           
    Vec3            m_dragOffset;                              
    float           m_mass;                                    
    Vec3            m_centerOfMassOffset;                      
    Vec3            m_centerOfCollisionOffset;                 
    Vec3            m_inertiaModifier;                         
    float           m_sampledValue;                            
     
     
     
     
    unsigned char   m_isSleeping : 1;                          
     
     
    bool            m_usedOnTransparentSurface;                
    unsigned char   _pad9E[2];
     
    float           m_floaterMod;                              
     
    int             m_otherCollisionLod;                       
     
     
    Vec3            m_sizeModifier;                            
     
     
     
    RandomDistribution m_timeToLive;                           
    RandomDistribution m_size;                                 
    RandomDistribution m_transparency;                         
    RandomDistribution m_gravityModifier;                      
    RandomDistribution m_drag;                                 
     
    OverTimeDistribution m_alphaOverTime;                      
    OverTimeDistribution m_sizeOverTime;                       
    OverTimeDistribution m_gravityModifierOverTime;            
    OverTimeDistribution m_dragOverTime;                       
    Vec4            m_transparencyGraph;                       
    std::vector<std::pair<std::string, unsigned int> > m_materialVector;    
    int             m_material;                                
     
     
    std::string     m_collisionEffectName;                     
     
    mutable const IObjectTemplate* m_collisionEffectTemplate;  
};

}  
}  
}  

#endif

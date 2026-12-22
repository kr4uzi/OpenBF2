/* RECON: partial */ #line 1 "Game/Objects/Base/SimpleObject.h"
 
 

#ifndef GAME_OBJECTS_BASE_SIMPLEOBJECT_H
#define GAME_OBJECTS_BASE_SIMPLEOBJECT_H

#include "../Object.h"

namespace dice {
namespace hfe {
class SimpleObjectNetworkable;
namespace geom { class IGeometryTemplate; }
namespace world {

class SimpleObjectTemplate;

 
bool setGeometry(IObject* object, const std::string& geometry);
#if !DEDICATED
 
 
bool setGeometry(IObject* object, geom::IGeometryTemplate* geometryTemplate);
#endif

class SimpleObject : public Object
{
public:
    explicit SimpleObject(const SimpleObjectTemplate* objectTemplate);
    virtual ~SimpleObject();

    virtual void init();
    virtual void disableCachedObject();
    virtual void enableCachedObject();
     
     
    void purgePortalPassingObject();
    virtual void destroy(bool force);
    virtual void handleVisualUpdate(float, float);
    virtual void handleUpdate(float, unsigned int);
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual int getGeometryPart() const;
    virtual int getMaterial() const;
    virtual void* getDecalObject() const;
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual std::string getArmorInfo();
    virtual void initNetworkableComp();

     
     
     
    unsigned char getReplicationState() const /* RECON: unverified */ { return m_replicationState; }

protected:
     
    void aiObjectCreate();

private:
     
    void aiObjectCreateWithInstance();

     
     
    void initAiObjectAndPortal();

     
    void enableAiObjectAndPortal();

protected:
     
     
     
    struct AnimatedUV
    {
        AnimatedUV();
        float    m_translation[2];    
        float    m_rotation;          
        Vec3     m_lastPosition;      
        IObject* m_rotateSource;      
        bool     m_firstSample;       
    };

    AnimatedUV* m_animatedUV;        
    void* m_decalObject;             
    unsigned char m_replicationState;  
                                       
    friend class ObjectSpawner;
     
     
    friend class ::dice::hfe::SimpleObjectNetworkable;
};

}  
}  
}  

#endif  

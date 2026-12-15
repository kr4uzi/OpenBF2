#ifndef GAME_OBJECTS_SIMPLEOBJECTTEMPLATE_H
#define GAME_OBJECTS_SIMPLEOBJECTTEMPLATE_H

#include <string>
#include <utility>
#include <vector>

#include "../ObjectTemplate.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace ai { class AIObjectUnit; class WeaponObject; class BFCollisionHandler; class BFObjectEnvironment; }
namespace world {

class ArtilleryHandler;
class PreDestinedFollowComp;
struct BaseTemplateConsoleAccess;

void turnOffChildFloaters(IObject* object);

class ISimpleObjectTemplate : public IBase
{
public:
    virtual void setGeometry(const std::string&) = 0;
    virtual const std::string& getGeometry() = 0;
    virtual void mapMaterial(unsigned int, const std::string&, unsigned int) = 0;
    virtual std::vector<std::pair<std::string, unsigned int> >* getMaterialVector() = 0;
    virtual void setCollisionMesh(const std::string&) = 0;
    virtual const std::string& getCollisionMesh() const = 0;
    virtual void setRelativePositionOffset(const Vec3&) = 0;
    virtual Vec3 getRelativePositionOffset() = 0;
    virtual void setHasMobilePhysics(bool) = 0;
    virtual bool getHasMobilePhysics() const = 0;

protected:
    ~ISimpleObjectTemplate() {}
};

class SimpleObjectTemplate : public ObjectTemplate, public ISimpleObjectTemplate
{
public:
    SimpleObjectTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual ~SimpleObjectTemplate();

    virtual bool  writeBinary(io::IStream*) const;
    virtual bool  readBinary(io::IStream*);
    virtual void* queryImplementation(unsigned int classId);
    virtual IObject* createObject() const;

    virtual bool  makeScript(io::IStream*);

    virtual void setPhysicsComponent(IObject*) const;
    virtual void removePhysicsComponent(IObject*) const;

    virtual void setPhysicsNodeComponent(IObject*) const;
    virtual void setResponsePhysicsComponent(IObject*) const;

private:

    void buildPhysicsNode(IObject*) const;
    void buildResponsePhysics(IObject*) const;
    void buildMobilePhysicsNode(IObject*) const;
    void buildMobilePhysicsNode(IObject*, bool isSoldier) const;

public:

    void* createSoundFromTemplate(const std::string& name, IObject* owner) const;
private:
    void buildMobileResponsePhysics(IObject*) const;

public:
    virtual void setCollisionMesh(const std::string&);
    virtual const std::string& getCollisionMesh() const;
    virtual const Vec3& getAnchor() const;
    virtual void  setAnchor(const Vec3&);
    virtual const Vec3& getAnchorOffset() const;
    virtual void  setAnchorOffset(const Vec3&);
    virtual Vec3  getAnchorPos() const;
    virtual std::vector<std::pair<std::string, unsigned int> >* getMaterialVector();
    virtual void  setMaterial(int);
    virtual int   getMaterial() const;

    virtual void setHasMobilePhysics(bool);
    virtual bool getHasMobilePhysics() const;

    virtual void  setGeometry(const std::string&);

    virtual const std::string& getGeometry();

    virtual void  setGeometryPart(int);
    virtual void  setCollisionPart(int);

    virtual void  mapMaterial(unsigned int, const std::string&, unsigned int);

    virtual void  setRelativePositionOffset(const Vec3&);

    virtual Vec3 getRelativePositionOffset();

    virtual void  setDestroyableWindowsTemplate(const std::string&);
    std::string getDestroyableWindowsTemplate() const;

    virtual ObjectTemplate* addSoundTemplate(const std::string&);

    std::string makeSoundTemplateName(const std::string& suffix) const;

    void createComponent(const std::string& name);

    void deleteComponent(const std::string& name);

    void checkPhysicsTypes();
    void CheckForSpecialMaterials();

    float getTreeCollisionDiameter() const { return m_treeCollisionDiameter; }
    void  setTreeCollisionDiameter(float value)
    {

        m_treeCollisionDiameter = value < 0.0f ? 0.0f : value;
    }

protected:
    friend struct BaseTemplateConsoleAccess;
    friend class SimpleObject;
    friend class DestroyableWindowsBundle;
    friend class ai::BFObjectEnvironment;
    friend class ai::AIObjectUnit;

    friend class ai::BFCollisionHandler;

    friend class ai::WeaponObject;

    friend class GenericFireArm;

    friend class ArtilleryHandler;
    friend class PreDestinedFollowComp;
    friend class PhysicsNode;

    friend void turnOffChildFloaters(IObject* object);
    friend float getMassMod(IObject* other, IObject* self);
    friend void setChildPartGeometries(IObject*, geom::IGeometry*);
    friend void setChildPartCollisionMeshes(const IObjectTemplate*, IObject*,
                                            const std::string&);

      int          m_refCount;

public:

      int          m_geometryPart;
      int          m_collisionPart;
protected:

      float        m_drag;
      Math::Vec3   m_dragOffset;
      Math::Vec3   m_dragModifier;

      float        m_mass;
      Math::Vec3   m_centerOfMassOffset;
      Math::Vec3   m_centerOfCollisionOffset;
      Math::Vec3   m_inertiaModifier;
      float        m_gravityModifier;
      float        m_floaterMod;

      Math::Vec3   m_unknown8C;
      Math::Vec3   m_unknown98;

      float        m_treeCollisionDiameter;
      int          m_otherCollisionLod;

public:

      unsigned char m_physicsFlags;
protected:
      char         _padAD[3];
public:
      int          m_physicsType;
protected:
      char         _padB4[4];
      unsigned int m_grip;
      int          m_physicsFrequency;
      unsigned int m_collisionGroups;

      int          m_material;
      unsigned char m_isPortalPassing;
      char         _padC9[3];
      Math::Vec3   m_portalPassingPosition;

      std::vector<std::pair<std::string, unsigned int> > m_materialVector;

      bool         m_animatedUVTranslation;
      char         _padE5[3];
      Math::Vec2   m_animatedUVTranslationSpeed;
      Math::Vec2   m_animatedUVTranslationMax;
      Math::Vec2   m_animatedUVTranslationSize;
      int          m_animatedUVTranslationIndex;
      bool         m_animatedUVTranslationReverse;
      bool         m_animatedUVRotation;
      char         _pad106[2];
      Math::Vec2   m_animatedUVRotationScale;
      int          m_animatedUVRotationIndex;
      float        m_animatedUVRotationRadius;
      bool         m_animatedUVRotationReverse;
      bool         m_rotateAsAnimatedUV;
      char         _pad11A[2];
      std::string  m_rotateAsAnimatedUVObject;
      bool         m_rotateAsAnimatedUVReverse;
      char         _pad121[3];

      std::string  m_geometry;
      std::string  m_aiTemplate;
      std::string  m_collisionMesh;
      std::string  m_unknown130;

      Math::Vec3   m_relativePositionOffset;
      float        m_handleCollisionSpeed;
      Math::Vec3   m_anchor;
      Math::Vec3   m_anchorOffset;
      char         _pad15C[4];

      bool         _byte160;

      char         _pad161[3];
};

}
}
}

#endif

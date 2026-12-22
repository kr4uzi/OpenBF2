#line 1 "AI/AIInterface/BFKnowledge/AITemplateCover.h"
#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATECOVER_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATECOVER_H

#include "AITemplatePlugIn.h"

namespace dice {
namespace hfe {

class IPlanePolygon;
class BoundingBox;
struct Mat4;

namespace ai {

class AITemplateCover : public AITemplatePlugIn
{
public:

    struct CoverPortals
    {
          float* m_xzExtentR;
          float* m_xzExtentL;
          Vec3*  m_centers;
          Vec3*  m_normals;
    };

    AITemplateCover();
    explicit AITemplateCover(float coverValue);

    AITemplateCover(float coverValue, IPlanePolygon* polygon);
    AITemplateCover(float coverValue, BoundingBox* box, Mat4& transformation);
    virtual ~AITemplateCover();

    virtual IAIObjectPlugIn* createPlugIn(IAIObject* object, AITemplate* aiTemplate);
    virtual int getId() { return 2; }

    void initFromObject(IAIObject* object);
    const Vec3& getPortalCenter(unsigned int portal) const;
    const Vec3& getPortalNormal(unsigned int portal) const;
    float getPortalXZExtentR(unsigned int portal) const;
    float getPortalXZExtentL(unsigned int portal) const;
    const Vec3& getPathfindingPlaneCorner(int plane, int corner) const;

      IPlanePolygon* m_polygon;
      float m_coverValue;
      float m_height;
      bool  m_initialized;
      float m_transparency;
      CoverPortals* m_portals;
      int   m_pathfindingPlaneCount;
      Vec3* m_pathfindingPlaneCorners;
};

typedef char check_sizeof_AITemplateCover_____0x24[(sizeof(AITemplateCover) == 0x24) ? 1 : -1];

}
}
}

#endif

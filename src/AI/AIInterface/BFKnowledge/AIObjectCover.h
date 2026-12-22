#line 1 "AI/AIInterface/BFKnowledge/AIObjectCover.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTCOVER_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTCOVER_H

#include "IAIObjectPlugIn.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplateCover;

class AIObjectCover : public IAIObjectCover
{
public:
    AIObjectCover(IAIObject* object, AITemplateCover* aiTemplate);
    virtual ~AIObjectCover();

    virtual int getId() const;                                   
    virtual void createInformationPlugIn(unsigned int handle, bool real);    
    virtual void init();                                         
    virtual void update();                                       

    virtual IPlanePolygon* getObjectOutline(Mat4& transformation);           
    virtual IPlanePolygon* getObjectOutline();                   
    virtual IPlanePolygon* getLocalObjectOutline();              
    virtual float getCoverValue() const;                         
    virtual float getHeight() const;                             
    virtual float getTransparency() const;                       
    virtual unsigned int getPortalCount() const;                 
    virtual unsigned int getPortalVertexCount(unsigned int portal) const;    
    virtual const Vec3& getPortalVertex(unsigned int portal, unsigned int vertex) const;    
    virtual void getPortal(unsigned int portal, std::vector<Vec3>& out) const;    
    virtual const Vec3& getPortalCenter(unsigned int portal) const;          
    virtual const Vec3& getPortalNormal(unsigned int portal) const;          
    virtual float getPortalXZExtentR(unsigned int portal) const;             
    virtual float getPortalXZExtentL(unsigned int portal) const;             
    virtual int getPathfindingPlaneCount() const;                
    virtual const Vec3& getPathfindingPlaneCorner(int plane, int corner) const;    

private:
      AITemplateCover* m_template;
};

}  
}  
}  

#endif  

#line 1 "Geom/HeightmapEventNode.h"
 
 
 


#ifndef GEOM_HEIGHTMAPEVENTNODE_H
#define GEOM_HEIGHTMAPEVENTNODE_H

#include "../Core/EventManager.h"
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace geom {

class HeightmapEventNode : public SimpleEventNode
{
public:
    explicit HeightmapEventNode(unsigned int type);
    virtual ~HeightmapEventNode();

    void setAffectedArea(const Vec4& area);
    const Vec4& getAffectedArea() const;                  

private:
    Vec4 m_affectedArea;                                  
};

}  
}  
}  

#endif  

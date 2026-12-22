/* RECON: partial */ #line 1 "Game/Objects/ObjectLayoutAccess.h"
 
 

#ifndef GAME_OBJECTS_OBJECTLAYOUTACCESS_H      
#define GAME_OBJECTS_OBJECTLAYOUTACCESS_H

#include "IObject.h"

namespace dice {
namespace hfe {
namespace world {
namespace object_detail {

struct LayoutAccess
{
     
     
     
    static unsigned int& flags(IObject* p) /* RECON: unverified */ { return p->m_flags; }
     
     
    static unsigned int objectId(const IObject* p) /* RECON: unverified */ { return p->m_objectId; }
    static IObject* parent(IObject* p) /* RECON: unverified */ { return p->m_parent; }
    static IObject* sibling(IObject* p) /* RECON: unverified */ { return p->m_sibling; }
    static Mat4*& interpolationTransformation(IObject* p)
    /* RECON: unverified */ {
        return p->m_interpolationTransformation;
    }
    static IObject*& cachedRootParent(IObject* p) /* RECON: unverified */ { return p->m_cachedRootParent; }
    static void*& aiObject(IObject* p) /* RECON: unverified */ { return p->m_aiObject; }              
    static void*& geometry(IObject* p) /* RECON: unverified */ { return p->m_geometry; }              
    static void*& physicsNode(IObject* p) /* RECON: unverified */ { return p->m_physicsNode; }
    static void*& responsePhysics(IObject* p) /* RECON: unverified */ { return p->m_responsePhysics; }
    static void*& collisionMesh(IObject* p) /* RECON: unverified */ { return p->m_collisionMesh; }
     
     
    static IObjectComponent*& armorComponent(IObject* p) /* RECON: unverified */ { return p->m_armorComponent; }
     
     
    static IObjectComponent*& postProcessComponent(IObject* p)
    /* RECON: unverified */ {
        return p->m_postProcessComponent;
    }
    static IObjectComponent*& vehicleHudComponent(IObject* p)
    /* RECON: unverified */ {
        return p->m_vehicleHudComponent;
    }
    static IObjectComponent*& weaponHudComponent(IObject* p)
    /* RECON: unverified */ {
        return p->m_weaponHudComponent;
    }
     
    static IObjectComponent*& helpHudComponent(IObject* p) /* RECON: unverified */ { return p->m_helpHudComponent; }
    static IObjectComponent*& abilityHudComponent(IObject* p) /* RECON: unverified */ { return p->m_abilityHudComponent; }
    static IObjectComponent*& radioGLComponent(IObject* p)
    /* RECON: unverified */ {
        return p->m_radioGLComponent;
    }
     
    static IObjectComponent*& abilityGLComponent(IObject* p) /* RECON: unverified */ { return p->m_abilityGLComponent; }
     
     
    static IObjectComponent*& strategicObjectComponent(IObject* p)
    /* RECON: unverified */ {
        return p->m_strategicObjectComponent;
    }

     
     
    static const IObjectTemplate* objectTemplate(const IObject* p) /* RECON: unverified */ { return p->m_template; }

     
    static bool& createdOnLoad(IObject* p) /* RECON: unverified */ { return p->m_createdOnLoad; }
     
    static bool& gridRefreshQueued(IObject* p) /* RECON: unverified */ { return p->m_gridRefreshQueued; }
};

}  
}  
}  
}  

#endif  

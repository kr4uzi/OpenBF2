#line 1 "Game/Objects/Game/AmbientEffectAreaManager.h"
 
 
#ifndef GAME_OBJECTS_GAME_AMBIENTEFFECTAREAMANAGER_H
#define GAME_OBJECTS_GAME_AMBIENTEFFECTAREAMANAGER_H

#include <map>
#include <set>
#include <vector>

namespace dice { namespace hfe { namespace world {
class AmbientEffectArea;
class IObject;

 
 
class AmbientEffectAreaManager
{
public:
    AmbientEffectAreaManager();
    ~AmbientEffectAreaManager();
    void removeAll();
    void addAmbientEffectArea(AmbientEffectArea* area);
    void removeAmbientEffectArea(AmbientEffectArea* area);
    bool getAreasWithTriggerId(int triggerId, std::vector<IObject*>& objects);
    AmbientEffectArea* getAreaFromId(int id);

    static AmbientEffectAreaManager* m_instance;

private:
    std::set<AmbientEffectArea*> m_areas;            
    std::map<int, AmbientEffectArea*> m_areasById;   
};

extern AmbientEffectAreaManager* ambientEffectAreaManager;
} } }
#endif

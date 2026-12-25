#line 1 "Game/Objects/Fx/EditableEnvMapObject.h"
 
#ifndef GAME_OBJECTS_FX_EDITABLEENVMAPOBJECT_H
#define GAME_OBJECTS_FX_EDITABLEENVMAPOBJECT_H
#include "../Base/SimpleObject.h"

namespace dice { namespace hfe {
namespace Rend { class EnvMapObject; }
namespace world {
class EnvMapTemplate;
class EditableEnvMapObject : public SimpleObject
{
public:
    explicit EditableEnvMapObject(const EnvMapTemplate* objectTemplate);
    virtual ~EditableEnvMapObject();
    virtual void init();
    virtual void destroy(bool force);
    virtual bool makeScript(io::IStream* stream);
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual void handleVisualUpdate(float deltaTime, float interpolation);
    virtual Rend::EnvMapObject* getEnvMapObject() const;
protected:
     
     
    Rend::EnvMapObject* m_envMapObject;
};
} } }
#endif

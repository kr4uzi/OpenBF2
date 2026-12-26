#line 1 "Game/Objects/Game/PlayerControlObjectUtils.h"
 
#ifndef GAME_OBJECTS_GAME_PLAYERCONTROLOBJECTUTILS_H
#define GAME_OBJECTS_GAME_PLAYERCONTROLOBJECTUTILS_H

#include "../../../Math/Vec3.h"

namespace dice { namespace hfe { namespace world {
class IObject;
class IPlayer;
class IPlayerControlObject;

 
IObject* findHelicopterMainEngineObject(IObject* object);

 
IObject* getEntryPoint(IPlayerControlObject* pco);
 
IPlayerControlObject* validateBFEntryPoint(IObject* object, const Vec3& position,
                                          float radius, bool useEntryPointRadius);
 
IPlayerControlObject* BFfindPlayerControlObject(const Vec3& position, float radius, IPlayer* player);
} } }
#endif

/* RECON: partial 33:1404 */ #line 1 "Game/Objects/Game/obstacle.cpp"
#include <iostream>
#include "Obstacle.h"
#include "../TemplateLeaves.h"

namespace dice { namespace hfe { namespace world {
Obstacle::Obstacle(const ObstacleTemplate* objectTemplate) : Bundle(objectTemplate) {}
Obstacle::~Obstacle() /* RECON: unverified */ {}
bool Obstacle::handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                               int, int, CollisionFaceInfo*, CollisionFaceInfo*)
{
     
    handleMessage(static_cast<TemplateMessage>(0), 0, false);
    return false;
}
} } }
/* RECON: missing 33:27856 dice::hfe::world::ObstacleTemplate::queryImplementation */
/* RECON: missing 33:30499 dice::hfe::world::ObstacleTemplate::~ObstacleTemplate */
/* RECON: missing 33:33320 dice::hfe::world::ObstacleTemplate::createObject */
/* RECON: missing 33:41713 dice::hfe::world::ObstacleTemplate::getClassID */
/* RECON: missing 33:55313 dice::hfe::world::ObstacleTemplate::~ObstacleTemplate */

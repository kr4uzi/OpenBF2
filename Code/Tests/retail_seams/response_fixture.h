// [TEMP] [CHOSEN, not recovered] Typed object graph for collision replay only.
// Requires the same PhysicsNodeFixture and ProjectileLifetimeFixture services as access_check.
#pragma once
#include "movement_state.h"
#include "response_state.h"
#include "../../BF2/Game/Objects/Object.h"
#include "../../BF2/Game/Objects/ObjectLayoutAccess.h"
namespace retail_seam {
struct ResponseReplayObject : dice::hfe::world::Object {
    explicit ResponseReplayObject(const dice::hfe::world::IObjectTemplate*);
    ~ResponseReplayObject();
    dice::hfe::Vec3 position{0,0,0};
    bool lod1=true;
    unsigned collisions=0;
    dice::hfe::world::IObject* collisionOther=nullptr;
    dice::hfe::Vec3 collisionSpeed{},collisionNormal{},penetration{};
    int collisionOwnMaterial=0,collisionOtherMaterial=0;
    dice::hfe::world::CollisionFaceInfo* collisionOwnFace=nullptr;
    dice::hfe::world::CollisionFaceInfo* collisionOtherFace=nullptr;
    const dice::hfe::Vec3& getAbsolutePosition() const override { return position; }
    void setAbsolutePosition(const dice::hfe::Vec3& value) override { position=value; }
    bool hasCollisionLod(int lod) const override { return lod==1 && lod1; }
    bool handleCollision(dice::hfe::world::IObject*,const dice::hfe::Vec3&,
        const dice::hfe::Vec3&,const dice::hfe::Vec3&,int,int,
        dice::hfe::world::CollisionFaceInfo*,dice::hfe::world::CollisionFaceInfo*) override;
};
struct ResponseReplayNode : dice::hfe::world::PhysicsNode {
    bool mobile=true,sleeping=false;
    float mass=1;
    unsigned wakes=0,waterCalls=0;
    float water=0;
    bool getIsMobile() const override { return mobile; }
    float getMass() const override { return mass; }
    bool getIsSleeping() const override { return sleeping; }
    void setIsAwake() override { ++wakes; sleeping=false; }
    void setUnderWater(float value) override { ++waterCalls; water=value; PhysicsNode::setUnderWater(value); }
};
struct ResponseReplayImpulse : dice::hfe::world::StaticResponsePhysics {
    unsigned calls=0;
    dice::hfe::Vec3 position{},acceleration{},direction{};
    float depth=0;
    int ownMaterial=0,otherMaterial=0;
    void impulseOn(const dice::hfe::Vec3&,const dice::hfe::Vec3&,
        const dice::hfe::Vec3&,float,int,int) override;
};
struct PointResponseFixture {
    dice::hfe::world::SimpleObjectTemplate ownTemplate,otherTemplate;
    ResponseReplayObject own,other;
    ResponseReplayNode ownNode,otherNode;
    PhysicsBoxFixture mesh;
    dice::hfe::world::PointResponsePhysics response;
    ResponseReplayImpulse impulse;
    PointResponseFixture();
    ~PointResponseFixture();
    // Raw flags and cache permit either the root-flag or cached-root branch.
    void setOtherRoot(dice::hfe::world::IObject*,unsigned flags);
};
}

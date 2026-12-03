// [TEMP] [CHOSEN, not recovered] Replay inputs/observations; all calls use production bodies.
#pragma once
#include "../../BF2/Physics/ResponsePhysics.h"
namespace retail_seam {
struct PointContactState {
    float depth;
    dice::hfe::world::IObject* other;
    dice::hfe::Vec3 point,position,surfaceSpeed,speed;
    float scale,fraction;
    dice::hfe::Vec3 normal;
    int ownMaterial,material;
    bool hasFace;
    int face;
    float underwater;
};
PointContactState pointContactState(const dice::hfe::world::PointResponsePhysics&);
void setPointContactState(dice::hfe::world::PointResponsePhysics&,const PointContactState&);
struct PointResponseTuning { float wakeSpeed,nudge,debugDistance; };
PointResponseTuning exchangePointResponseTuning(const PointResponseTuning&);
struct ResponseContactState {
    dice::hfe::Vec3 positionAdjust,rootAdjust,speedAdjust,normal,speed,position;
    int count;
    float friction,elasticity,resistance;
    unsigned char grip;
    std::vector<dice::hfe::world::ResponsePhysics::Contact> contacts;
};
ResponseContactState responseContactState(const dice::hfe::world::ResponsePhysics&);
void setResponseContactState(dice::hfe::world::ResponsePhysics&,const ResponseContactState&);
}

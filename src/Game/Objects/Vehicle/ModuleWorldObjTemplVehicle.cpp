/* RECON: partial 33:8889 */ #line 1 "Game/Objects/Vehicle/ModuleWorldObjTemplVehicle.cpp"
 
 
#include "../../../Core/ConsoleObjectMacro.h"
#include "../../../Core/ConsoleVectorCopy.h"
#include "../../../Core/StringUtil.h"
#include "../../../Scene/Object/ObjectTemplateUtil.h"      
#include "../EngineTemplate.h"
#include "../TemplateLeaves.h"                         
#include "../RotationalBundleLeaves.h"                 
#include "../LandingGearTemplate.h"
#include "../ForceObjectTemplate.h"
#include "../../../IO/Input/Input.h"                   
#include "../../../Core/Ids.h"                             

namespace dice {
namespace hfe {
namespace world {

 
std::ostream& operator<<(std::ostream& stream, heatBarType value)
/* RECON: different 33:42185 */ {
    switch (static_cast<int>(value))
    {
    case 4: stream << "R"; break;
    case 5: stream << "G"; break;
    case 6: stream << "B"; break;
    }
    return stream;
}

 
 
std::istream& operator>>(std::istream& stream, heatBarType& value)
/* RECON: different 33:28973 */ {
    std::string token;
    stream >> token;
    if (compareIgnoreCase(token.c_str(), "R") || token == "0" || token == "4")
        value = static_cast<heatBarType>(4);
    else if (compareIgnoreCase(token.c_str(), "G") || token == "1" || token == "5")
        value = static_cast<heatBarType>(5);
    else if (compareIgnoreCase(token.c_str(), "B") || token == "2" || token == "6")
        value = static_cast<heatBarType>(6);
    else
        value = static_cast<heatBarType>(4);
    return stream;
}
}  

 
template<> struct ConsoleArgumentSlot<world::heatBarType, true>
{
    explicit ConsoleArgumentSlot(world::heatBarType& value) : stored(value) /* RECON: unverified */ {}
    world::heatBarType& target() /* RECON: unverified */ { return stored; }
    void commit(bool) /* RECON: unverified */ {}
    world::heatBarType& stored;
};

namespace world {

 
 
struct VehicleTemplateConsoleAccess
{
    static float getHeatIncrement() /* RECON: unverified */ { return engine()->m_heatIncrement; }
    static void setHeatIncrement(float value) /* RECON: unverified */ { engine()->m_heatIncrement = value; }
    static float getCoolingFactor() /* RECON: unverified */ { return engine()->m_coolingFactor; }
    static void setCoolingFactor(float value) /* RECON: unverified */ { engine()->m_coolingFactor = value; }
    static bool getInverseHeatBar() /* RECON: unverified */ { return engine()->m_inverseHeatBar; }
    static void setInverseHeatBar(bool value) /* RECON: unverified */ { engine()->m_inverseHeatBar = value; }
    static void setHeatBarType(heatBarType value) /* RECON: unverified */ { engine()->m_heatBarType = value; }
    static EngineTemplate* engine()
    /* RECON: unverified */ {
        return static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate));
    }
    static float getTrackTurnLowAmplitude() /* RECON: unverified */ { return engine()->m_trackTurnLowAmplitude; }
    static void setTrackTurnLowAmplitude(float value) /* RECON: unverified */ { engine()->m_trackTurnLowAmplitude = value; }
    static float getTrackTurnLowOffset() /* RECON: unverified */ { return engine()->m_trackTurnLowOffset; }
    static void setTrackTurnLowOffset(float value) /* RECON: unverified */ { engine()->m_trackTurnLowOffset = value; }
    static float getTrackTurnHighAmplitude() /* RECON: unverified */ { return engine()->m_trackTurnHighAmplitude; }
    static void setTrackTurnHighAmplitude(float value) /* RECON: unverified */ { engine()->m_trackTurnHighAmplitude = value; }
    static float getTrackTurnHighOffset() /* RECON: unverified */ { return engine()->m_trackTurnHighOffset; }
    static void setTrackTurnHighOffset(float value) /* RECON: unverified */ { engine()->m_trackTurnHighOffset = value; }
    static float getSprintGear1Dampen() /* RECON: unverified */ { return engine()->m_sprintGear1Dampen; }
    static void setSprintGear1Dampen(float value) /* RECON: unverified */ { engine()->m_sprintGear1Dampen = value; }
    static float getSprintGear2Dampen() /* RECON: unverified */ { return engine()->m_sprintGear2Dampen; }
    static void setSprintGear2Dampen(float value) /* RECON: unverified */ { engine()->m_sprintGear2Dampen = value; }
    static float getSprintGear3Dampen() /* RECON: unverified */ { return engine()->m_sprintGear3Dampen; }
    static void setSprintGear3Dampen(float value) /* RECON: unverified */ { engine()->m_sprintGear3Dampen = value; }
    static float getSprintGear4Dampen() /* RECON: unverified */ { return engine()->m_sprintGear4Dampen; }
    static void setSprintGear4Dampen(float value) /* RECON: unverified */ { engine()->m_sprintGear4Dampen = value; }
    static float getSprintGear5Dampen() /* RECON: unverified */ { return engine()->m_sprintGear5Dampen; }
    static void setSprintGear5Dampen(float value) /* RECON: unverified */ { engine()->m_sprintGear5Dampen = value; }
    static float getDampenSprintRotationalForceInAirMod() /* RECON: unverified */ { return engine()->m_dampenSprintRotationalForceInAirMod; }
    static void setDampenSprintRotationalForceInAirMod(float value) /* RECON: unverified */ { engine()->m_dampenSprintRotationalForceInAirMod = value; }
    static bool getAlwaysPlaySound() /* RECON: unverified */ { return EngineTemplate::m_alwaysPlaySound; }
    static void setAlwaysPlaySound(bool value) /* RECON: unverified */ { EngineTemplate::m_alwaysPlaySound = value; }
    static Vec3 getRotationalForce()
    /* RECON: unverified */ {
        ForceObjectTemplate* const value = activeForce();
#if !DEDICATED
        return value->getRotationalForce();
#else
        return Vec3(value->rotationalForce[0], value->rotationalForce[1], value->rotationalForce[2]);
#endif
    }
    static void setRotationalForce(Vec3 value)
    /* RECON: unverified */ {
#if !DEDICATED
        const Vec3 copied = copyConsoleVector(value);
        activeForce()->setRotationalForce(copied);
#else
        ForceObjectTemplate* const object = activeForce();
        object->rotationalForce[0] = value.x;
        object->rotationalForce[1] = value.y;
        object->rotationalForce[2] = value.z;
#endif
    }
    static bool getIsCounterForce() /* RECON: unverified */ { return activeForce()->isCounterForce; }
    static void setIsCounterForce(bool value) /* RECON: unverified */ { activeForce()->isCounterForce = value; }
     
     
     
    static float getNewCarMinRpm(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2MinRpm; }
    static void setNewCarMinRpm(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2MinRpm = v; }
    static float getNewCarMaxRpm(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2MaxRpm; }
    static void setNewCarMaxRpm(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2MaxRpm = v; }
    static bool getNewCarUseClutchedTorque(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2UseClutchedTorque; }
    static void setNewCarUseClutchedTorque(bool v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2UseClutchedTorque = v; }
    static float getNewCarWheelInertia(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelInertia; }
    static void setNewCarWheelInertia(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelInertia = v; }
    static float getNewCarEngineFeedbackMod(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2EngineFeedbackMod; }
    static void setNewCarEngineFeedbackMod(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2EngineFeedbackMod = v; }
    static float getNewCarBrakeTorque(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2BrakeTorque; }
    static void setNewCarBrakeTorque(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2BrakeTorque = v; }
    static float getNewCarEngineBrakeTorque(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2EngineBrakeTorque; }
    static void setNewCarEngineBrakeTorque(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2EngineBrakeTorque = v; }
    static float getNewCarFrictionTorque(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2FrictionTorque; }
    static void setNewCarFrictionTorque(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2FrictionTorque = v; }
    static float getNewCarFrictionMod(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2FrictionMod; }
    static void setNewCarFrictionMod(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2FrictionMod = v; }
    static float getNewCarSlopeTorqueMod(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2SlopeTorqueMod; }
    static void setNewCarSlopeTorqueMod(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2SlopeTorqueMod = v; }
    static float getNewCarWheelLongFrictionMod(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLongFrictionMod; }
    static void setNewCarWheelLongFrictionMod(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLongFrictionMod = v; }
    static float getNewCarWheelLongDriveFrictionMod(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLongDriveFrictionMod; }
    static void setNewCarWheelLongDriveFrictionMod(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLongDriveFrictionMod = v; }
    static float getNewCarWheelLongPeakAt(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLongPeakAt; }
    static void setNewCarWheelLongPeakAt(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLongPeakAt = v; }
    static float getNewCarWheelLongMinDynamicFriction(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLongMinDynamicFriction; }
    static void setNewCarWheelLongMinDynamicFriction(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLongMinDynamicFriction = v; }
    static float getNewCarWheelLongScale(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLongScale; }
    static void setNewCarWheelLongScale(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLongScale = v; }
    static float getNewCarWheelLatFrictionMod(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLatFrictionMod; }
    static void setNewCarWheelLatFrictionMod(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLatFrictionMod = v; }
    static float getNewCarWheelLatDriveFrictionMod(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLatDriveFrictionMod; }
    static void setNewCarWheelLatDriveFrictionMod(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLatDriveFrictionMod = v; }
    static float getNewCarWheelLatPeakAt(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLatPeakAt; }
    static void setNewCarWheelLatPeakAt(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLatPeakAt = v; }
    static float getNewCarWheelLatMinDynamicFriction(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLatMinDynamicFriction; }
    static void setNewCarWheelLatMinDynamicFriction(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLatMinDynamicFriction = v; }
    static float getNewCarWheelLatScale(EngineTemplate* value) /* RECON: unverified */ { return value->m_newCar2WheelLatScale; }
    static void setNewCarWheelLatScale(float v) /* RECON: unverified */ { static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_newCar2WheelLatScale = v; }
     
    static bool getNewStyleAudio(EngineTemplate* value) /* RECON: unverified */ { return value->m_engineSound.m_byte00 != 0; }
    static void setNewStyleAudio(EngineTemplate* value, bool v) /* RECON: unverified */ { value->m_engineSound.m_byte00 = v; }
    static bool getTransformationRelativeRoot(EngineTemplate* value) /* RECON: unverified */ { return value->m_engineSound.m_byte01 != 0; }
    static void setTransformationRelativeRoot(EngineTemplate* value, bool v) /* RECON: unverified */ { value->m_engineSound.m_byte01 = v; }
    static void resetAudio(EngineTemplate* value) /* RECON: unverified */ { value->m_engineSound.reset(); }
     
     
    static ForceObjectTemplate* activeForce()
    /* RECON: unverified */ {
        return static_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate));
    }
    static float getConstantForce() /* RECON: unverified */ { return activeForce()->constantForce; }
    static void setConstantForce(float value) /* RECON: unverified */ { activeForce()->constantForce = value; }
    static io::PlayerInputMap getForceInput() /* RECON: unverified */ { return static_cast<io::PlayerInputMap>(activeForce()->input); }
    static void setForceInput(io::PlayerInputMap value) /* RECON: unverified */ { activeForce()->input = value; }
    static float getForce() /* RECON: unverified */ { return activeForce()->force; }
    static void setForce(float value) /* RECON: unverified */ { activeForce()->force = value; }
    static bool getUseAbsoluteDirection() /* RECON: unverified */ { return activeForce()->useAbsoluteDirection; }
    static void setUseAbsoluteDirection(bool value) /* RECON: unverified */ { activeForce()->useAbsoluteDirection = value; }
    static bool getOnlyWhenOccupied() /* RECON: unverified */ { return activeForce()->onlyWhenOccupied; }
    static void setOnlyWhenOccupied(bool value) /* RECON: unverified */ { activeForce()->onlyWhenOccupied = value; }
    static float getForceStartDelay() /* RECON: unverified */ { return activeForce()->startDelay; }
    static void setForceStartDelay(float value) /* RECON: unverified */ { activeForce()->startDelay = value; }

     
    static float get_noPropellerEffectAtSpeed(EngineTemplate* value) /* RECON: unverified */ { return value->m_noPropellerEffectAtSpeed; }
    static void set_noPropellerEffectAtSpeed(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_noPropellerEffectAtSpeed = input;
    }
    static float get_attackSpeed(EngineTemplate* value) /* RECON: unverified */ { return value->m_attackSpeed; }
    static void set_attackSpeed(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_attackSpeed = input;
    }
    static float get_horizontalDampAngle(EngineTemplate* value) /* RECON: unverified */ { return value->m_horizontalDampAngle; }
    static void set_horizontalDampAngle(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_horizontalDampAngle = input;
    }
    static float get_horizontalDampAngleFactor(EngineTemplate* value) /* RECON: unverified */ { return value->m_horizontalDampAngleFactor; }
    static void set_horizontalDampAngleFactor(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_horizontalDampAngleFactor = input;
    }
    static bool get_constantRpm(EngineTemplate* value) /* RECON: unverified */ { return value->m_constantRpm; }
    static void set_constantRpm(bool input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_constantRpm = input;
    }
    static float get_spinWhenNoEngineInAir(EngineTemplate* value) /* RECON: unverified */ { return value->m_spinWhenNoEngineInAir; }
    static void set_spinWhenNoEngineInAir(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_spinWhenNoEngineInAir = input;
    }
    static float get_dampHorizontalVel(EngineTemplate* value) /* RECON: unverified */ { return value->m_dampHorizontalVel; }
    static void set_dampHorizontalVel(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampHorizontalVel = input;
    }
    static float get_dampHorizontalVelFactor(EngineTemplate* value) /* RECON: unverified */ { return value->m_dampHorizontalVelFactor; }
    static void set_dampHorizontalVelFactor(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampHorizontalVelFactor = input;
    }
    static bool get_decreaseAngleToZero(EngineTemplate* value) /* RECON: unverified */ { return value->m_decreaseAngleToZero; }
    static void set_decreaseAngleToZero(bool input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZero = input;
    }
    static float get_decreaseAngleToZeroVerticalVel(EngineTemplate* value) /* RECON: unverified */ { return value->m_decreaseAngleToZeroVerticalVel; }
    static void set_decreaseAngleToZeroVerticalVel(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZeroVerticalVel = input;
    }
    static float get_decreaseAngleToZeroSpeed(EngineTemplate* value) /* RECON: unverified */ { return value->m_decreaseAngleToZeroSpeed; }
    static void set_decreaseAngleToZeroSpeed(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZeroSpeed = input;
    }
    static float get_airFlowAffect(EngineTemplate* value) /* RECON: unverified */ { return value->m_airFlowAffect; }
    static void set_airFlowAffect(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_airFlowAffect = input;
    }
    static float get_noEffectAtPerpSpeed(EngineTemplate* value) /* RECON: unverified */ { return value->m_noEffectAtPerpSpeed; }
    static void set_noEffectAtPerpSpeed(float input)
    /* RECON: unverified */ {
        static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_noEffectAtPerpSpeed = input;
    }
    static io::PlayerInputMap getRemoteEngineInput(EngineTemplate* value)
    /* RECON: unverified */ {
        return value->m_remoteEngineInput;
    }
    static void setRemoteEngineInput(EngineTemplate* value, io::PlayerInputMap input)
    /* RECON: unverified */ {
        value->m_remoteEngineInput = input;
    }
    static bool getCanReverse(EngineTemplate* value)
    /* RECON: unverified */ {
        return value->m_canReverse;
    }
    static void setCanReverse(EngineTemplate* value, bool canReverse)
    /* RECON: unverified */ {
        value->m_canReverse = canReverse;
    }
    static float getGearUp(EngineTemplate* value) /* RECON: unverified */ { return value->m_gearUp; }
    static void setGearUp(EngineTemplate* value, float gearUp) /* RECON: unverified */ { value->m_gearUp = gearUp; }
    static float getGearDown(EngineTemplate* value) /* RECON: unverified */ { return value->m_gearDown; }
    static void setGearDown(EngineTemplate* value, float gearDown) /* RECON: unverified */ { value->m_gearDown = gearDown; }
    static float getGearChangeTime(EngineTemplate* value) /* RECON: unverified */ { return value->m_gearChangeTime; }
    static void setGearChangeTime(EngineTemplate* value, float gearChangeTime)
    /* RECON: unverified */ {
        if (gearChangeTime >= 100.0f)
            gearChangeTime = 100.0f;
        if (gearChangeTime < 0.1f)
            gearChangeTime = 0.1f;
        value->m_gearChangeTime = gearChangeTime;
    }
    static float getTrackTurnAcceleration(EngineTemplate* value)
    /* RECON: unverified */ {
        return value->m_trackTurnAcceleration;
    }
    static void setTrackTurnAcceleration(EngineTemplate* value, float acceleration)
    /* RECON: unverified */ {
        value->m_trackTurnAcceleration = acceleration;
    }
    static float getTrackTurnSpeed(EngineTemplate* value) /* RECON: unverified */ { return value->m_trackTurnSpeed; }
    static void setTrackTurnSpeed(EngineTemplate* value, float speed)
    /* RECON: unverified */ {
        value->m_trackTurnSpeed = speed;
    }
};

namespace {

 
const char* const kObjTemplVehicleConsoleTag = "world.objTemplVehicle";

 
 
 
EngineTemplate* activeEngine()
/* RECON: unverified */ {
    return static_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate));
}

float objTemplGetGearUp()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getGearUp(activeEngine());
}
void objTemplSetGearUp(float value)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setGearUp(activeEngine(), value);
}
float objTemplGetGearDown()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getGearDown(activeEngine());
}
void objTemplSetGearDown(float value)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setGearDown(activeEngine(), value);
}
float objTemplGetGearChangeTime()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getGearChangeTime(activeEngine());
}
void objTemplSetGearChangeTime(float value)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setGearChangeTime(activeEngine(), value);
}
 
 
 
void objTemplSetNumberOfGears(int value)
/* RECON: unverified */ {
    int gears = 1;
    if (value > 0)
        gears = value > 5 ? 5 : value;
    activeEngine()->m_numberOfGears = gears;
}

 
 
void objTemplSetTorque(float value)
/* RECON: unverified */ {
    EngineTemplate* receiver = activeEngine();
    receiver->m_torque = value < 0.1f ? 0.1f : value;
}
float objTemplGetTrackTurnAcceleration()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getTrackTurnAcceleration(activeEngine());
}
void objTemplSetTrackTurnAcceleration(float value)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setTrackTurnAcceleration(activeEngine(), value);
}
float objTemplGetTrackTurnSpeed()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getTrackTurnSpeed(activeEngine());
}
void objTemplSetTrackTurnSpeed(float value)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setTrackTurnSpeed(activeEngine(), value);
}

 
SpringTemplate* activeSpring()
/* RECON: unverified */ {
    return static_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate));
}
void setPositionalFixation(Vec3 value) /* RECON: unverified */ { activeSpring()->m_positionalFixation = value; }
void setAxisFixation(Vec3 value) /* RECON: unverified */ { activeSpring()->m_axisFixation = value; }

WingTemplate* activeWing()
/* RECON: unverified */ {
    return static_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate));
}
std::string listWingTemplates() /* RECON: unverified */ { return activeWing()->listTemplates(); }
void setWingPositionOffset(Vec3 value)
/* RECON: unverified */ {
#if !DEDICATED
    const Vec3 copied = copyConsoleValueVector(value);  
    activeWing()->setPositionOffset(copied);
#else
    activeWing()->m_positionOffset = value;
#endif
}

LandingGearTemplate* activeLandingGear()
/* RECON: unverified */ {
    return static_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate));
}

 
RotorTemplate* activeRotor()
/* RECON: unverified */ {
    return static_cast<RotorTemplate*>(getActiveTemplate(CID_RotorTemplate));
}

 
 
 
float getRotorTolerance()
/* RECON: unverified */ {
    const float half = activeRotor()->m_tolerance;
    return half + half;
}
void setRotorTolerance(float value)
/* RECON: unverified */ {
    activeRotor()->m_tolerance = value * 0.5f;
}

}  

 
BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 1)  


 
 
namespace /* RECON: unverified */ {
class ConsoleClassEngineGetHeatBarType : public ConsoleObjectBaseImpl
{
public:
    ConsoleClassEngineGetHeatBarType()
    {
        m_objectName = consoleDefaultName();
        m_access = consoleDefaultAccess();
        m_category = consoleDefaultCategory();
        m_functionName = "getHeatBarType";
        m_type = 0;
        m_minNoArgs = 0;
        m_maxNoArgs = 0;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = false;
        consoleBindingList(kObjTemplVehicleConsoleTag).push_back(this);
    }
    bool isObjectActive() const { return activeEngine() != 0; }
    void executeObjectMethod()
    {
        if (m_argCount != 0) return;
        m_hasReturnValue = false;
        (void)activeEngine();
    }
    std::string getReturnValueAsString() const { return std::string(); }
    void setArgFromString(int, const std::string&) {}
    BF2_CC_COMMON_HOOKS
};
}


 
 
namespace {
 
int objTemplGetRemoteEngineInput()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getRemoteEngineInput(activeEngine());
}
 
void objTemplSetRemoteEngineInput(int input)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setRemoteEngineInput(activeEngine(), static_cast<io::PlayerInputMap>(input));
}
bool objTemplGetAccumulate()
/* RECON: unverified */ {
    return activeEngine()->getAccumulate() != 0.0f;
}
void objTemplSetAccumulate(bool accumulate)
/* RECON: unverified */ {
    activeEngine()->setAccumulate(static_cast<float>(accumulate));
}
bool objTemplGetCanReverse()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getCanReverse(activeEngine());
}
void objTemplSetCanReverse(bool canReverse)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setCanReverse(activeEngine(), canReverse);
}
}  


 
 
 
 
 
 
namespace {
bool objTemplGetNewStyleAudio()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getNewStyleAudio(activeEngine());
}
void objTemplSetNewStyleAudio(bool v)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setNewStyleAudio(activeEngine(), v);
}
bool objTemplGetTransformationRelativeRoot()
/* RECON: unverified */ {
    return VehicleTemplateConsoleAccess::getTransformationRelativeRoot(activeEngine());
}
void objTemplSetTransformationRelativeRoot(bool v)
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::setTransformationRelativeRoot(activeEngine(), v);
}
void objTemplAudioReset()
/* RECON: unverified */ {
    VehicleTemplateConsoleAccess::resetAudio(activeEngine());
}
}  


 
 
 

namespace {
std::string objTemplWingListTemplates()
/* RECON: unverified */ {
    return activeWing()->listTemplates();
}
}


 

 
static FloatingBundleTemplate* activeFloater()
/* RECON: unverified */ {
    return static_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate));
}


 
BF2_CONSOLE_OBJECT("Sound", 2, 0)


 
BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 17)

 
 
ConsoleObjectList& objTemplVehicleConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kObjTemplVehicleConsoleTag);
}

}  
}  
}  

 
namespace dice { namespace hfe { namespace world {
BF2_CONSOLE_OBJECT("objectTemplate", 2, 1)
 
BF2_CONSOLE_PROPERTY(engineType, int, activeEngine(), setEngineType, getEngineType, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(torque, float, activeEngine() != 0, activeEngine()->m_torque,
                       objTemplSetTorque, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(differential,  float, activeEngine(), m_differential,  kObjTemplVehicleConsoleTag)
 
 
 
 
 
BF2_CONSOLE_PROPERTY_FN(numberOfGears, int, activeEngine() != 0, activeEngine()->m_numberOfGears,
                        objTemplSetNumberOfGears, kObjTemplVehicleConsoleTag)
 
 
 
BF2_CONSOLE_PROPERTY_FN(gearUp, float, activeEngine() != 0,
                        objTemplGetGearUp(), objTemplSetGearUp, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(gearDown, float, activeEngine() != 0,
                        objTemplGetGearDown(), objTemplSetGearDown, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(gearChangeTime, float, activeEngine() != 0,
                        objTemplGetGearChangeTime(), objTemplSetGearChangeTime,
                        kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_METHOD_5(setGearRatios, activeEngine()->setGearRatios, activeEngine() != 0,
                     float, float, float, float, float, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(noPropellerEffectAtSpeed, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_noPropellerEffectAtSpeed(activeEngine()),
                        VehicleTemplateConsoleAccess::set_noPropellerEffectAtSpeed, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_PROPERTY_FN(heatIncrement, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getHeatIncrement(), VehicleTemplateConsoleAccess::setHeatIncrement, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(coolingFactor, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getCoolingFactor(), VehicleTemplateConsoleAccess::setCoolingFactor, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(inverseHeatBar, bool, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getInverseHeatBar(), VehicleTemplateConsoleAccess::setInverseHeatBar, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setHeatBarType, VehicleTemplateConsoleAccess::setHeatBarType,
    activeEngine() != 0, heatBarType, kObjTemplVehicleConsoleTag)
namespace /* RECON: unverified */ { ConsoleClassEngineGetHeatBarType s_consoleEngineGetHeatBarType; }
 
 
BF2_CONSOLE_PROPERTY(propRotAxis, int, activeEngine(), setPropRotAxis, getPropRotAxis,
                     kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN(accumulate, bool, activeEngine() != 0, objTemplGetAccumulate(), objTemplSetAccumulate, kObjTemplVehicleConsoleTag)
 
 
 
BF2_CONSOLE_PROPERTY(pureRotational, bool, activeEngine(), setPureRotational, getPureRotational, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY(horizontalSpeedMagnifier, float, activeEngine(), setHorizontalSpeedMagnifier, getHorizontalSpeedMagnifier, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY(defaultAngleOfAttack, float, activeEngine(), setDefaultAngleOfAttack, getDefaultAngleOfAttack, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY(maxAngleOfAttack, float, activeEngine(), setMaxAngleOfAttack, getMaxAngleOfAttack, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(attackSpeed, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_attackSpeed(activeEngine()),
                        VehicleTemplateConsoleAccess::set_attackSpeed, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(horizontalDampAngle, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_horizontalDampAngle(activeEngine()),
                        VehicleTemplateConsoleAccess::set_horizontalDampAngle, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(horizontalDampAngleFactor, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_horizontalDampAngleFactor(activeEngine()),
                        VehicleTemplateConsoleAccess::set_horizontalDampAngleFactor, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(constantRpm, bool, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_constantRpm(activeEngine()),
                        VehicleTemplateConsoleAccess::set_constantRpm, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(spinWhenNoEngineInAir, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_spinWhenNoEngineInAir(activeEngine()),
                        VehicleTemplateConsoleAccess::set_spinWhenNoEngineInAir, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(dampHorizontalVel, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_dampHorizontalVel(activeEngine()),
                        VehicleTemplateConsoleAccess::set_dampHorizontalVel, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(dampHorizontalVelFactor, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_dampHorizontalVelFactor(activeEngine()),
                        VehicleTemplateConsoleAccess::set_dampHorizontalVelFactor, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(decreaseAngleToZero, bool, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_decreaseAngleToZero(activeEngine()),
                        VehicleTemplateConsoleAccess::set_decreaseAngleToZero, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(decreaseAngleToZeroVerticalVel, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_decreaseAngleToZeroVerticalVel(activeEngine()),
                        VehicleTemplateConsoleAccess::set_decreaseAngleToZeroVerticalVel, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(decreaseAngleToZeroSpeed, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_decreaseAngleToZeroSpeed(activeEngine()),
                        VehicleTemplateConsoleAccess::set_decreaseAngleToZeroSpeed, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(airFlowAffect, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_airFlowAffect(activeEngine()),
                        VehicleTemplateConsoleAccess::set_airFlowAffect, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(noEffectAtPerpSpeed, float, activeEngine() != 0,
                        VehicleTemplateConsoleAccess::get_noEffectAtPerpSpeed(activeEngine()),
                        VehicleTemplateConsoleAccess::set_noEffectAtPerpSpeed, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(canReverse, bool, activeEngine() != 0, objTemplGetCanReverse(), objTemplSetCanReverse, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_PROPERTY_FN(trackTurnLowAmplitude, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getTrackTurnLowAmplitude(), VehicleTemplateConsoleAccess::setTrackTurnLowAmplitude, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(trackTurnLowOffset, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getTrackTurnLowOffset(), VehicleTemplateConsoleAccess::setTrackTurnLowOffset, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(trackTurnHighAmplitude, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getTrackTurnHighAmplitude(), VehicleTemplateConsoleAccess::setTrackTurnHighAmplitude, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(trackTurnHighOffset, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getTrackTurnHighOffset(), VehicleTemplateConsoleAccess::setTrackTurnHighOffset, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_PROPERTY_FN(trackTurnAcceleration, float, activeEngine() != 0,
                        objTemplGetTrackTurnAcceleration(), objTemplSetTrackTurnAcceleration,
                        kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(trackTurnSpeed, float, activeEngine() != 0,
                        objTemplGetTrackTurnSpeed(), objTemplSetTrackTurnSpeed,
                        kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("audio.newStyleAudio", bool, activeEngine() != 0,
                              objTemplGetNewStyleAudio(), objTemplSetNewStyleAudio,
                              kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("audio.transformationRelativeRoot", bool, activeEngine() != 0,
                              objTemplGetTransformationRelativeRoot(),
                              objTemplSetTransformationRelativeRoot, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_METHOD_0_ACTIVE(audioReset, objTemplAudioReset, activeEngine() != 0,
                            kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN_RANGED(remoteEngineInput, int,
    activeEngine() != 0, objTemplGetRemoteEngineInput(), objTemplSetRemoteEngineInput, 0, 64, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_PROPERTY_FN(sprintGear1Dampen, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getSprintGear1Dampen(), VehicleTemplateConsoleAccess::setSprintGear1Dampen, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(sprintGear2Dampen, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getSprintGear2Dampen(), VehicleTemplateConsoleAccess::setSprintGear2Dampen, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(sprintGear3Dampen, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getSprintGear3Dampen(), VehicleTemplateConsoleAccess::setSprintGear3Dampen, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(sprintGear4Dampen, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getSprintGear4Dampen(), VehicleTemplateConsoleAccess::setSprintGear4Dampen, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(sprintGear5Dampen, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getSprintGear5Dampen(), VehicleTemplateConsoleAccess::setSprintGear5Dampen, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(dampenSprintRotationalForceInAirMod, float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getDampenSprintRotationalForceInAirMod(), VehicleTemplateConsoleAccess::setDampenSprintRotationalForceInAirMod, kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.minRpm", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarMinRpm(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarMinRpm, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.maxRpm", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarMaxRpm(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarMaxRpm, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.useClutchedTorque", bool, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarUseClutchedTorque(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarUseClutchedTorque, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelInertia", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelInertia(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelInertia, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.engineFeedbackMod", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarEngineFeedbackMod(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarEngineFeedbackMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.brakeTorque", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarBrakeTorque(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarBrakeTorque, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.engineBrakeTorque", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarEngineBrakeTorque(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarEngineBrakeTorque, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.frictionTorque", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarFrictionTorque(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarFrictionTorque, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.frictionMod", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarFrictionMod(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarFrictionMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.slopeTorqueMod", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarSlopeTorqueMod(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarSlopeTorqueMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLongFrictionMod", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLongFrictionMod(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLongFrictionMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLongDriveFrictionMod", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLongDriveFrictionMod(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLongDriveFrictionMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLongPeakAt", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLongPeakAt(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLongPeakAt, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLongMinDynamicFriction", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLongMinDynamicFriction(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLongMinDynamicFriction, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLongScale", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLongScale(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLongScale, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLatFrictionMod", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLatFrictionMod(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLatFrictionMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLatDriveFrictionMod", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLatDriveFrictionMod(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLatDriveFrictionMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLatPeakAt", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLatPeakAt(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLatPeakAt, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLatMinDynamicFriction", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLatMinDynamicFriction(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLatMinDynamicFriction, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN_NAMED("newCar2.wheelLatScale", float, activeEngine() != 0,
    VehicleTemplateConsoleAccess::getNewCarWheelLatScale(activeEngine()),
    VehicleTemplateConsoleAccess::setNewCarWheelLatScale, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setPositionalFixation, setPositionalFixation, activeSpring() != 0,
    Vec3, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setAxisFixation, setAxisFixation, activeSpring() != 0,
    Vec3, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY(strength, float, activeSpring(), setStrength, getStrength, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY(damping,  float, activeSpring(), setDamping,  getDamping,  kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_FIELD(rotateUV, bool, activeSpring(), m_rotateUV, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(fixAxisSpring, bool, activeSpring(), m_fixAxisSpring, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(waterHeight, float, activeFloater(), m_waterHeight, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(hullHeight, float, activeFloater(), m_hullHeight, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(floatMaxLift, float, activeFloater(), m_floatMaxLift, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(floatMinLift, float, activeFloater(), m_floatMinLift, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_FIELD(dragModifier, float, activeFloater(), m_dragModifier, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(sinkingSpeedMod, float, activeFloater(), m_sinkingSpeedMod, kObjTemplVehicleConsoleTag)
 
 
 
BF2_CONSOLE_FIELD(gearDownHeight, float, activeLandingGear(), m_gearDownHeight, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(gearUpHeight, float, activeLandingGear(), m_gearUpHeight, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(gearDownSpeed, float, activeLandingGear(), m_gearDownSpeed, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(gearUpSpeed, float, activeLandingGear(), m_gearUpSpeed, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(gearDownDelay, float, activeLandingGear(), m_gearDownDelay, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(gearUpDelay, float, activeLandingGear(), m_gearUpDelay, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(invertGear, bool, activeLandingGear(), m_invertGear, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_FIELD(debugForceGearUp, bool, activeLandingGear(), m_forceGearUp, kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_FIELD(changeLodAt, float, activeRotor(), m_changeLodAt, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(tolerance, float, activeRotor() != 0, getRotorTolerance(),
                        setRotorTolerance, kObjTemplVehicleConsoleTag)
 
namespace /* RECON: unverified */ {
void setRotorEngineName(const std::string& value)
{
    activeRotor()->m_engineName = value;
}
}
BF2_CONSOLE_PROPERTY_FN_VALUE(engineName, std::string, activeRotor() != 0, activeRotor()->m_engineName,
    setRotorEngineName, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(rotationSpeedMod, float, activeRotor(), m_rotationSpeedMod, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(rotationSpeedModBlur, float, activeRotor(), m_rotationSpeedModBlur, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(rotationAxle, int, activeRotor() != 0, activeRotor()->m_rotationAxle,
                        activeRotor()->setRotationAxle, kObjTemplVehicleConsoleTag)

 
 
 
 
BF2_CONSOLE_METHOD_0_RET_ACTIVE(listTemplates, objTemplWingListTemplates, std::string,
                                activeWing() != 0, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(pitchOffset, float, activeWing(), m_pitchOffset, kObjTemplVehicleConsoleTag)
namespace /* RECON: unverified */ {
Vec3 getWingPositionOffset()
{
#if !DEDICATED
    return activeWing()->getPositionOffset();
#else
    return activeWing()->m_positionOffset;
#endif
}
}
BF2_CONSOLE_PROPERTY_FN(positionOffset, Vec3, activeWing() != 0,
    getWingPositionOffset(), setWingPositionOffset, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(wingLift, float, activeWing(), m_wingLift, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(flapLift, float, activeWing(), m_flapLift, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_FIELD(liftRegulated, bool, activeWing(), m_liftRegulated, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(regulateToLift, float, activeWing() != 0, activeWing()->m_regulateToLift,
                        activeWing()->setRegulateToLift, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(wingToRegulatorRatio, float, activeWing() != 0, activeWing()->m_wingToRegulatorRatio,
                        activeWing()->setWingToRegulatorRatio, kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_FIELD(startDelay, float, activeWing(), m_startDelay, kObjTemplVehicleConsoleTag)
 
 
BF2_CONSOLE_PROPERTY_FN_RANGED(input, io::PlayerInputMap,
    VehicleTemplateConsoleAccess::activeForce() != 0, VehicleTemplateConsoleAccess::getForceInput(), VehicleTemplateConsoleAccess::setForceInput, 0, 64, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(force, float, VehicleTemplateConsoleAccess::activeForce() != 0,
                        VehicleTemplateConsoleAccess::getForce(),
                        VehicleTemplateConsoleAccess::setForce, kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN(rotationalForce, Vec3, VehicleTemplateConsoleAccess::activeForce() != 0,
    VehicleTemplateConsoleAccess::getRotationalForce(), VehicleTemplateConsoleAccess::setRotationalForce, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(constantForce, float, VehicleTemplateConsoleAccess::activeForce() != 0,
                        VehicleTemplateConsoleAccess::getConstantForce(),
                        VehicleTemplateConsoleAccess::setConstantForce, kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN(isCounterForce, bool, VehicleTemplateConsoleAccess::activeForce() != 0,
    VehicleTemplateConsoleAccess::getIsCounterForce(), VehicleTemplateConsoleAccess::setIsCounterForce, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(useAbsoluteDirection, bool, VehicleTemplateConsoleAccess::activeForce() != 0,
                        VehicleTemplateConsoleAccess::getUseAbsoluteDirection(),
                        VehicleTemplateConsoleAccess::setUseAbsoluteDirection, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_PROPERTY_FN(onlyWhenOccupied, bool, VehicleTemplateConsoleAccess::activeForce() != 0,
                        VehicleTemplateConsoleAccess::getOnlyWhenOccupied(),
                        VehicleTemplateConsoleAccess::setOnlyWhenOccupied, kObjTemplVehicleConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN(startDelay, float, VehicleTemplateConsoleAccess::activeForce() != 0,
                        VehicleTemplateConsoleAccess::getForceStartDelay(),
                        VehicleTemplateConsoleAccess::setForceStartDelay, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_OBJECT("Sound", 2, 0)
BF2_CONSOLE_PROPERTY_STATIC(startEngines, bool, VehicleTemplateConsoleAccess::getAlwaysPlaySound(),
    VehicleTemplateConsoleAccess::setAlwaysPlaySound, kObjTemplVehicleConsoleTag)
BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 17)
} } }  
/* RECON: missing 33:10372 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::getReturnValueAsString */
/* RECON: missing 33:10451 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::executeObjectMethod */
/* RECON: missing 33:10531 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::getObjectRange */
/* RECON: missing 33:10620 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:10687 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:10693 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::isObjectActive */
/* RECON: missing 33:10694 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::checkObjectRange */
/* RECON: missing 33:10761 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::getObjectRangeAsString */
/* RECON: missing 33:10766 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::getObjectRange */
/* RECON: missing 33:10838 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::checkObjectRange */
/* RECON: missing 33:10971 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::getObjectRangeAsString */
/* RECON: missing 33:11037 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::checkObjectRange */
/* RECON: missing 33:11073 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::isObjectActive */
/* RECON: missing 33:11089 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::~ConsoleClass62 */
/* RECON: missing 33:11125 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::~ConsoleClass70 */
/* RECON: missing 33:11165 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::setArgFromString */
/* RECON: missing 33:11168 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::setArgFromString */
/* RECON: missing 33:11289 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::checkObjectRange */
/* RECON: missing 33:11388 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::objectHasRange */
/* RECON: missing 33:11432 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::setArgFromString */
/* RECON: missing 33:11438 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::executeObjectMethod */
/* RECON: missing 33:11448 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:11510 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::isObjectActive */
/* RECON: missing 33:11517 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::setArgFromString */
/* RECON: missing 33:11639 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::objectHasRange */
/* RECON: missing 33:11676 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::~ConsoleClass98 */
/* RECON: missing 33:11769 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::objectHasRange */
/* RECON: missing 33:11894 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::executeObjectMethod */
/* RECON: missing 33:11901 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::objectHasRange */
/* RECON: missing 33:11999 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::executeObjectMethod */
/* RECON: missing 33:12001 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::getObjectRangeAsString */
/* RECON: missing 33:12024 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::isObjectActive */
/* RECON: missing 33:12096 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::~ConsoleClass116 */
/* RECON: missing 33:12217 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::setArgFromString */
/* RECON: missing 33:12223 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::getObjectRangeAsString */
/* RECON: missing 33:12251 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:12252 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::~ConsoleClass97 */
/* RECON: missing 33:12253 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:12274 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::getObjectRange */
/* RECON: missing 33:12289 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::getObjectRange */
/* RECON: missing 33:12311 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::~ConsoleClass85 */
/* RECON: missing 33:12481 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::checkObjectRange */
/* RECON: missing 33:12503 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::~ConsoleClass197 */
/* RECON: missing 33:12519 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:12689 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::setArgFromString */
/* RECON: missing 33:12719 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::setArgFromString */
/* RECON: missing 33:12743 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:12826 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::checkObjectRange */
/* RECON: missing 33:12832 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::executeObjectMethod */
/* RECON: missing 33:12853 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::getReturnValueAsString */
/* RECON: missing 33:12966 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::setArgFromString */
/* RECON: missing 33:13048 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::checkObjectRange */
/* RECON: missing 33:13216 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::getObjectRangeAsString */
/* RECON: missing 33:13245 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::~ConsoleClass118 */
/* RECON: missing 33:13264 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::isObjectActive */
/* RECON: missing 33:13381 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::getObjectRange */
/* RECON: missing 33:13406 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::executeObjectMethod */
/* RECON: missing 33:13559 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::getObjectRangeAsString */
/* RECON: missing 33:13561 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::isObjectActive */
/* RECON: missing 33:13726 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::getObjectRange */
/* RECON: missing 33:13741 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:13787 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::isObjectActive */
/* RECON: missing 33:13798 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::~ConsoleClass119 */
/* RECON: missing 33:13987 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::isObjectActive */
/* RECON: missing 33:14049 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::~ConsoleClass112 */
/* RECON: missing 33:14089 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::checkObjectRange */
/* RECON: missing 33:14164 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::executeObjectMethod */
/* RECON: missing 33:14179 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::~ConsoleClass140 */
/* RECON: missing 33:14314 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::isObjectActive */
/* RECON: missing 33:14352 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::checkObjectRange */
/* RECON: missing 33:14524 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::executeObjectMethod */
/* RECON: missing 33:14689 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::executeObjectMethod */
/* RECON: missing 33:14694 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::isObjectActive */
/* RECON: missing 33:14838 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::getObjectRangeAsString */
/* RECON: missing 33:14844 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::getObjectRange */
/* RECON: missing 33:14956 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::isObjectActive */
/* RECON: missing 33:14969 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::setArgFromString */
/* RECON: missing 33:15017 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::executeObjectMethod */
/* RECON: missing 33:15061 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::checkObjectRange */
/* RECON: missing 33:15124 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::getObjectRangeAsString */
/* RECON: missing 33:15171 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::setArgFromString */
/* RECON: missing 33:15291 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::checkObjectRange */
/* RECON: missing 33:15306 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::~ConsoleClass198 */
/* RECON: missing 33:15307 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:15332 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::getReturnValueAsString */
/* RECON: missing 33:15370 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::~ConsoleClass191 */
/* RECON: missing 33:15383 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::getReturnValueAsString */
/* RECON: missing 33:15407 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::checkObjectRange */
/* RECON: missing 33:15431 dice::hfe::world::GameLogicObjTemplVehicleModule::getRef */
/* RECON: missing 33:15571 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::getObjectRangeAsString */
/* RECON: missing 33:15603 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::~ConsoleClass117 */
/* RECON: missing 33:15604 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::~ConsoleClass77 */
/* RECON: missing 33:15647 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::getObjectRange */
/* RECON: missing 33:15659 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::setArgFromString */
/* RECON: missing 33:15663 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::getObjectRange */
/* RECON: missing 33:15771 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::~ConsoleClass82 */
/* RECON: missing 33:15826 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::objectHasRange */
/* RECON: missing 33:15843 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::getObjectRangeAsString */
/* RECON: missing 33:15925 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::getObjectRange */
/* RECON: missing 33:15926 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::checkObjectRange */
/* RECON: missing 33:15998 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::isObjectActive */
/* RECON: missing 33:16063 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:16160 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::isObjectActive */
/* RECON: missing 33:16168 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::getReturnValueAsString */
/* RECON: missing 33:16203 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::~ConsoleClass205 */
/* RECON: missing 33:16392 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::objectHasRange */
/* RECON: missing 33:16450 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::objectHasRange */
/* RECON: missing 33:16459 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::checkObjectRange */
/* RECON: missing 33:16460 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::isObjectActive */
/* RECON: missing 33:16550 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:16579 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::objectHasRange */
/* RECON: missing 33:16677 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::objectHasRange */
/* RECON: missing 33:16736 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::executeObjectMethod */
/* RECON: missing 33:16814 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::getObjectRangeAsString */
/* RECON: missing 33:16857 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::executeObjectMethod */
/* RECON: missing 33:17063 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::getReturnValueAsString */
/* RECON: missing 33:17095 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::setArgFromString */
/* RECON: missing 33:17163 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::objectHasRange */
/* RECON: missing 33:17280 dice::hfe::world::ClassFactory */
/* RECON: missing 33:17341 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::~ConsoleClass120 */
/* RECON: missing 33:17355 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::~ConsoleClass163 */
/* RECON: missing 33:17409 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::~ConsoleClass113 */
/* RECON: missing 33:17451 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::isObjectActive */
/* RECON: missing 33:17453 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::~ConsoleClass61 */
/* RECON: missing 33:17534 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::isObjectActive */
/* RECON: missing 33:17561 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::objectHasRange */
/* RECON: missing 33:17562 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::objectHasRange */
/* RECON: missing 33:17572 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::~ConsoleClass141 */
/* RECON: missing 33:17622 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::objectHasRange */
/* RECON: missing 33:17630 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::executeObjectMethod */
/* RECON: missing 33:17724 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::isObjectActive */
/* RECON: missing 33:17725 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::checkObjectRange */
/* RECON: missing 33:17757 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::isObjectActive */
/* RECON: missing 33:17772 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::getObjectRange */
/* RECON: missing 33:17773 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::getObjectRange */
/* RECON: missing 33:17788 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::checkObjectRange */
/* RECON: missing 33:17799 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::getObjectRange */
/* RECON: missing 33:17885 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::setArgFromString */
/* RECON: missing 33:17978 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::getObjectRangeAsString */
/* RECON: missing 33:18025 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::executeObjectMethod */
/* RECON: missing 33:18079 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::getObjectRangeAsString */
/* RECON: missing 33:18185 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::executeObjectMethod */
/* RECON: missing 33:18196 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::getReturnValueAsString */
/* RECON: missing 33:18252 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::getObjectRangeAsString */
/* RECON: missing 33:18432 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::setArgFromString */
/* RECON: missing 33:18441 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::objectHasRange */
/* RECON: missing 33:18487 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::setArgFromString */
/* RECON: missing 33:18603 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::getReturnValueAsString */
/* RECON: missing 33:18630 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::setArgFromString */
/* RECON: missing 33:18687 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::getReturnValueAsString */
/* RECON: missing 33:18708 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::isObjectActive */
/* RECON: missing 33:18736 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::~ConsoleClass118 */
/* RECON: missing 33:18738 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::setArgFromString */
/* RECON: missing 33:18780 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::objectHasRange */
/* RECON: missing 33:18818 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::checkObjectRange */
/* RECON: missing 33:18820 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::setArgFromString */
/* RECON: missing 33:18914 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::checkObjectRange */
/* RECON: missing 33:18951 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::getObjectRange */
/* RECON: missing 33:18997 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::objectHasRange */
/* RECON: missing 33:19000 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::isObjectActive */
/* RECON: missing 33:19032 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::getObjectRangeAsString */
/* RECON: missing 33:19072 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::~ConsoleClass94 */
/* RECON: missing 33:19226 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:19309 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::~ConsoleClass64 */
/* RECON: missing 33:19406 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::getObjectRange */
/* RECON: missing 33:19410 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::checkObjectRange */
/* RECON: missing 33:19424 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::setArgFromString */
/* RECON: missing 33:19448 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::getObjectRange */
/* RECON: missing 33:19461 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::executeObjectMethod */
/* RECON: missing 33:19552 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::setArgFromString */
/* RECON: missing 33:19586 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::setArgFromString */
/* RECON: missing 33:19658 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:19791 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::objectHasRange */
/* RECON: missing 33:19952 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::getObjectRange */
/* RECON: missing 33:19986 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::setArgFromString */
/* RECON: missing 33:20006 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::setArgFromString */
/* RECON: missing 33:20066 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::objectHasRange */
/* RECON: missing 33:20093 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::getObjectRange */
/* RECON: missing 33:20095 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::getObjectRange */
/* RECON: missing 33:20218 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::getObjectRange */
/* RECON: missing 33:20331 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::setArgFromString */
/* RECON: missing 33:20430 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::getObjectRange */
/* RECON: missing 33:20431 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::getObjectRange */
/* RECON: missing 33:20526 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::getObjectRange */
/* RECON: missing 33:20537 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::setArgFromString */
/* RECON: missing 33:20542 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::objectHasRange */
/* RECON: missing 33:20570 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::setArgFromString */
/* RECON: missing 33:20601 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::getObjectRange */
/* RECON: missing 33:20628 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::objectHasRange */
/* RECON: missing 33:20732 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::getObjectRange */
/* RECON: missing 33:20790 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:20793 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:20852 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::executeObjectMethod */
/* RECON: missing 33:20874 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::setArgFromString */
/* RECON: missing 33:21000 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::isObjectActive */
/* RECON: missing 33:21042 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::executeObjectMethod */
/* RECON: missing 33:21059 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::executeObjectMethod */
/* RECON: missing 33:21119 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::getObjectRange */
/* RECON: missing 33:21138 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::objectHasRange */
/* RECON: missing 33:21154 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::~ConsoleClass193 */
/* RECON: missing 33:21192 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::executeObjectMethod */
/* RECON: missing 33:21200 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::executeObjectMethod */
/* RECON: missing 33:21204 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::checkObjectRange */
/* RECON: missing 33:21258 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::getObjectRange */
/* RECON: missing 33:21278 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::objectHasRange */
/* RECON: missing 33:21284 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::getReturnValueAsString */
/* RECON: missing 33:21305 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::isObjectActive */
/* RECON: missing 33:21331 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::checkObjectRange */
/* RECON: missing 33:21348 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::isObjectActive */
/* RECON: missing 33:21422 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::objectHasRange */
/* RECON: missing 33:21485 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::isObjectActive */
/* RECON: missing 33:21615 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::~ConsoleClass197 */
/* RECON: missing 33:21616 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:21660 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::checkObjectRange */
/* RECON: missing 33:21745 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::objectHasRange */
/* RECON: missing 33:21750 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::isObjectActive */
/* RECON: missing 33:21753 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::getReturnValueAsString */
/* RECON: missing 33:21761 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::isObjectActive */
/* RECON: missing 33:21817 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::getReturnValueAsString */
/* RECON: missing 33:21861 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::isObjectActive */
/* RECON: missing 33:21892 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::executeObjectMethod */
/* RECON: missing 33:21969 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::isObjectActive */
/* RECON: missing 33:21970 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::isObjectActive */
/* RECON: missing 33:22027 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::objectHasRange */
/* RECON: missing 33:22056 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::executeObjectMethod */
/* RECON: missing 33:22154 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::isObjectActive */
/* RECON: missing 33:22187 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::executeObjectMethod */
/* RECON: missing 33:22247 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::getReturnValueAsString */
/* RECON: missing 33:22254 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::getObjectRange */
/* RECON: missing 33:22342 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::setArgFromString */
/* RECON: missing 33:22409 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::objectHasRange */
/* RECON: missing 33:22453 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::isObjectActive */
/* RECON: missing 33:22474 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::~ConsoleClass119 */
/* RECON: missing 33:22507 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::~ConsoleClass213 */
/* RECON: missing 33:22555 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::getReturnValueAsString */
/* RECON: missing 33:22643 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::isObjectActive */
/* RECON: missing 33:22745 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::~ConsoleClass86 */
/* RECON: missing 33:22903 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::~ConsoleClass65 */
/* RECON: missing 33:23003 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::executeObjectMethod */
/* RECON: missing 33:23008 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::getReturnValueAsString */
/* RECON: missing 33:23101 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::isObjectActive */
/* RECON: missing 33:23134 dice::hfe::world::ClassFactory */
/* RECON: missing 33:23144 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::getReturnValueAsString */
/* RECON: missing 33:23193 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::getObjectRangeAsString */
/* RECON: missing 33:23194 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::getReturnValueAsString */
/* RECON: missing 33:23242 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::~ConsoleClass88 */
/* RECON: missing 33:23345 dice::hfe::world::GameLogicObjTemplVehicleModule::queryInterface */
/* RECON: missing 33:23403 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::checkObjectRange */
/* RECON: missing 33:23541 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:23630 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::checkObjectRange */
/* RECON: missing 33:23642 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::setArgFromString */
/* RECON: missing 33:23648 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::~ConsoleClass93 */
/* RECON: missing 33:23671 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::getReturnValueAsString */
/* RECON: missing 33:23689 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::objectHasRange */
/* RECON: missing 33:23692 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::~ConsoleClass78 */
/* RECON: missing 33:23719 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::executeObjectMethod */
/* RECON: missing 33:23784 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::isObjectActive */
/* RECON: missing 33:23797 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::checkObjectRange */
/* RECON: missing 33:23828 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::objectHasRange */
/* RECON: missing 33:23867 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::setArgFromString */
/* RECON: missing 33:23880 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::getReturnValueAsString */
/* RECON: missing 33:24077 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::checkObjectRange */
/* RECON: missing 33:24133 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::getReturnValueAsString */
/* RECON: missing 33:24232 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::getObjectRange */
/* RECON: missing 33:24392 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::isObjectActive */
/* RECON: missing 33:24424 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::~ConsoleClass68 */
/* RECON: missing 33:24475 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::executeObjectMethod */
/* RECON: missing 33:24679 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::~ConsoleClass192 */
/* RECON: missing 33:24716 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::checkObjectRange */
/* RECON: missing 33:24801 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:24848 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::getObjectRangeAsString */
/* RECON: missing 33:24916 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::objectHasRange */
/* RECON: missing 33:24951 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::getObjectRange */
/* RECON: missing 33:24994 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::~ConsoleClass140 */
/* RECON: missing 33:25013 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::getObjectRange */
/* RECON: missing 33:25018 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::getReturnValueAsString */
/* RECON: missing 33:25019 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::objectHasRange */
/* RECON: missing 33:25028 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::executeObjectMethod */
/* RECON: missing 33:25153 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::getReturnValueAsString */
/* RECON: missing 33:25179 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::getObjectRangeAsString */
/* RECON: missing 33:25214 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:25217 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::~ConsoleClass196 */
/* RECON: missing 33:25221 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::getReturnValueAsString */
/* RECON: missing 33:25222 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::getObjectRangeAsString */
/* RECON: missing 33:25292 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::getReturnValueAsString */
/* RECON: missing 33:25367 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::~ConsoleClass81 */
/* RECON: missing 33:25381 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::setArgFromString */
/* RECON: missing 33:25406 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:25435 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::~ConsoleClass100 */
/* RECON: missing 33:25451 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::getReturnValueAsString */
/* RECON: missing 33:25475 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::getObjectRangeAsString */
/* RECON: missing 33:25484 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:25578 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::isObjectActive */
/* RECON: missing 33:25609 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::~ConsoleClass94 */
/* RECON: missing 33:25612 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::isObjectActive */
/* RECON: missing 33:25645 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::getObjectRangeAsString */
/* RECON: missing 33:25683 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::~ConsoleClass88 */
/* RECON: missing 33:25711 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::isObjectActive */
/* RECON: missing 33:25717 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::executeObjectMethod */
/* RECON: missing 33:25809 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:25913 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::setArgFromString */
/* RECON: missing 33:26012 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::getObjectRange */
/* RECON: missing 33:26025 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::executeObjectMethod */
/* RECON: missing 33:26028 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::getObjectRangeAsString */
/* RECON: missing 33:26073 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::getObjectRange */
/* RECON: missing 33:26096 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::getObjectRangeAsString */
/* RECON: missing 33:26117 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::isObjectActive */
/* RECON: missing 33:26136 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::objectHasRange */
/* RECON: missing 33:26193 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::getReturnValueAsString */
/* RECON: missing 33:26229 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::executeObjectMethod */
/* RECON: missing 33:26238 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::checkObjectRange */
/* RECON: missing 33:26258 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::getObjectRangeAsString */
/* RECON: missing 33:26291 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::getObjectRangeAsString */
/* RECON: missing 33:26309 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::getReturnValueAsString */
/* RECON: missing 33:26328 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::getObjectRangeAsString */
/* RECON: missing 33:26330 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::isObjectActive */
/* RECON: missing 33:26364 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::getObjectRange */
/* RECON: missing 33:26373 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::objectHasRange */
/* RECON: missing 33:26404 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::objectHasRange */
/* RECON: missing 33:26437 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::getReturnValueAsString */
/* RECON: missing 33:26518 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::setArgFromString */
/* RECON: missing 33:26586 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::setArgFromString */
/* RECON: missing 33:26629 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::~ConsoleClass61 */
/* RECON: missing 33:26648 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::getObjectRange */
/* RECON: missing 33:26690 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::setArgFromString */
/* RECON: missing 33:26729 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::getObjectRangeAsString */
/* RECON: missing 33:26778 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::getObjectRangeAsString */
/* RECON: missing 33:26807 dice::hfe::world::GameLogicObjTemplVehicleModule::release */
/* RECON: missing 33:26861 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::getObjectRangeAsString */
/* RECON: missing 33:27036 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::objectHasRange */
/* RECON: missing 33:27192 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::executeObjectMethod */
/* RECON: missing 33:27251 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::~ConsoleClass172 */
/* RECON: missing 33:27309 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::~ConsoleClass126 */
/* RECON: missing 33:27341 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::executeObjectMethod */
/* RECON: missing 33:27467 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::executeObjectMethod */
/* RECON: missing 33:27495 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::checkObjectRange */
/* RECON: missing 33:27565 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::executeObjectMethod */
/* RECON: missing 33:27608 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::objectHasRange */
/* RECON: missing 33:27624 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::checkObjectRange */
/* RECON: missing 33:27651 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::~ConsoleClass164 */
/* RECON: missing 33:27666 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::~ConsoleClass121 */
/* RECON: missing 33:27702 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::checkObjectRange */
/* RECON: missing 33:27825 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::executeObjectMethod */
/* RECON: missing 33:27893 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::getObjectRangeAsString */
/* RECON: missing 33:27912 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::~ConsoleClass80 */
/* RECON: missing 33:27943 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::getObjectRange */
/* RECON: missing 33:27971 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::objectHasRange */
/* RECON: missing 33:28103 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::objectHasRange */
/* RECON: missing 33:28134 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::getObjectRange */
/* RECON: missing 33:28157 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::isObjectActive */
/* RECON: missing 33:28178 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::checkObjectRange */
/* RECON: missing 33:28231 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::isObjectActive */
/* RECON: missing 33:28293 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::getReturnValueAsString */
/* RECON: missing 33:28330 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::getObjectRangeAsString */
/* RECON: missing 33:28387 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::setArgFromString */
/* RECON: missing 33:28467 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::isObjectActive */
/* RECON: missing 33:28473 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::executeObjectMethod */
/* RECON: missing 33:28572 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::~ConsoleClass57 */
/* RECON: missing 33:28767 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::objectHasRange */
/* RECON: missing 33:28879 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:28900 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::~ConsoleClass123 */
/* RECON: missing 33:28918 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::getObjectRangeAsString */
/* RECON: missing 33:28986 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::executeObjectMethod */
/* RECON: missing 33:29172 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::getObjectRange */
/* RECON: missing 33:29215 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::isObjectActive */
/* RECON: missing 33:29222 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::isObjectActive */
/* RECON: missing 33:29246 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::~ConsoleClass68 */
/* RECON: missing 33:29252 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:29298 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::isObjectActive */
/* RECON: missing 33:29388 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::getObjectRangeAsString */
/* RECON: missing 33:29390 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::getObjectRangeAsString */
/* RECON: missing 33:29472 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::~ConsoleClass101 */
/* RECON: missing 33:29537 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::getObjectRangeAsString */
/* RECON: missing 33:29542 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::executeObjectMethod */
/* RECON: missing 33:29544 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::getObjectRange */
/* RECON: missing 33:29545 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:29605 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::getObjectRangeAsString */
/* RECON: missing 33:29608 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::checkObjectRange */
/* RECON: missing 33:29643 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::executeObjectMethod */
/* RECON: missing 33:29662 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::checkObjectRange */
/* RECON: missing 33:29706 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::isObjectActive */
/* RECON: missing 33:29723 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::getObjectRangeAsString */
/* RECON: missing 33:29741 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::isObjectActive */
/* RECON: missing 33:29769 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::checkObjectRange */
/* RECON: missing 33:29790 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::getObjectRangeAsString */
/* RECON: missing 33:29934 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::isObjectActive */
/* RECON: missing 33:29969 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::executeObjectMethod */
/* RECON: missing 33:30016 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::getReturnValueAsString */
/* RECON: missing 33:30051 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::checkObjectRange */
/* RECON: missing 33:30078 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::executeObjectMethod */
/* RECON: missing 33:30166 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::setArgFromString */
/* RECON: missing 33:30167 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::getObjectRangeAsString */
/* RECON: missing 33:30171 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::setArgFromString */
/* RECON: missing 33:30187 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::getObjectRange */
/* RECON: missing 33:30253 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::getObjectRange */
/* RECON: missing 33:30296 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::setArgFromString */
/* RECON: missing 33:30374 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:30379 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::objectHasRange */
/* RECON: missing 33:30428 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::getObjectRange */
/* RECON: missing 33:30486 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::checkObjectRange */
/* RECON: missing 33:30587 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:30681 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::getObjectRange */
/* RECON: missing 33:30743 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::checkObjectRange */
/* RECON: missing 33:30778 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::setArgFromString */
/* RECON: missing 33:30808 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::checkObjectRange */
/* RECON: missing 33:30899 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::checkObjectRange */
/* RECON: missing 33:30922 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::~ConsoleClass196 */
/* RECON: missing 33:30930 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:30988 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::getReturnValueAsString */
/* RECON: missing 33:31073 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::executeObjectMethod */
/* RECON: missing 33:31122 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::getReturnValueAsString */
/* RECON: missing 33:31186 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::getReturnValueAsString */
/* RECON: missing 33:31212 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::checkObjectRange */
/* RECON: missing 33:31234 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::setArgFromString */
/* RECON: missing 33:31254 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::getObjectRange */
/* RECON: missing 33:31281 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::~ConsoleClass70 */
/* RECON: missing 33:31305 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::~ConsoleClass91 */
/* RECON: missing 33:31307 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::objectHasRange */
/* RECON: missing 33:31340 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::getReturnValueAsString */
/* RECON: missing 33:31475 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::setArgFromString */
/* RECON: missing 33:31529 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::executeObjectMethod */
/* RECON: missing 33:31610 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::checkObjectRange */
/* RECON: missing 33:31647 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::setArgFromString */
/* RECON: missing 33:31708 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::getReturnValueAsString */
/* RECON: missing 33:31769 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::isObjectActive */
/* RECON: missing 33:31825 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::getReturnValueAsString */
/* RECON: missing 33:31875 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::setArgFromString */
/* RECON: missing 33:31927 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::objectHasRange */
/* RECON: missing 33:31928 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::setArgFromString */
/* RECON: missing 33:32059 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::getReturnValueAsString */
/* RECON: missing 33:32099 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::getReturnValueAsString */
/* RECON: missing 33:32117 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::executeObjectMethod */
/* RECON: missing 33:32130 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::getReturnValueAsString */
/* RECON: missing 33:32152 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::objectHasRange */
/* RECON: missing 33:32272 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::objectHasRange */
/* RECON: missing 33:32370 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::getObjectRangeAsString */
/* RECON: missing 33:32379 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::executeObjectMethod */
/* RECON: missing 33:32399 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::executeObjectMethod */
/* RECON: missing 33:32485 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::getReturnValueAsString */
/* RECON: missing 33:32521 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::getObjectRange */
/* RECON: missing 33:32570 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::executeObjectMethod */
/* RECON: missing 33:32582 dice::hfe::world::ClassFactory */
/* RECON: missing 33:32670 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::objectHasRange */
/* RECON: missing 33:32696 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::getReturnValueAsString */
/* RECON: missing 33:32712 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::setArgFromString */
/* RECON: missing 33:32743 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:32818 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::isObjectActive */
/* RECON: missing 33:32839 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::setArgFromString */
/* RECON: missing 33:32840 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::objectHasRange */
/* RECON: missing 33:32981 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::objectHasRange */
/* RECON: missing 33:33080 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::checkObjectRange */
/* RECON: missing 33:33112 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::getObjectRangeAsString */
/* RECON: missing 33:33314 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::objectHasRange */
/* RECON: missing 33:33370 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::getObjectRangeAsString */
/* RECON: missing 33:33438 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::isObjectActive */
/* RECON: missing 33:33505 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::getObjectRangeAsString */
/* RECON: missing 33:33531 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::isObjectActive */
/* RECON: missing 33:33570 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::setArgFromString */
/* RECON: missing 33:33671 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::setArgFromString */
/* RECON: missing 33:33685 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::getObjectRangeAsString */
/* RECON: missing 33:33740 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::checkObjectRange */
/* RECON: missing 33:33777 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::~ConsoleClass141 */
/* RECON: missing 33:33783 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::getReturnValueAsString */
/* RECON: missing 33:33784 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::getReturnValueAsString */
/* RECON: missing 33:33893 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::checkObjectRange */
/* RECON: missing 33:33895 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::executeObjectMethod */
/* RECON: missing 33:33958 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::getObjectRangeAsString */
/* RECON: missing 33:34001 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::executeObjectMethod */
/* RECON: missing 33:34010 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::~ConsoleClass209 */
/* RECON: missing 33:34022 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::getReturnValueAsString */
/* RECON: missing 33:34072 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::getObjectRange */
/* RECON: missing 33:34118 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:34138 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::isObjectActive */
/* RECON: missing 33:34193 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::setArgFromString */
/* RECON: missing 33:34199 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::getObjectRange */
/* RECON: missing 33:34210 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::executeObjectMethod */
/* RECON: missing 33:34227 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::~ConsoleClass123 */
/* RECON: missing 33:34327 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::getObjectRange */
/* RECON: missing 33:34375 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::getObjectRangeAsString */
/* RECON: missing 33:34422 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::executeObjectMethod */
/* RECON: missing 33:34445 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::checkObjectRange */
/* RECON: missing 33:34534 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::~ConsoleClass107 */
/* RECON: missing 33:34666 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::isObjectActive */
/* RECON: missing 33:34707 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::getObjectRange */
/* RECON: missing 33:34897 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::setArgFromString */
/* RECON: missing 33:34991 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::setArgFromString */
/* RECON: missing 33:34992 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::getReturnValueAsString */
/* RECON: missing 33:34993 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::getReturnValueAsString */
/* RECON: missing 33:35017 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::setArgFromString */
/* RECON: missing 33:35067 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::getObjectRange */
/* RECON: missing 33:35128 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::isObjectActive */
/* RECON: missing 33:35157 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::checkObjectRange */
/* RECON: missing 33:35203 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::checkObjectRange */
/* RECON: missing 33:35208 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::executeObjectMethod */
/* RECON: missing 33:35281 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:35303 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::getObjectRange */
/* RECON: missing 33:35356 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::executeObjectMethod */
/* RECON: missing 33:35368 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::getObjectRange */
/* RECON: missing 33:35377 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::~ConsoleClass98 */
/* RECON: missing 33:35404 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::getObjectRange */
/* RECON: missing 33:35447 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::executeObjectMethod */
/* RECON: missing 33:35536 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::getReturnValueAsString */
/* RECON: missing 33:35550 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::setArgFromString */
/* RECON: missing 33:35558 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::executeObjectMethod */
/* RECON: missing 33:35563 dice::hfe::world::ClassFactory */
/* RECON: missing 33:35564 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::~ConsoleClass85 */
/* RECON: missing 33:35572 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::checkObjectRange */
/* RECON: missing 33:35595 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::objectHasRange */
/* RECON: missing 33:35643 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::isObjectActive */
/* RECON: missing 33:35746 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::setArgFromString */
/* RECON: missing 33:35748 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::getReturnValueAsString */
/* RECON: missing 33:35775 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::getReturnValueAsString */
/* RECON: missing 33:35842 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::isObjectActive */
/* RECON: missing 33:35851 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::~ConsoleClass65 */
/* RECON: missing 33:35900 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::objectHasRange */
/* RECON: missing 33:36030 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::executeObjectMethod */
/* RECON: missing 33:36210 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::setArgFromString */
/* RECON: missing 33:36227 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::objectHasRange */
/* RECON: missing 33:36243 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::getObjectRange */
/* RECON: missing 33:36351 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::getObjectRange */
/* RECON: missing 33:36386 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::objectHasRange */
/* RECON: missing 33:36435 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::executeObjectMethod */
/* RECON: missing 33:36598 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::~ConsoleClass95 */
/* RECON: missing 33:36662 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::~ConsoleClass125 */
/* RECON: missing 33:36676 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::objectHasRange */
/* RECON: missing 33:36944 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::getObjectRangeAsString */
/* RECON: missing 33:36945 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::setArgFromString */
/* RECON: missing 33:36955 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::getReturnValueAsString */
/* RECON: missing 33:37035 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::~ConsoleClass109 */
/* RECON: missing 33:37047 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::setArgFromString */
/* RECON: missing 33:37100 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::getObjectRange */
/* RECON: missing 33:37102 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::isObjectActive */
/* RECON: missing 33:37194 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::getReturnValueAsString */
/* RECON: missing 33:37216 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::getReturnValueAsString */
/* RECON: missing 33:37237 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::objectHasRange */
/* RECON: missing 33:37520 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::~ConsoleClass139 */
/* RECON: missing 33:37543 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::setArgFromString */
/* RECON: missing 33:37552 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::isObjectActive */
/* RECON: missing 33:37635 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::getObjectRangeAsString */
/* RECON: missing 33:37676 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::executeObjectMethod */
/* RECON: missing 33:37690 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::getReturnValueAsString */
/* RECON: missing 33:37750 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::~ConsoleClass208 */
/* RECON: missing 33:37759 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::getObjectRangeAsString */
/* RECON: missing 33:37902 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::objectHasRange */
/* RECON: missing 33:37910 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:37968 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::isObjectActive */
/* RECON: missing 33:37982 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::~ConsoleClass77 */
/* RECON: missing 33:37983 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::checkObjectRange */
/* RECON: missing 33:38000 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::~ConsoleClass108 */
/* RECON: missing 33:38001 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::checkObjectRange */
/* RECON: missing 33:38012 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::checkObjectRange */
/* RECON: missing 33:38159 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::getReturnValueAsString */
/* RECON: missing 33:38240 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::getObjectRange */
/* RECON: missing 33:38291 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::isObjectActive */
/* RECON: missing 33:38311 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::getObjectRange */
/* RECON: missing 33:38315 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::getObjectRangeAsString */
/* RECON: missing 33:38377 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::setArgFromString */
/* RECON: missing 33:38408 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::checkObjectRange */
/* RECON: missing 33:38528 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::getObjectRange */
/* RECON: missing 33:38533 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::getReturnValueAsString */
/* RECON: missing 33:38544 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::isObjectActive */
/* RECON: missing 33:38564 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::~ConsoleClass194 */
/* RECON: missing 33:38644 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::~ConsoleClass97 */
/* RECON: missing 33:38714 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::executeObjectMethod */
/* RECON: missing 33:38737 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::setArgFromString */
/* RECON: missing 33:38808 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::objectHasRange */
/* RECON: missing 33:38895 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::setArgFromString */
/* RECON: missing 33:38956 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::~ConsoleClass142 */
/* RECON: missing 33:39043 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::~ConsoleClass79 */
/* RECON: missing 33:39060 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::~ConsoleClass84 */
/* RECON: missing 33:39135 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::setArgFromString */
/* RECON: missing 33:39248 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::objectHasRange */
/* RECON: missing 33:39279 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::setArgFromString */
/* RECON: missing 33:39294 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::getObjectRangeAsString */
/* RECON: missing 33:39307 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::objectHasRange */
/* RECON: missing 33:39370 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::getReturnValueAsString */
/* RECON: missing 33:39403 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::isObjectActive */
/* RECON: missing 33:39483 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::setArgFromString */
/* RECON: missing 33:39488 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::~ConsoleClass58 */
/* RECON: missing 33:39500 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::getReturnValueAsString */
/* RECON: missing 33:39591 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::getObjectRangeAsString */
/* RECON: missing 33:39602 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:39644 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::setArgFromString */
/* RECON: missing 33:39695 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:39708 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::executeObjectMethod */
/* RECON: missing 33:39807 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::executeObjectMethod */
/* RECON: missing 33:39905 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::checkObjectRange */
/* RECON: missing 33:39911 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::objectHasRange */
/* RECON: missing 33:39924 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::objectHasRange */
/* RECON: missing 33:39983 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::setArgFromString */
/* RECON: missing 33:40005 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::getReturnValueAsString */
/* RECON: missing 33:40024 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::getObjectRangeAsString */
/* RECON: missing 33:40117 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::getReturnValueAsString */
/* RECON: missing 33:40217 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::setArgFromString */
/* RECON: missing 33:40240 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::setArgFromString */
/* RECON: missing 33:40266 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::executeObjectMethod */
/* RECON: missing 33:40277 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::checkObjectRange */
/* RECON: missing 33:40286 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::setArgFromString */
/* RECON: missing 33:40296 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::getObjectRange */
/* RECON: missing 33:40385 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::getObjectRange */
/* RECON: missing 33:40430 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::getObjectRange */
/* RECON: missing 33:40437 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::~ConsoleClass124 */
/* RECON: missing 33:40478 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::getReturnValueAsString */
/* RECON: missing 33:40497 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::checkObjectRange */
/* RECON: missing 33:40503 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::executeObjectMethod */
/* RECON: missing 33:40577 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::objectHasRange */
/* RECON: missing 33:40604 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::checkObjectRange */
/* RECON: missing 33:40605 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::getReturnValueAsString */
/* RECON: missing 33:40612 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::executeObjectMethod */
/* RECON: missing 33:40670 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::isObjectActive */
/* RECON: missing 33:40679 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::objectHasRange */
/* RECON: missing 33:40686 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::getReturnValueAsString */
/* RECON: missing 33:40687 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::getReturnValueAsString */
/* RECON: missing 33:40706 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::objectHasRange */
/* RECON: missing 33:40818 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::objectHasRange */
/* RECON: missing 33:40854 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::getObjectRangeAsString */
/* RECON: missing 33:40940 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::executeObjectMethod */
/* RECON: missing 33:40961 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::~ConsoleClass193 */
/* RECON: missing 33:41046 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::executeObjectMethod */
/* RECON: missing 33:41071 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::objectHasRange */
/* RECON: missing 33:41095 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::getObjectRangeAsString */
/* RECON: missing 33:41117 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:41131 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::~ConsoleClass161 */
/* RECON: missing 33:41309 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::checkObjectRange */
/* RECON: missing 33:41367 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::getReturnValueAsString */
/* RECON: missing 33:41395 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::checkObjectRange */
/* RECON: missing 33:41510 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::setArgFromString */
/* RECON: missing 33:41548 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::getObjectRangeAsString */
/* RECON: missing 33:41562 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::executeObjectMethod */
/* RECON: missing 33:41586 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::isObjectActive */
/* RECON: missing 33:41603 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::isObjectActive */
/* RECON: missing 33:41635 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::~ConsoleClass84 */
/* RECON: missing 33:41710 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::getObjectRange */
/* RECON: missing 33:41714 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::getObjectRange */
/* RECON: missing 33:41914 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::~ConsoleClass82 */
/* RECON: missing 33:41943 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::getReturnValueAsString */
/* RECON: missing 33:41966 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::setArgFromString */
/* RECON: missing 33:41980 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:41992 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::checkObjectRange */
/* RECON: missing 33:42171 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::objectHasRange */
/* RECON: missing 33:42186 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::objectHasRange */
/* RECON: missing 33:42198 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::getReturnValueAsString */
/* RECON: missing 33:42229 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::getObjectRange */
/* RECON: missing 33:42306 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::objectHasRange */
/* RECON: missing 33:42354 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::getObjectRange */
/* RECON: missing 33:42382 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::getObjectRange */
/* RECON: missing 33:42389 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::isObjectActive */
/* RECON: missing 33:42398 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::executeObjectMethod */
/* RECON: missing 33:42431 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::executeObjectMethod */
/* RECON: missing 33:42435 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::getObjectRangeAsString */
/* RECON: missing 33:42446 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::~ConsoleClass191 */
/* RECON: missing 33:42488 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::~ConsoleClass63 */
/* RECON: missing 33:42582 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::isObjectActive */
/* RECON: missing 33:42700 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::setArgFromString */
/* RECON: missing 33:42728 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::~ConsoleClass139 */
/* RECON: missing 33:42772 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:42812 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::getObjectRange */
/* RECON: missing 33:42847 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::getObjectRangeAsString */
/* RECON: missing 33:42885 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:42890 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::~ConsoleClass198 */
/* RECON: missing 33:42940 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::checkObjectRange */
/* RECON: missing 33:42947 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::~ConsoleClass76 */
/* RECON: missing 33:43056 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::setArgFromString */
/* RECON: missing 33:43087 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:43088 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:43107 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::setArgFromString */
/* RECON: missing 33:43141 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::isObjectActive */
/* RECON: missing 33:43203 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::checkObjectRange */
/* RECON: missing 33:43290 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::getObjectRangeAsString */
/* RECON: missing 33:43298 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::isObjectActive */
/* RECON: missing 33:43321 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::getObjectRange */
/* RECON: missing 33:43322 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:43366 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::isObjectActive */
/* RECON: missing 33:43434 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::getReturnValueAsString */
/* RECON: missing 33:43497 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::isObjectActive */
/* RECON: missing 33:43625 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::getObjectRangeAsString */
/* RECON: missing 33:43810 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::getReturnValueAsString */
/* RECON: missing 33:43897 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::executeObjectMethod */
/* RECON: missing 33:43949 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::getObjectRangeAsString */
/* RECON: missing 33:44044 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::getObjectRange */
/* RECON: missing 33:44185 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::getObjectRangeAsString */
/* RECON: missing 33:44187 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::getObjectRange */
/* RECON: missing 33:44269 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::executeObjectMethod */
/* RECON: missing 33:44324 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::executeObjectMethod */
/* RECON: missing 33:44413 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::checkObjectRange */
/* RECON: missing 33:44418 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::getObjectRange */
/* RECON: missing 33:44480 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::getObjectRangeAsString */
/* RECON: missing 33:44510 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::checkObjectRange */
/* RECON: missing 33:44711 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::executeObjectMethod */
/* RECON: missing 33:44779 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::~ConsoleClass83 */
/* RECON: missing 33:44795 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::isObjectActive */
/* RECON: missing 33:44797 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::~ConsoleClass142 */
/* RECON: missing 33:44836 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::objectHasRange */
/* RECON: missing 33:44851 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::~ConsoleClass58 */
/* RECON: missing 33:44899 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::~ConsoleClass162 */
/* RECON: missing 33:44902 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::executeObjectMethod */
/* RECON: missing 33:45011 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::objectHasRange */
/* RECON: missing 33:45064 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::getObjectRangeAsString */
/* RECON: missing 33:45095 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::setArgFromString */
/* RECON: missing 33:45115 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::checkObjectRange */
/* RECON: missing 33:45232 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::~ConsoleClass112 */
/* RECON: missing 33:45360 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::executeObjectMethod */
/* RECON: missing 33:45457 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:45495 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::objectHasRange */
/* RECON: missing 33:45543 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::isObjectActive */
/* RECON: missing 33:45623 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::checkObjectRange */
/* RECON: missing 33:45761 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:45850 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::objectHasRange */
/* RECON: missing 33:45937 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::setArgFromString */
/* RECON: missing 33:45960 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::isObjectActive */
/* RECON: missing 33:45994 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::checkObjectRange */
/* RECON: missing 33:46065 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:46073 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:46089 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::~ConsoleClass213 */
/* RECON: missing 33:46218 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::getObjectRangeAsString */
/* RECON: missing 33:46351 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::getReturnValueAsString */
/* RECON: missing 33:46386 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::setArgFromString */
/* RECON: missing 33:46546 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::~ConsoleClass99 */
/* RECON: missing 33:46680 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::getObjectRangeAsString */
/* RECON: missing 33:46694 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::getObjectRange */
/* RECON: missing 33:46875 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::executeObjectMethod */
/* RECON: missing 33:46894 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::getObjectRange */
/* RECON: missing 33:46945 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::~ConsoleClass110 */
/* RECON: missing 33:46979 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::getObjectRangeAsString */
/* RECON: missing 33:47045 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::~ConsoleClass67 */
/* RECON: missing 33:47167 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::executeObjectMethod */
/* RECON: missing 33:47176 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::objectHasRange */
/* RECON: missing 33:47187 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:47251 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::setArgFromString */
/* RECON: missing 33:47264 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::objectHasRange */
/* RECON: missing 33:47283 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::~ConsoleClass78 */
/* RECON: missing 33:47337 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:47339 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::getReturnValueAsString */
/* RECON: missing 33:47385 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::getReturnValueAsString */
/* RECON: missing 33:47427 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::isObjectActive */
/* RECON: missing 33:47458 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::getObjectRangeAsString */
/* RECON: missing 33:47471 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::executeObjectMethod */
/* RECON: missing 33:47514 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::getObjectRange */
/* RECON: missing 33:47563 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::getObjectRange */
/* RECON: missing 33:47622 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::getObjectRange */
/* RECON: missing 33:47652 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::getObjectRangeAsString */
/* RECON: missing 33:47727 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::getObjectRangeAsString */
/* RECON: missing 33:47968 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::checkObjectRange */
/* RECON: missing 33:48055 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::executeObjectMethod */
/* RECON: missing 33:48098 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::setArgFromString */
/* RECON: missing 33:48134 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::checkObjectRange */
/* RECON: missing 33:48205 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::getReturnValueAsString */
/* RECON: missing 33:48283 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::getObjectRangeAsString */
/* RECON: missing 33:48408 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::getReturnValueAsString */
/* RECON: missing 33:48415 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::checkObjectRange */
/* RECON: missing 33:48419 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:48469 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::setArgFromString */
/* RECON: missing 33:48499 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:48614 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::setArgFromString */
/* RECON: missing 33:48826 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::checkObjectRange */
/* RECON: missing 33:48887 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::objectHasRange */
/* RECON: missing 33:48888 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::objectHasRange */
/* RECON: missing 33:49035 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::setArgFromString */
/* RECON: missing 33:49217 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::setArgFromString */
/* RECON: missing 33:49226 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::setArgFromString */
/* RECON: missing 33:49361 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::getObjectRange */
/* RECON: missing 33:49405 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::~ConsoleClass81 */
/* RECON: missing 33:49424 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::setArgFromString */
/* RECON: missing 33:49466 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::isObjectActive */
/* RECON: missing 33:49477 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::executeObjectMethod */
/* RECON: missing 33:49586 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::objectHasRange */
/* RECON: missing 33:49615 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::setArgFromString */
/* RECON: missing 33:49618 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::~ConsoleClass109 */
/* RECON: missing 33:49677 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::isObjectActive */
/* RECON: missing 33:49705 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::isObjectActive */
/* RECON: missing 33:49748 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::~ConsoleClass114 */
/* RECON: missing 33:49872 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::executeObjectMethod */
/* RECON: missing 33:49930 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::executeObjectMethod */
/* RECON: missing 33:49943 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::~ConsoleClass159 */
/* RECON: missing 33:49999 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::~ConsoleClass86 */
/* RECON: missing 33:50031 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::isObjectActive */
/* RECON: missing 33:50184 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::objectHasRange */
/* RECON: missing 33:50190 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::executeObjectMethod */
/* RECON: missing 33:50223 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::executeObjectMethod */
/* RECON: missing 33:50233 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::checkObjectRange */
/* RECON: missing 33:50289 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::getObjectRangeAsString */
/* RECON: missing 33:50408 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::objectHasRange */
/* RECON: missing 33:50594 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::checkObjectRange */
/* RECON: missing 33:50658 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::setArgFromString */
/* RECON: missing 33:50670 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::getObjectRange */
/* RECON: missing 33:50749 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::getObjectRangeAsString */
/* RECON: missing 33:50768 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::isObjectActive */
/* RECON: missing 33:50769 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::isObjectActive */
/* RECON: missing 33:50814 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::isObjectActive */
/* RECON: missing 33:50979 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::getObjectRange */
/* RECON: missing 33:50996 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::objectHasRange */
/* RECON: missing 33:50997 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::getReturnValueAsString */
/* RECON: missing 33:51003 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:51070 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::isObjectActive */
/* RECON: missing 33:51074 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::objectHasRange */
/* RECON: missing 33:51088 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::getReturnValueAsString */
/* RECON: missing 33:51125 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::getObjectRange */
/* RECON: missing 33:51274 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::~ConsoleClass206 */
/* RECON: missing 33:51292 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::executeObjectMethod */
/* RECON: missing 33:51421 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::~ConsoleClass66 */
/* RECON: missing 33:51452 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::getReturnValueAsString */
/* RECON: missing 33:51494 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::executeObjectMethod */
/* RECON: missing 33:51498 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::executeObjectMethod */
/* RECON: missing 33:51510 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::getObjectRangeAsString */
/* RECON: missing 33:51547 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::isObjectActive */
/* RECON: missing 33:51640 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::getObjectRange */
/* RECON: missing 33:51641 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::getObjectRange */
/* RECON: missing 33:51699 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::executeObjectMethod */
/* RECON: missing 33:51746 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::getReturnValueAsString */
/* RECON: missing 33:51751 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::getObjectRangeAsString */
/* RECON: missing 33:51752 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::getObjectRangeAsString */
/* RECON: missing 33:51839 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::isObjectActive */
/* RECON: missing 33:51877 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::objectHasRange */
/* RECON: missing 33:51878 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::objectHasRange */
/* RECON: missing 33:51887 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::objectHasRange */
/* RECON: missing 33:51932 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::checkObjectRange */
/* RECON: missing 33:51949 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::~ConsoleClass113 */
/* RECON: missing 33:51955 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::setArgFromString */
/* RECON: missing 33:52021 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::executeObjectMethod */
/* RECON: missing 33:52088 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::checkObjectRange */
/* RECON: missing 33:52241 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::isObjectActive */
/* RECON: missing 33:52302 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::~ConsoleClass110 */
/* RECON: missing 33:52631 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::getObjectRange */
/* RECON: missing 33:52653 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::getReturnValueAsString */
/* RECON: missing 33:52772 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::~ConsoleClass161 */
/* RECON: missing 33:52775 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::objectHasRange */
/* RECON: missing 33:52862 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::getObjectRangeAsString */
/* RECON: missing 33:52961 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::objectHasRange */
/* RECON: missing 33:52970 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::getObjectRangeAsString */
/* RECON: missing 33:53024 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::isObjectActive */
/* RECON: missing 33:53069 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::getObjectRangeAsString */
/* RECON: missing 33:53139 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::objectHasRange */
/* RECON: missing 33:53178 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:53190 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::executeObjectMethod */
/* RECON: missing 33:53198 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::getReturnValueAsString */
/* RECON: missing 33:53341 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::~ConsoleClass64 */
/* RECON: missing 33:53391 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::isObjectActive */
/* RECON: missing 33:53434 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::~ConsoleClass115 */
/* RECON: missing 33:53459 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::~ConsoleClass87 */
/* RECON: missing 33:53473 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::getReturnValueAsString */
/* RECON: missing 33:53522 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::executeObjectMethod */
/* RECON: missing 33:53541 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::getReturnValueAsString */
/* RECON: missing 33:53578 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::executeObjectMethod */
/* RECON: missing 33:53658 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::getObjectRange */
/* RECON: missing 33:53659 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::~ConsoleClass125 */
/* RECON: missing 33:53668 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::getObjectRange */
/* RECON: missing 33:53715 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::getObjectRangeAsString */
/* RECON: missing 33:53790 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::objectHasRange */
/* RECON: missing 33:53823 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::getReturnValueAsString */
/* RECON: missing 33:53836 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::getObjectRangeAsString */
/* RECON: missing 33:53837 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::executeObjectMethod */
/* RECON: missing 33:53847 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::checkObjectRange */
/* RECON: missing 33:53903 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::getReturnValueAsString */
/* RECON: missing 33:54155 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::executeObjectMethod */
/* RECON: missing 33:54344 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::getObjectRange */
/* RECON: missing 33:54399 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::isObjectActive */
/* RECON: missing 33:54476 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:54550 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::getObjectRangeAsString */
/* RECON: missing 33:54580 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::~ConsoleClass117 */
/* RECON: missing 33:54610 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:54681 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::getObjectRangeAsString */
/* RECON: missing 33:54701 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::objectHasRange */
/* RECON: missing 33:54762 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::objectHasRange */
/* RECON: missing 33:54838 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::getReturnValueAsString */
/* RECON: missing 33:54839 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::checkObjectRange */
/* RECON: missing 33:54982 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::checkObjectRange */
/* RECON: missing 33:54984 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::getObjectRangeAsString */
/* RECON: missing 33:54992 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::getObjectRangeAsString */
/* RECON: missing 33:54994 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::getReturnValueAsString */
/* RECON: missing 33:55077 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::~ConsoleClass115 */
/* RECON: missing 33:55118 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::getObjectRangeAsString */
/* RECON: missing 33:55153 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::isObjectActive */
/* RECON: missing 33:55229 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::getObjectRangeAsString */
/* RECON: missing 33:55241 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::isObjectActive */
/* RECON: missing 33:55251 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:55355 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::~ConsoleClass79 */
/* RECON: missing 33:55462 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::getObjectRangeAsString */
/* RECON: missing 33:55555 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::checkObjectRange */
/* RECON: missing 33:55563 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::objectHasRange */
/* RECON: missing 33:55580 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::objectHasRange */
/* RECON: missing 33:55696 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::~ConsoleClass159 */
/* RECON: missing 33:55708 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::checkObjectRange */
/* RECON: missing 33:55713 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass97::setArgFromString */
/* RECON: missing 33:55716 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::checkObjectRange */
/* RECON: missing 33:55732 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::~ConsoleClass114 */
/* RECON: missing 33:55910 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::objectHasRange */
/* RECON: missing 33:55934 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::isObjectActive */
/* RECON: missing 33:56005 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::~ConsoleClass192 */
/* RECON: missing 33:56010 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::checkObjectRange */
/* RECON: missing 33:56218 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::getReturnValueAsString */
/* RECON: missing 33:56222 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::~ConsoleClass66 */
/* RECON: missing 33:56242 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::objectHasRange */
/* RECON: missing 33:56261 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::getObjectRange */
/* RECON: missing 33:56293 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:56398 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:56423 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass85::getObjectRange */
/* RECON: missing 33:56431 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::~ConsoleClass67 */
/* RECON: missing 33:56506 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::checkObjectRange */
/* RECON: missing 33:56543 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::~ConsoleClass207 */
/* RECON: missing 33:56569 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::objectHasRange */
/* RECON: missing 33:56669 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::executeObjectMethod */
/* RECON: missing 33:56687 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:56786 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::getObjectRange */
/* RECON: missing 33:56824 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::getObjectRangeAsString */
/* RECON: missing 33:56872 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::setArgFromString */
/* RECON: missing 33:56889 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::executeObjectMethod */
/* RECON: missing 33:56904 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::checkObjectRange */
/* RECON: missing 33:56978 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::setArgFromString */
/* RECON: missing 33:57044 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::getObjectRangeAsString */
/* RECON: missing 33:57166 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::~ConsoleClass91 */
/* RECON: missing 33:57168 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::getObjectRange */
/* RECON: missing 33:57243 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass93::~ConsoleClass93 */
/* RECON: missing 33:57261 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::checkObjectRange */
/* RECON: missing 33:57388 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::setArgFromString */
/* RECON: missing 33:57500 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::getReturnValueAsString */
/* RECON: missing 33:57566 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass161::isObjectActive */
/* RECON: missing 33:57568 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::isObjectActive */
/* RECON: missing 33:57603 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass143::checkObjectRange */
/* RECON: missing 33:57657 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::~ConsoleClass83 */
/* RECON: missing 33:57718 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::objectHasRange */
/* RECON: missing 33:57731 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::getObjectRangeAsString */
/* RECON: missing 33:57784 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::executeObjectMethod */
/* RECON: missing 33:57987 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::getObjectRangeAsString */
/* RECON: missing 33:58142 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::~ConsoleClass203 */
/* RECON: missing 33:58254 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::setArgFromString */
/* RECON: missing 33:58270 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::isObjectActive */
/* RECON: missing 33:58272 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::setArgFromString */
/* RECON: missing 33:58319 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:58415 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::setArgFromString */
/* RECON: missing 33:58487 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::~ConsoleClass108 */
/* RECON: missing 33:58562 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::~ConsoleClass101 */
/* RECON: missing 33:58583 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::~ConsoleClass107 */
/* RECON: missing 33:58598 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:58599 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::~ConsoleClass194 */
/* RECON: missing 33:58671 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::getObjectRange */
/* RECON: missing 33:58763 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:58770 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::setArgFromString */
/* RECON: missing 33:58771 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::getObjectRange */
/* RECON: missing 33:58789 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::getObjectRangeAsString */
/* RECON: missing 33:58827 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::setArgFromString */
/* RECON: missing 33:58868 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::~ConsoleClass124 */
/* RECON: missing 33:58919 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::getReturnValueAsString */
/* RECON: missing 33:59101 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::getObjectRangeAsString */
/* RECON: missing 33:59130 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass110::checkObjectRange */
/* RECON: missing 33:59160 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::isObjectActive */
/* RECON: missing 33:59166 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass153::isObjectActive */
/* RECON: missing 33:59224 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::isObjectActive */
/* RECON: missing 33:59281 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass159::checkObjectRange */
/* RECON: missing 33:59400 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::executeObjectMethod */
/* RECON: missing 33:59581 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::getObjectRange */
/* RECON: missing 33:59635 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::setArgFromString */
/* RECON: missing 33:59638 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::getObjectRangeAsString */
/* RECON: missing 33:59666 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass81::objectHasRange */
/* RECON: missing 33:59693 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass92::getObjectRangeAsString */
/* RECON: missing 33:59780 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::getObjectRangeAsString */
/* RECON: missing 33:59864 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::isObjectActive */
/* RECON: missing 33:59879 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::checkObjectRange */
/* RECON: missing 33:59893 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::checkObjectRange */
/* RECON: missing 33:59909 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::objectHasRange */
/* RECON: missing 33:59922 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::getReturnValueAsString */
/* RECON: missing 33:60106 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::checkObjectRange */
/* RECON: missing 33:60107 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::~ConsoleClass206 */
/* RECON: missing 33:60126 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass82::getObjectRange */
/* RECON: missing 33:60286 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::getObjectRangeAsString */
/* RECON: missing 33:60457 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::~ConsoleClass106 */
/* RECON: missing 33:60532 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass206::getReturnValueAsString */
/* RECON: missing 33:60573 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::getObjectRangeAsString */
/* RECON: missing 33:60574 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::getObjectRangeAsString */
/* RECON: missing 33:60583 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::getObjectRange */
/* RECON: missing 33:60625 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::getObjectRangeAsString */
/* RECON: missing 33:60675 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::getObjectRange */
/* RECON: missing 33:60676 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::setArgFromString */
/* RECON: missing 33:60787 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:60803 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:60848 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::getObjectRangeAsString */
/* RECON: missing 33:60914 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::~ConsoleClass126 */
/* RECON: missing 33:60935 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass141::getObjectRangeAsString */
/* RECON: missing 33:60979 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::getObjectRange */
/* RECON: missing 33:61029 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::checkObjectRange */
/* RECON: missing 33:61038 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::objectHasRange */
/* RECON: missing 33:61134 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass89::getReturnValueAsString */
/* RECON: missing 33:61231 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::getObjectRange */
/* RECON: missing 33:61355 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::getObjectRangeAsString */
/* RECON: missing 33:61568 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:61600 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::getReturnValueAsString */
/* RECON: missing 33:61674 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::getReturnValueAsString */
/* RECON: missing 33:61697 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::getObjectRangeAsString */
/* RECON: missing 33:61734 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::executeObjectMethod */
/* RECON: missing 33:61751 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::objectHasRange */
/* RECON: missing 33:61756 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::getObjectRange */
/* RECON: missing 33:61769 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass151::executeObjectMethod */
/* RECON: missing 33:61815 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::~ConsoleClass208 */
/* RECON: missing 33:61820 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::getReturnValueAsString */
/* RECON: missing 33:61834 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::executeObjectMethod */
/* RECON: missing 33:61904 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass174::isObjectActive */
/* RECON: missing 33:61987 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::getReturnValueAsString */
/* RECON: missing 33:62018 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::setArgFromString */
/* RECON: missing 33:62046 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:62094 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:62116 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::objectHasRange */
/* RECON: missing 33:62135 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::~ConsoleClass209 */
/* RECON: missing 33:62140 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:62186 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::executeObjectMethod */
/* RECON: missing 33:62211 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::checkObjectRange */
/* RECON: missing 33:62218 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass150::setArgFromString */
/* RECON: missing 33:62264 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::setArgFromString */
/* RECON: missing 33:62305 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass86::getReturnValueAsString */
/* RECON: missing 33:62348 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::setArgFromString */
/* RECON: missing 33:62430 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::executeObjectMethod */
/* RECON: missing 33:62569 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::getReturnValueAsString */
/* RECON: missing 33:62590 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::~ConsoleClass164 */
/* RECON: missing 33:62618 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::setArgFromString */
/* RECON: missing 33:62619 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::~ConsoleClass57 */
/* RECON: missing 33:62636 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::~ConsoleClass121 */
/* RECON: missing 33:62692 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::checkObjectRange */
/* RECON: missing 33:62731 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::getObjectRangeAsString */
/* RECON: missing 33:62734 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::getObjectRange */
/* RECON: missing 33:62757 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::~ConsoleClass87 */
/* RECON: missing 33:62758 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::executeObjectMethod */
/* RECON: missing 33:62760 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::~ConsoleClass63 */
/* RECON: missing 33:62845 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::checkObjectRange */
/* RECON: missing 33:62887 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::checkObjectRange */
/* RECON: missing 33:62891 dice::hfe::world::ClassFactory */
/* RECON: missing 33:62906 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::~ConsoleClass80 */
/* RECON: missing 33:62914 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::getObjectRangeAsString */
/* RECON: missing 33:62971 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::isObjectActive */
/* RECON: missing 33:63199 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::~ConsoleClass76 */
/* RECON: missing 33:63236 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::isObjectActive */
/* RECON: missing 33:63281 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::checkObjectRange */
/* RECON: missing 33:63313 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass142::getObjectRange */
/* RECON: missing 33:63365 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass95::~ConsoleClass95 */
/* RECON: missing 33:63391 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass164::objectHasRange */
/* RECON: missing 33:63392 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::checkObjectRange */
/* RECON: missing 33:63516 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass98::getReturnValueAsString */
/* RECON: missing 33:63559 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::checkObjectRange */
/* RECON: missing 33:63560 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::checkObjectRange */
/* RECON: missing 33:63568 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::checkObjectRange */
/* RECON: missing 33:63610 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass194::setArgFromString */
/* RECON: missing 33:63620 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:63630 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::executeObjectMethod */
/* RECON: missing 33:63722 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::isObjectActive */
/* RECON: missing 33:63748 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::checkObjectRange */
/* RECON: missing 33:63919 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::~ConsoleClass100 */
/* RECON: missing 33:63954 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::getObjectRange */
/* RECON: missing 33:63974 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass203::~ConsoleClass203 */
/* RECON: missing 33:63986 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::objectHasRange */
/* RECON: missing 33:64010 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:64019 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::getObjectRange */
/* RECON: missing 33:64049 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::getReturnValueAsString */
/* RECON: missing 33:64212 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::getReturnValueAsString */
/* RECON: missing 33:64274 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::setArgFromString */
/* RECON: missing 33:64336 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::executeObjectMethod */
/* RECON: missing 33:64472 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass207::~ConsoleClass207 */
/* RECON: missing 33:64499 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass160::getObjectRange */
/* RECON: missing 33:64563 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::objectHasRange */
/* RECON: missing 33:64599 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::executeObjectMethod */
/* RECON: missing 33:64651 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::~ConsoleClass162 */
/* RECON: missing 33:64727 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::getObjectRange */
/* RECON: missing 33:64801 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::getObjectRange */
/* RECON: missing 33:64827 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::checkObjectRange */
/* RECON: missing 33:64839 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::objectHasRange */
/* RECON: missing 33:64856 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::executeObjectMethod */
/* RECON: missing 33:64886 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass152::isObjectActive */
/* RECON: missing 33:64921 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass209::isObjectActive */
/* RECON: missing 33:64987 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass65::getReturnValueAsString */
/* RECON: missing 33:65102 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass205::~ConsoleClass205 */
/* RECON: missing 33:65112 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::objectHasRange */
/* RECON: missing 33:65114 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::getReturnValueAsString */
/* RECON: missing 33:65142 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::checkObjectRange */
/* RECON: missing 33:65167 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::getReturnValueAsString */
/* RECON: missing 33:65286 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::~ConsoleClass99 */
/* RECON: missing 33:65321 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:65348 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass175::checkObjectRange */
/* RECON: missing 33:65420 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::objectHasRange */
/* RECON: missing 33:65423 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass67::objectHasRange */
/* RECON: missing 33:65477 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::checkObjectRange */
/* RECON: missing 33:65512 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::getReturnValueAsString */
/* RECON: missing 33:65539 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::setArgFromString */
/* RECON: missing 33:65590 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass83::setArgFromString */
/* RECON: missing 33:65798 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::isObjectActive */
/* RECON: missing 33:65951 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::getObjectRange */
/* RECON: missing 33:66041 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::isObjectActive */
/* RECON: missing 33:66071 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass66::objectHasRange */
/* RECON: missing 33:66112 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::setArgFromString */
/* RECON: missing 33:66116 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::~ConsoleClass172 */
/* RECON: missing 33:66132 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::executeObjectMethod */
/* RECON: missing 33:66176 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass62::~ConsoleClass62 */
/* RECON: missing 33:66209 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass165::executeObjectMethod */
/* RECON: missing 33:66210 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::~ConsoleClass120 */
/* RECON: missing 33:66265 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass163::~ConsoleClass163 */
/* RECON: missing 33:66278 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::getReturnValueAsString */
/* RECON: missing 33:66803 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass68::checkObjectRange */
/* RECON: missing 33:66811 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::getObjectRangeAsString */
/* RECON: missing 33:66847 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::getObjectRangeAsString */
/* RECON: missing 33:66860 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:66899 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass208::checkObjectRange */
/* RECON: missing 33:66901 dice::hfe::world::GameLogicObjTemplVehicleModule::addRef */
/* RECON: missing 33:66926 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass96::isObjectActive */
/* RECON: missing 33:66931 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass198::objectHasRange */
/* RECON: missing 33:66979 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::checkObjectRange */
/* RECON: missing 33:67009 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::setArgFromString */
/* RECON: missing 33:67036 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:67042 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::objectHasRange */
/* RECON: missing 33:67131 dice::hfe::world::ClassFactory */
/* RECON: missing 33:67132 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass108::getReturnValueAsString */
/* RECON: missing 33:67140 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:67210 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:67244 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::getObjectRange */
/* RECON: missing 33:67308 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::getObjectRangeAsString */
/* RECON: missing 33:67357 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass61::getObjectRangeAsString */
/* RECON: missing 33:67360 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::checkObjectRange */
/* RECON: missing 33:67422 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::isObjectActive */
/* RECON: missing 33:67423 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass191::isObjectActive */
/* RECON: missing 33:67457 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass88::setArgFromString */
/* RECON: missing 33:67486 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::getReturnValueAsString */
/* RECON: missing 33:67498 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::executeObjectMethod */
/* RECON: missing 33:67550 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::isObjectActive */
/* RECON: missing 33:67582 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::getReturnValueAsString */
/* RECON: missing 33:67585 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:67588 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass84::getReturnValueAsString */
/* RECON: missing 33:67602 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::getObjectRangeAsString */
/* RECON: missing 33:67603 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass193::getObjectRangeAsString */
/* RECON: missing 33:67624 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass107::getReturnValueAsString */
/* RECON: missing 33:67673 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass109::objectHasRange */
/* RECON: missing 33:67697 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass91::checkObjectRange */
/* RECON: missing 33:67766 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass59::getReturnValueAsString */
/* RECON: missing 33:67791 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::setArgFromString */
/* RECON: missing 33:67804 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::~ConsoleClass106 */
/* RECON: missing 33:67833 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::getObjectRange */
/* RECON: missing 33:67852 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::objectHasRange */
/* RECON: missing 33:67870 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass90::checkObjectRange */
/* RECON: missing 33:67939 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass94::executeObjectMethod */
/* RECON: missing 33:67975 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass162::checkObjectRange */
/* RECON: missing 33:68046 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass106::getObjectRange */
/* RECON: missing 33:68093 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass149::getObjectRange */
/* RECON: missing 33:68135 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::~ConsoleClass116 */
/* RECON: missing 33:68206 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass140::getReturnValueAsString */
/* RECON: missing 33:68230 dice::hfe::world::ClassFactory */
/* RECON: missing 33:68311 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::objectHasRange */
/* RECON: missing 33:68379 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass87::getObjectRange */
/* RECON: missing 33:68385 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass99::getReturnValueAsString */

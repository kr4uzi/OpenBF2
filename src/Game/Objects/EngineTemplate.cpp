/* RECON: partial 33:2685 */ #line 1 "Game/Objects/EngineTemplate.cpp"
 
#include <iostream>
#include "EngineTemplate.h"
#include "../../Physics/EngineArithmetic.h"
#include "../../IO/Stream/IStream.h"
#include <sstream>

#include <cmath>
#include "Game/Engine.h"                           
#include "Game/CarEngine.h"

#include "../../Core/Ids.h"
#include "../../Sound/SoundObjectTemplate.h"

namespace dice {
namespace hfe {


namespace world {

 
std::ostream& operator<<(std::ostream& stream, EngineType type)
/* RECON: different 33:23611 */ {
    char buffer[336];
    (void)buffer;
    switch (static_cast<int>(type))
    {
    case 1: stream << "c_ETPlane"; break;
    case 2: stream << "c_ETCar"; break;
    case 6: stream << "c_ETTank"; break;
    case 9: stream << "c_ETShip"; break;
    case 17: stream << "c_ETRocket"; break;
    case 25: stream << "c_ETTorpedo"; break;
    case 33: stream << "c_ETHelicopter"; break;
    case 66: stream << "c_ETNewCar"; break;
    case 70: stream << "c_ETNewTank"; break;
    case 194: stream << "c_ETNewCar2"; break;
    }
    return stream;
}

bool EngineTemplate::m_alwaysPlaySound = false;

 
 
EngineTemplate::EngineTemplate()
/* RECON: different 33:25606 33:50125 */ {
    m_refCount = 1;

     
    for (int i = 0; i < 4; ++i) { m_distributionA.m_authored[i] = 0; m_distributionB.m_authored[i] = 0; }
     
     
    m_distributionA.m_field00 = 0x3F800000;
    m_distributionB.m_field00 = 0x3F800000;
    m_distributionA.m_samples[0] = 1.0f;          
    for (int i = 1; i < 102; ++i) m_distributionA.m_samples[i] = m_distributionA.m_samples[0];
    m_distributionB.m_samples[0] = 1.0f;          
    for (int i = 1; i < 102; ++i) m_distributionB.m_samples[i] = m_distributionB.m_samples[0];

     
    m_numberOfGears = 1;  
    m_differential = 10.0f;                       
    m_torque = 60.0f;                             
    m_gearUp = 0.7f;                              
    m_gearDown = 0.3f;                            
    m_gearChangeTime = 1.0f;                      
     
    m_noPropellerEffectAtSpeed = 100.0f;          
    m_heatIncrement = -1.0f;                      
    m_coolingFactor = 0.0f;                       
    m_heatBarType = 4;                            
    m_inverseHeatBar = false;                     
    m_attackSpeed = 0.0f;                         
    m_decreaseAngleToZero = false;                
    m_spinWhenNoEngineInAir = 0.0f;               
    m_constantRpm = false;                        
    m_horizontalDampAngle = -1.0f;                
    m_horizontalDampAngleFactor = 1.0f;            
    m_dampHorizontalVel = 0.0f;                   
    m_dampHorizontalVelFactor = 0.0f;             
    m_decreaseAngleToZeroVerticalVel = 0.0f;       
    m_decreaseAngleToZeroSpeed = 0.0f;             
    m_airFlowAffect = 0.0f;                       
    m_noEffectAtPerpSpeed = 10000.0f;             
    m_trackTurnLowAmplitude = 2.0f;               
    m_trackTurnLowOffset = -1.5f;                 
    m_trackTurnHighAmplitude = 1.3f;              
    m_trackTurnHighOffset = 0.45f;                
    m_trackTurnAcceleration = 120.0f;             
    m_trackTurnSpeed = 1.5f;                      
    m_sprintGear1Dampen = 1.0f;                   
    m_sprintGear2Dampen = 1.2f;                   
    m_sprintGear3Dampen = 1.5f;                   
    m_sprintGear4Dampen = 2.0f;                   
    m_sprintGear5Dampen = 4.0f;                   
    m_dampenSprintRotationalForceInAirMod = 1.0f; 
    m_newCar2MinRpm = 1000.0f;                    
    m_newCar2MaxRpm = 4000.0f;                    
    m_newCar2UseClutchedTorque = false;               
     
     
#if !DEDICATED || defined(_WIN32)
    m_newCar2WheelInertia = 12.251251220703125f;
#else
    m_newCar2WheelInertia = 12.25125026702880859375f;
#endif
    m_newCar2EngineFeedbackMod = 0.2f;            
    m_newCar2BrakeTorque = 2000.0f;               
    m_newCar2EngineBrakeTorque = 0.0f;            
    m_newCar2FrictionTorque = 100.0f;             
    m_newCar2FrictionMod = 1.0f;                  
    m_newCar2SlopeTorqueMod = 1.0f;               
    m_newCar2WheelLongFrictionMod = 1.0f;         
    m_newCar2WheelLongDriveFrictionMod = 1.5f;    
    m_newCar2WheelLongPeakAt = 0.1f;              
    m_newCar2WheelLongMinDynamicFriction = 0.7f;  
    m_newCar2WheelLongScale = 0.1f;               
    m_newCar2WheelLatFrictionMod = 2.0f;          
    m_newCar2WheelLatDriveFrictionMod = 0.5f;     
    m_newCar2WheelLatPeakAt = 0.1f;               
    m_newCar2WheelLatMinDynamicFriction = 0.7f;   
    m_newCar2WheelLatScale = 0.1f;                
    m_engineType = 0;                             
    m_propRotAxis = 2;                            
    m_accumulate = false;                         
    m_pureRotational = false;                     
    m_horizontalSpeedMagnifier = 1.0f;            
    m_maxAngleOfAttack = 20.0f;                   
    m_defaultAngleOfAttack = 0.0f;                
    m_remoteEngineInput = io::PINone;             
    m_canReverse = true;                          

     

     
    m_physicsFlags = static_cast<unsigned char>(m_physicsFlags | 2);

    m_distributionA.setKey(0, 0.7f);   m_distributionA.generateDistribution();
    m_distributionA.setKey(10, 0.8f);  m_distributionA.generateDistribution();
    m_distributionA.setKey(30, 0.9f);  m_distributionA.generateDistribution();
    m_distributionA.setKey(60, 1.0f);  m_distributionA.generateDistribution();
    m_distributionA.setKey(85, 0.85f); m_distributionA.generateDistribution();
    m_distributionA.setKey(100, 0.7f); m_distributionA.generateDistribution();
    m_distributionB.setKey(20, 3.5f);  m_distributionB.generateDistribution();
    m_distributionB.setKey(40, 2.2f);  m_distributionB.generateDistribution();
    m_distributionB.setKey(60, 1.5f);  m_distributionB.generateDistribution();
    m_distributionB.setKey(80, 1.1f);  m_distributionB.generateDistribution();
    m_distributionB.setKey(100, 0.94f);m_distributionB.generateDistribution();
}

 
EngineTemplate::~EngineTemplate()
{
}

 
void EngineTemplate::templateInitialize()
{
    RotationalBundleTemplate::templateInitialize();
    EngineBase::initSoundTemplates(this);
}
void EngineTemplate::setName(const std::string& name)
{
    ObjectTemplate::setName(name);
}

IObject* EngineTemplate::createObject() const
{
    if (m_engineType & 0x40)
        return new CarEngine(this);
    return new Engine(this);
}

 
void EngineTemplate::setGearRatios(float a, float b, float c, float d, float e)
{
    m_distributionB.setKey(20, a);
    m_distributionB.generateDistribution();
    m_distributionB.setKey(40, b);
    m_distributionB.generateDistribution();
    m_distributionB.setKey(60, c);
    m_distributionB.generateDistribution();
    m_distributionB.setKey(80, d);
    m_distributionB.generateDistribution();
    m_distributionB.setKey(100, e);
    m_distributionB.generateDistribution();
}

void EngineTemplate::setEngineType(int v)                
{
     
     
    char buffer[336];
    (void)buffer;
    if (static_cast<unsigned int>(v) <= 0xC3u)
        m_engineType = v;
}

 
 
int  EngineTemplate::getEngineType() const              { return m_engineType; }

 
void EngineTemplate::addRef()  { ++m_refCount; }

 
int  EngineTemplate::getRef()  { return m_refCount; }

 
int EngineTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}
void* EngineTemplate::queryInterface(unsigned int iid) const
{
     
    if (iid == IID_IBase)
        return const_cast<EngineTemplate*>(this);
    if (iid == IID_IObjectTemplate)
        return const_cast<EngineTemplate*>(this);
    if (iid == IID_IBundleTemplate)
        return static_cast<IBundleTemplate*>(const_cast<EngineTemplate*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<EngineTemplate*>(this));
    return (iid == 0x8C230) ? static_cast<IEngineTemplate*>(const_cast<EngineTemplate*>(this)) : 0;
}
 
unsigned int EngineTemplate::getClassID() const { return CID_EngineTemplate; }
void* EngineTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_EngineTemplate)
        return this;
    return RotationalBundleTemplate::queryImplementation(classId);
}
 
void EngineTemplate::setPropRotAxis(int v)              { m_propRotAxis = v; }
int  EngineTemplate::getPropRotAxis() const             { return m_propRotAxis; }
 
void EngineTemplate::setMaxAngleOfAttack(float v)       { m_maxAngleOfAttack = v; }
float EngineTemplate::getMaxAngleOfAttack() const       { return m_maxAngleOfAttack; }
void EngineTemplate::setDefaultAngleOfAttack(float v)   { m_defaultAngleOfAttack = v; }
float EngineTemplate::getDefaultAngleOfAttack() const   { return m_defaultAngleOfAttack; }
void EngineTemplate::setAccumulate(float v)             { m_accumulate = (v != 0.0f); }
float EngineTemplate::getAccumulate() const             { return m_accumulate; }
 
void EngineTemplate::setPureRotational(bool v)          { m_pureRotational = v; }
bool EngineTemplate::getPureRotational() const          { return m_pureRotational; }

 
void EngineTemplate::setHorizontalSpeedMagnifier(float v){ m_horizontalSpeedMagnifier = v; }

 
 
 
 
float EngineTemplate::getHorizontalSpeedMagnifier() const{ return m_horizontalSpeedMagnifier; }

 
float EngineTemplate::getGearRatio(int gear) const
/* RECON: different 33:32170 */ {
#if DEDICATED && !defined(_MSC_VER)
    return engine_arithmetic::gearCurve(gear,m_numberOfGears,m_distributionB.m_samples);
#else
    
    const int n = m_numberOfGears;                                         
    int g = 0;
    if (gear >= 0)
        g = gear > n ? n : gear;
     
     
#if !DEDICATED || defined(_WIN32)
    float f = (((float)((((g))/((n))))));
#else
    float f = ((static_cast<float>(g))/(static_cast<float>(n)));
#endif
    if (f > (1.0f))
        f = 1.0f;
    f = ((f)*(100.0f));
#if !DEDICATED || defined(_WIN32)
    const int index = ((int)(f));
#else
    const int index = ((int)((((float)(f)))));
#endif
    const float frac = ((f)-((index)));
    return ((((((1.0f)-(frac)))*(m_distributionB.m_samples[index])))+(((frac)*(m_distributionB.m_samples[index + 1]))));
#endif
}

float EngineTemplate::getTorque(float rpm) const
/* RECON: different 33:12111 */ {
#if DEDICATED && !defined(_MSC_VER)
    return engine_arithmetic::torqueCurve(rpm,m_distributionA.m_samples,m_torque);
#else
    
    float f = std::fabs(rpm);
     
    if (!(f < 1.0f))
        f = 1.0f;
    const float axis = ((f)*(100.0f));
#if !DEDICATED || defined(_WIN32)
    const int index = ((int)(axis));
#else
    const int index = ((int)((((float)(axis)))));
#endif
    const float frac = ((axis)-((index)));
    return ((((((((1.0f)-(frac)))*(m_distributionA.m_samples[index])))+(((frac)*(m_distributionA.m_samples[index + 1])))))*(m_torque));
#endif
}

 
static int stub_29(int*) /* RECON: stub 33:20888 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_29(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_29(a); } return x+y+z; }  
bool EngineTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream out;
    if (!RotationalBundleTemplate::makeScript(stream)) return false;
    out << "ObjectTemplate.setEngineType " << static_cast<EngineType>(m_engineType) << std::endl;
    out << "ObjectTemplate.setTorque " << m_torque << std::endl;
    out << "ObjectTemplate.setDifferential " << m_differential << std::endl;
    if (m_numberOfGears != 1) out << "ObjectTemplate.setNumberOfGears " << m_numberOfGears << std::endl;
    if (m_gearUp != 0.3f) out << "ObjectTemplate.setGearUp " << m_gearUp << std::endl;
    if (m_gearDown != 0.7f) out << "ObjectTemplate.setGearDown " << m_gearDown << std::endl;
    if (m_gearChangeTime != 1.0f) out << "ObjectTemplate.setGearChangeTime " << m_gearChangeTime << std::endl;
    if (m_distributionB.m_samples[20] != 3.5f || m_distributionB.m_samples[40] != 2.2f ||
        m_distributionB.m_samples[60] != 1.5f || m_distributionB.m_samples[80] != 1.1f ||
        m_distributionB.m_samples[100] != 0.94f)
        out << "ObjectTemplate.setGearRatios " << m_distributionB.m_samples[20] << " "
            << m_distributionB.m_samples[40] << " " << m_distributionB.m_samples[60] << " "
            << m_distributionB.m_samples[80] << " " << m_distributionB.m_samples[100] << " " << std::endl;
    if (m_noPropellerEffectAtSpeed != 100.0f)
    {
        out << "ObjectTemplate.noPropellerEffectAtSpeed " << m_noPropellerEffectAtSpeed << std::endl;
        if (m_noPropellerEffectAtSpeed != 100.0f) out << "ObjectTemplate.noPropellerEffectAtSpeed " << m_noPropellerEffectAtSpeed << std::endl;
    }
    if (m_propRotAxis != 2) out << "ObjectTemplate.propRotAxis " << m_propRotAxis << std::endl;
    if (m_horizontalSpeedMagnifier != 1.0f) out << "ObjectTemplate.horizontalSpeedMagnifier " << m_horizontalSpeedMagnifier << std::endl;
    if (m_horizontalDampAngle != -1.0f) out << "ObjectTemplate.horizontalDampAngle " << m_horizontalDampAngle << std::endl;
    if (m_horizontalDampAngleFactor != 1.0f) out << "ObjectTemplate.horizontalDampAngleFactor " << m_horizontalDampAngleFactor << std::endl;
    if (m_defaultAngleOfAttack != 0.0f) out << "ObjectTemplate.defaultAngleOfAttack " << m_defaultAngleOfAttack << std::endl;
    if (m_maxAngleOfAttack != 20.0f) out << "ObjectTemplate.maxAngleOfAttack " << m_maxAngleOfAttack << std::endl;
    if (m_attackSpeed != 0.0f) out << "ObjectTemplate.attackSpeed " << m_attackSpeed << std::endl;
    if (m_accumulate) out << "ObjectTemplate.accumulate " << m_accumulate << std::endl;
    if (m_decreaseAngleToZero) out << "ObjectTemplate.decreaseAngleToZero " << m_decreaseAngleToZero << std::endl;
    if (m_decreaseAngleToZeroVerticalVel != 0.0f) out << "ObjectTemplate.decreaseAngleToZeroVerticalVel " << m_decreaseAngleToZeroVerticalVel << std::endl;
     
     
     
    if (m_remoteEngineInput != io::PINone) out << "ObjectTemplate.remoteEngineInput " << m_remoteEngineInput << std::endl;
    if (m_pureRotational) out << "ObjectTemplate.pureRotational " << m_pureRotational << std::endl;
    if (m_constantRpm) out << "ObjectTemplate.constantRpm " << m_constantRpm << std::endl;
    if (m_heatIncrement != -1.0f)
    {
        out << "ObjectTemplate.HeatIncrement " << m_heatIncrement << std::endl;
        if (m_coolingFactor != 0.0f) out << "ObjectTemplate.CoolingFactor " << m_coolingFactor << std::endl;
        if (m_heatBarType != 4)
        {
            if (m_heatBarType == 5)
                out << "ObjectTemplate.setHeatBarType G" << std::endl;
            else
                out << "ObjectTemplate.setHeatBarType B" << std::endl;
        }
        if (!m_inverseHeatBar) out << "ObjectTemplate.InverseHeatBar 1" << std::endl;
    }
    if (m_spinWhenNoEngineInAir != 0.0f) out << "ObjectTemplate.spinWhenNoEngineInAir " << m_spinWhenNoEngineInAir << std::endl;
    if (m_dampHorizontalVel != 0.0f) out << "ObjectTemplate.dampHorizontalVel " << m_dampHorizontalVel << std::endl;
    if (m_dampHorizontalVelFactor != 0.0f) out << "ObjectTemplate.dampHorizontalVelFactor " << m_dampHorizontalVelFactor << std::endl;
    if (m_airFlowAffect != 0.0f) out << "ObjectTemplate.airFlowAffect " << m_airFlowAffect << std::endl;
    if (m_noEffectAtPerpSpeed != 10000.0f) out << "ObjectTemplate.noEffectAtPerpSpeed " << m_noEffectAtPerpSpeed << std::endl;
    if (!m_canReverse) out << "ObjectTemplate.canReverse 0" << std::endl;
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!(fabsf(m_trackTurnLowAmplitude - 2.0f) <= 1.1920929e-7f)) out << "ObjectTemplate.trackTurnLowAmplitude " << m_trackTurnLowAmplitude << std::endl;
    if (!(fabsf(m_trackTurnLowOffset - -1.5f) <= 1.1920929e-7f)) out << "ObjectTemplate.trackTurnLowOffset " << m_trackTurnLowOffset << std::endl;
    if (!(fabsf(m_trackTurnHighAmplitude - 1.3f) <= 1.1920929e-7f)) out << "ObjectTemplate.trackTurnHighAmplitude " << m_trackTurnHighAmplitude << std::endl;
    if (!(fabsf(m_trackTurnHighOffset - 0.45f) <= 1.1920929e-7f)) out << "ObjectTemplate.trackTurnHighOffset " << m_trackTurnHighOffset << std::endl;
    if (!(fabsf(m_trackTurnAcceleration - 120.0f) <= 1.1920929e-7f)) out << "ObjectTemplate.trackTurnAcceleration " << m_trackTurnAcceleration << std::endl;
    if (!(fabsf(m_trackTurnSpeed - 1.5f) <= 1.1920929e-7f)) out << "ObjectTemplate.trackTurnSpeed " << m_trackTurnSpeed << std::endl;
#else
    if (std::fabs(static_cast<double>(m_trackTurnLowAmplitude) - 2.0f) > 1.1920929e-7f) out << "ObjectTemplate.trackTurnLowAmplitude " << m_trackTurnLowAmplitude << std::endl;
    if (std::fabs(static_cast<double>(m_trackTurnLowOffset) - -1.5f) > 1.1920929e-7f) out << "ObjectTemplate.trackTurnLowOffset " << m_trackTurnLowOffset << std::endl;
    if (std::fabs(static_cast<double>(m_trackTurnHighAmplitude) - 1.3f) > 1.1920929e-7f) out << "ObjectTemplate.trackTurnHighAmplitude " << m_trackTurnHighAmplitude << std::endl;
    if (std::fabs(static_cast<double>(m_trackTurnHighOffset) - 0.45f) > 1.1920929e-7f) out << "ObjectTemplate.trackTurnHighOffset " << m_trackTurnHighOffset << std::endl;
    if (std::fabs(static_cast<double>(m_trackTurnAcceleration) - 120.0f) > 1.1920929e-7f) out << "ObjectTemplate.trackTurnAcceleration " << m_trackTurnAcceleration << std::endl;
    if (std::fabs(static_cast<double>(m_trackTurnSpeed) - 1.5f) > 1.1920929e-7f) out << "ObjectTemplate.trackTurnSpeed " << m_trackTurnSpeed << std::endl;
#endif
    if ((m_engineType & 0xC2) == 0xC2)
    {
        out << "ObjectTemplate.newCar2." << "minRpm " << m_newCar2MinRpm << std::endl;
        out << "ObjectTemplate.newCar2." << "maxRpm " << m_newCar2MaxRpm << std::endl;
        out << "ObjectTemplate.newCar2." << "useClutchedTorque " << m_newCar2UseClutchedTorque << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelInertia " << m_newCar2WheelInertia << std::endl;
        out << "ObjectTemplate.newCar2." << "engineFeedbackMod " << m_newCar2EngineFeedbackMod << std::endl;
        out << "ObjectTemplate.newCar2." << "brakeTorque " << m_newCar2BrakeTorque << std::endl;
        out << "ObjectTemplate.newCar2." << "engineBrakeTorque " << m_newCar2EngineBrakeTorque << std::endl;
        out << "ObjectTemplate.newCar2." << "frictionTorque " << m_newCar2FrictionTorque << std::endl;
        out << "ObjectTemplate.newCar2." << "frictionMod " << m_newCar2FrictionMod << std::endl;
        out << "ObjectTemplate.newCar2." << "slopeTorqueMod " << m_newCar2SlopeTorqueMod << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLongFrictionMod " << m_newCar2WheelLongFrictionMod << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLongDriveFrictionMod " << m_newCar2WheelLongDriveFrictionMod << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLongPeakAt " << m_newCar2WheelLongPeakAt << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLongMinDynamicFriction " << m_newCar2WheelLongMinDynamicFriction << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLongScale " << m_newCar2WheelLongScale << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLatFrictionMod " << m_newCar2WheelLatFrictionMod << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLatDriveFrictionMod " << m_newCar2WheelLatDriveFrictionMod << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLatPeakAt " << m_newCar2WheelLatPeakAt << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLatMinDynamicFriction " << m_newCar2WheelLatMinDynamicFriction << std::endl;
        out << "ObjectTemplate.newCar2." << "wheelLatScale " << m_newCar2WheelLatScale << std::endl;
    }
     
    m_engineSound.serialize(out);
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
}  

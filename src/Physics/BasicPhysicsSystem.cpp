/* RECON: partial 33:3350 */ #line 1 "Physics/BasicPhysicsSystem.cpp"
 
 

#include "BasicPhysicsSystem.h"

#include "../Core/Ids.h"              
#include "../Core/ConsoleObjectMacro.h"    
 
#include "PhysicsNodeManager.h"

namespace dice {
namespace hfe {
namespace world {

 
extern PhysicsNodeManager* physicsNodeManager;

 
BasicPhysicsSystem::BasicPhysicsSystem()
    : m_refCount(1)                      
    , m_gravity(-14.73f)                 
    , m_airDensityZeroAtHeight(1000.0f)  
/* RECON: different 33:21972 33:61949 */ {
     
    m_wind.x = 0.0f;  m_wind.y = 0.0f;  m_wind.z = 0.0f;                     
    m_reportedWind.x = 0.0f; m_reportedWind.y = 0.0f; m_reportedWind.z = 0.0f;
                                                                             
    m_unusedVec3.x = 0.0f; m_unusedVec3.y = 0.0f; m_unusedVec3.z = 0.0f;     
}

 
BasicPhysicsSystem::~BasicPhysicsSystem()
/* RECON: different 33:32079 33:52083 33:55429 */ {
}

 
void BasicPhysicsSystem::addRef()
{
    ++m_refCount;
}

int BasicPhysicsSystem::getRef()
{
    return m_refCount;
}

int BasicPhysicsSystem::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;                                 
    return remaining;
}

 
void* BasicPhysicsSystem::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<BasicPhysicsSystem*>(this);
    if (iid == IID_IPhysicsSystem)
        return const_cast<BasicPhysicsSystem*>(this);
    return 0;
}

 
void BasicPhysicsSystem::update(float  )
{
}

 
void BasicPhysicsSystem::setGravity(float gravity)
{
    m_gravity = gravity;
}

float BasicPhysicsSystem::getGravity()
{
    return m_gravity;                                
}

 
 
void BasicPhysicsSystem::setWind(Vec3 wind)
/* RECON: different 33:51721 */ {
    m_wind = wind;                                   
}

Vec3 BasicPhysicsSystem::getWind()
/* RECON: different 33:58885 */ {
    return m_reportedWind;                           
}

 
void BasicPhysicsSystem::setAirDensityZeroAtHeight(float height)
{
    m_airDensityZeroAtHeight = height;
}

float BasicPhysicsSystem::getAirDensityZeroAtHeight()
{
    return m_airDensityZeroAtHeight;                 
}

 
 
std::string BasicPhysicsSystem::listProperties()
/* RECON: unverified 33:25615 */ {
    return physicsNodeManager->listProperties();     
}

 
 
namespace {
const char* const kPhysicsConsoleTag = "world.physics";
}
BF2_CONSOLE_OBJECT("physics", 2, 0)
BF2_CONSOLE_PROPERTY(gravity, float, static_cast<IPhysicsSystem*>(basicPhysicsSystem),
                     setGravity, getGravity, kPhysicsConsoleTag)

 
 
BF2_CONSOLE_PROPERTY(wind, Vec3, static_cast<IPhysicsSystem*>(basicPhysicsSystem),
                     setWind, getWind, kPhysicsConsoleTag)

 
 
BF2_CONSOLE_PROPERTY(airDensityZeroAtHeight, float, static_cast<IPhysicsSystem*>(basicPhysicsSystem),
                     setAirDensityZeroAtHeight, getAirDensityZeroAtHeight, kPhysicsConsoleTag)

namespace /* RECON: unverified */ {
std::string consoleListPhysicsProperties()
{ return static_cast<IPhysicsSystem*>(basicPhysicsSystem)->listProperties(); }
}
 
BF2_CONSOLE_METHOD_0_RET_ACTIVE(listProperties, consoleListPhysicsProperties, std::string,
                                basicPhysicsSystem != 0, kPhysicsConsoleTag)

ConsoleObjectList& physicsConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kPhysicsConsoleTag);
}

}  
}  
}  

 
 

 
BF2_CONSOLE_OBJECT("collisionManager", 2, 0)

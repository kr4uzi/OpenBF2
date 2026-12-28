/* RECON: partial 33:3058 */ #line 1 "Scene/Object/WindManager.cpp"
 
 
 
 
#include <iostream>
#include "WindManager.h"

#include "../../Core/Ids.h"      

#include <cmath>
#include <limits>                

namespace dice {
namespace hfe {
namespace world {

 

 
WindManager::WindManager()
    : m_refCount(1)
    , m_windAffectors()                  
    , m_unknown14()                      
    , m_affectorsInRange()               
    , m_globalWindSpeed(0.0f)            
    , m_globalWindDirection(0.0f, 0.0f, 1.0f)
    , m_globalWind(0.0f, 0.0f, 0.0f)
/* RECON: different 33:32562 33:41459 */ {
}

 
WindManager::~WindManager()
{
}

 

 
 
void WindManager::addRef()
{
    ++m_refCount;
}

 
int WindManager::getRef()
{
    return m_refCount;
}

 

 
 
int WindManager::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;  

    if (remaining == 0)
        delete this;                     

    return remaining;                    
}

 
 
void* WindManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<WindManager*>(this);

    if (iid == IID_IWindManager)                                 
        return const_cast<WindManager*>(this);

    return 0;
}

 

 

 
 
 
 
const std::set<IWindAffector*>& WindManager::getAllWindAffectors() const
{
    return m_windAffectors;
}

 

 
 
 
 
 

 
void WindManager::addWindAffector(IWindAffector* affector)
{
    m_windAffectors.insert(affector);    
}

 

 
 
void WindManager::removeWindAffector(IWindAffector* affector)
{
    m_windAffectors.erase(affector);     
}

 

 
float WindManager::getGlobalWindSpeed() const
{
    return m_globalWindSpeed;
}

 

 
 
 
void WindManager::setGlobalWindSpeed(float speed)
/* RECON: different 33:51915 */ {
    m_globalWindSpeed = speed;                               

    Vec3& dir = m_globalWindDirection;
    Vec3& wind = m_globalWind;
    wind.x = dir.x * speed;
    wind.y = dir.y * speed;
    wind.z = dir.z * speed;
}

 
const Vec3& WindManager::getGlobalWindDirection() const
{
    return m_globalWindDirection;
}

 

 
 

 
 
 
 
void WindManager::setGlobalWindDirection(const Vec3& direction)
/* RECON: different 33:31072 */ {
    Vec3& dir = m_globalWindDirection;
    dir.x = direction.x;
    dir.y = direction.y;
    dir.z = direction.z;

    Vec3& wind = m_globalWind;
    wind.x = direction.x * m_globalWindSpeed;
    wind.y = direction.y * m_globalWindSpeed;
    wind.z = direction.z * m_globalWindSpeed;
}

 
const Vec3& WindManager::getGlobalWind() const
{
    return m_globalWind;
}

 
float WindManager::getWindSpeed(const Vec3& position) const
{
    Vec3 w = getWind(position);                              

    return static_cast<float>(std::sqrt(w.x * w.x + w.y * w.y + w.z * w.z));
}

 
const Vec3& WindManager::getWindDirection(const Vec3&  ) const
{
    return m_globalWindDirection;
}

 

void WindManager::update(float deltaTime)
{
     
     
    std::set<IWindAffector*>::iterator it = m_windAffectors.begin();
    while (it != m_windAffectors.end())
    {
        std::set<IWindAffector*>::iterator current = it++;
        (*current)->update(deltaTime);
    }
}

const std::set<IWindAffector*>& WindManager::getWindAffectors(
    const Vec3& position, float radius) const
/* RECON: different 33:43923 */ {
    m_affectorsInRange.clear();
    for (std::set<IWindAffector*>::const_iterator it = m_windAffectors.begin();
         it != m_windAffectors.end(); ++it)
    {
        IWindAffector* const affector = *it;
        if (!affector->getIsActive())
            continue;

        const Vec3& centre = affector->getAbsolutePosition();
        const float x = centre.x - position.x;
        const float y = centre.y - position.y;
        const float z = centre.z - position.z;
        const float range = affector->getBoundingRadius() + radius;
        if (range * range > x * x + y * y + z * z)        
            m_affectorsInRange.insert(affector);
    }
    return m_affectorsInRange;
}

Vec3 WindManager::getWind(const Vec3& position) const
/* RECON: different 33:23175 */ {
     
    Vec3 result(
        m_globalWindDirection.x * m_globalWindSpeed,
        m_globalWindDirection.y * m_globalWindSpeed,
        m_globalWindDirection.z * m_globalWindSpeed
    );

    const std::set<IWindAffector*>& affectors = getWindAffectors(position, 0.0f);
    for (std::set<IWindAffector*>::const_iterator it = affectors.begin();
         it != affectors.end(); ++it)
    {
        const Vec3 local = (*it)->getAbsoluteWind(position);
        result.x += local.x;
        result.y += local.y;
        result.z += local.z;
    }
    return result;
}

namespace {

inline Vec3 scaledBy(const Vec3& v, float s)
/* RECON: unverified */ {
    return Vec3(v.x * s, v.y * s, v.z * s);
}

inline void addTo(Vec3& v, const Vec3& other)
/* RECON: unverified */ {
    float x = v.x + other.x;
    float y = v.y + other.y;
    float z = v.z + other.z;
    v.x = x;
    v.y = y;
    v.z = z;
}

}

void WindManager::getWindDirectionAndSpeed(const Vec3& position,
                                           Vec3& direction,
                                           float& speed) const
/* RECON: different 33:43787 */ {
    std::set<IWindAffector*>::const_iterator it;
    const std::set<IWindAffector*>& affectors = getWindAffectors(position, 0.0f);
    if (affectors.empty())
    {
        direction = m_globalWindDirection;
        speed = m_globalWindSpeed;
        return;
    }

    direction.x = 0.0f;
    direction.y = 0.0f;
    direction.z = 0.0f;
    Vec3 localDirection( 0.0f, 0.0f, 0.0f );  
    float localSpeed;                             
    for (it = affectors.begin(); it != affectors.end(); ++it)
    {
        (*it)->getAbsoluteWindDirectionAndSpeed(position, localDirection, localSpeed);
        addTo(direction, scaledBy(localDirection, localSpeed));
    }

    const float localSquared = direction.x * direction.x
                             + direction.y * direction.y
                             + direction.z * direction.z;
    if (std::fabs(localSquared) < std::numeric_limits<float>::epsilon())
    {
        direction = m_globalWindDirection;
        speed = m_globalWindSpeed;
        return;
    }

    addTo(direction, scaledBy(m_globalWindDirection, m_globalWindSpeed));
    const float length = std::sqrt(direction.x * direction.x
                                 + direction.y * direction.y
                                 + direction.z * direction.z);
    speed = length;

     
    direction.x *= length;
    direction.y *= length;
    direction.z *= length;
}

 

 
 
IBase* WindManager::create(unsigned int iid, IBase* outer)
/* RECON: different 33:30768 */ {
    if (outer != 0)
        return 0;

    WindManager* self = new WindManager();               
    outer = static_cast<IBase*>(self->queryInterface(iid));
    if (outer == 0)
        self->release();                                 
    return outer;
}

 
void WindManager::init() {}

}  
}  
}  

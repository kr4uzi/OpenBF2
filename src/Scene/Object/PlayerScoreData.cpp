/* RECON: partial 33:857 */ #line 1 "Scene/Object/PlayerScoreData.cpp"
 

#include "PlayerScoreData.h"

#include <utility>
#include <map>
#include "../../Core/Ids.h"                                    
#include "../../Core/System.h"                                 
#include "../../Game/Objects/IObject.h"                        
#include "../../Game/Objects/Projectiles/GenericProjectile.h"  
#include "../../Game/SingletonServer.h"                        

namespace dice {
namespace hfe {
namespace world {

 
PlayerScoreData::PlayerScoreData()
    : m_score(0)
    , m_field04(0)
    , m_field08(0)
    , m_field0C(0)
    , m_field10(0)
    , m_field14(0)
    , m_field18(0)
    , m_fractionalScore(0.0f)
    , m_rank(-1)                     
    , m_healScoreAmount(0.0f)
    , m_repairScoreAmount(0.0f)
    , m_ammoScoreAmount(0.0f)
     
     
    , m_field54(0)
    , m_field58(0)
    , m_field5C(0)
{
}

 
void PlayerScoreData::reset()
{
    m_score             = 0;               
    m_field04           = 0;               
    m_field0C           = 0;               
    m_field08           = 0;               
    m_field10           = 0;               
    m_field14           = 0;               
    m_field18           = 0;               
    m_healScoreAmount   = 0.0f;            
    m_repairScoreAmount = 0.0f;            
    m_ammoScoreAmount   = 0.0f;            
    m_fractionalScore   = 0.0f;            

    m_destroyedVehicles.clear();           
    m_bulletsFired.clear();                
    m_bulletsGivingDamage.clear();         

     
}

 
 
 
void PlayerScoreData::setRank(unsigned int rank, IPlayer* player)
/* RECON: unverified 33:16064 */ {
    m_rank = static_cast<int>(rank);               

     
    SingletonServer::m_iNametagManager->addTouchItem(player);
}

 
void PlayerScoreData::addVehicleDestroyed(unsigned int id)
{
    std::map<unsigned int, unsigned short>::iterator it = m_destroyedVehicles.find(id);
    if (it == m_destroyedVehicles.end())
        m_destroyedVehicles.insert(std::make_pair(id, 1));
    else
        it->second = static_cast<unsigned short>(it->second + 1);
}

 
 
void PlayerScoreData::addBulletsFired(unsigned int id, int count)
{
    std::map<unsigned int, unsigned short>::iterator it = m_bulletsFired.find(id);
    if (it == m_bulletsFired.end())
    {
        m_bulletsFired.insert(std::make_pair(id, 1));
    }
    else
    {
        it->second = static_cast<unsigned short>(it->second + count);
    }
}

 
 
 
void PlayerScoreData::addBulletsGivingDamage(unsigned int id, int count, IObject* object)
/* RECON: different 33:48945 */ {
    if (object)
    {
        void* const proj = object->queryInterface(IID_IProjectileObject);
        if (proj)
        {
             
             
            GenericProjectile* const gp = static_cast<GenericProjectile*>(
                static_cast<IProjectileObject*>(proj));

            if (!gp->getCountHit())                                   
                return;
            if (gp->getLastCountedHitAtTick())                        
                return;
            gp->setLastCountedHitAtTick(WorldPref::getTickCount());   
        }
    }

    std::map<unsigned int, unsigned short>::iterator it = m_bulletsGivingDamage.find(id);
    if (it == m_bulletsGivingDamage.end())
    {
        m_bulletsGivingDamage.insert(
            std::make_pair(id, static_cast<unsigned short>(1)));
    }
    else
    {
        it->second = static_cast<unsigned short>(it->second + count);
    }
}

 
void PlayerScoreData::setVehicleDestroyed(unsigned int id, unsigned short count)
{
    std::map<unsigned int, unsigned short>::iterator it = m_destroyedVehicles.find(id);
    if (it == m_destroyedVehicles.end())
        m_destroyedVehicles.insert(std::make_pair(id, count));
    else
        it->second = count;
}

 
void PlayerScoreData::setBulletsFired(unsigned int id, unsigned short count)
{
    std::map<unsigned int, unsigned short>::iterator it = m_bulletsFired.find(id);
    if (it == m_bulletsFired.end())
        m_bulletsFired.insert(std::make_pair(id, count));
    else
        it->second = static_cast<unsigned short>(it->second + count);
}

 
void PlayerScoreData::setBulletsGivingDamage(unsigned int id, unsigned short count)
{
    std::map<unsigned int, unsigned short>::iterator it = m_bulletsGivingDamage.find(id);
    if (it == m_bulletsGivingDamage.end())
        m_bulletsGivingDamage.insert(std::make_pair(id, count));
    else
        it->second = static_cast<unsigned short>(it->second + count);
}

 
 
 
 
 
void PlayerScoreData::addToHealScoreAmount(float amount, IObject*  )
{
    m_healScoreAmount += amount;                                          
}

bool PlayerScoreData::receiveHealScore(float limit)
{
    if (limit > m_healScoreAmount)
        return false;
    m_healScoreAmount -= limit;
    return true;
}

 
 
void PlayerScoreData::addFractionalScore(float amount)
/* RECON: different 33:20931 */ {
    m_fractionalScore += amount;
}

bool PlayerScoreData::receiveFractionalScore()
/* RECON: different 33:22614 */ {
    if (m_fractionalScore <= -1.0f || m_fractionalScore >= 1.0f)
    {
        const int whole = static_cast<int>(m_fractionalScore);
        m_score += whole;
        m_fractionalScore -= static_cast<float>(whole);
        return true;
    }
    return false;
}

void PlayerScoreData::addToRepairScoreAmount(float amount, IObject*  )
{
    m_repairScoreAmount += amount;                                        
}

bool PlayerScoreData::receiveRepairScore(float limit)
{
    if (limit > m_repairScoreAmount)
        return false;
    m_repairScoreAmount -= limit;
    return true;
}

void PlayerScoreData::addToAmmoScoreAmount(float amount, IObject*  )
{
    m_ammoScoreAmount += amount;                                          
}

bool PlayerScoreData::receiveAmmoScore(float limit)
{
    if (limit > m_ammoScoreAmount)
        return false;
    m_ammoScoreAmount -= limit;
    return true;
}

}  
}  
}  

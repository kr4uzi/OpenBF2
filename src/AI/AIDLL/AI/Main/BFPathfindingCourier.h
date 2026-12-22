#line 1 "AI/AIDLL/AI/Main/BFPathfindingCourier.h"
 
 
 
 

#ifndef AI_AIDLL_AI_MAIN_BFPATHFINDINGCOURIER_H
#define AI_AIDLL_AI_MAIN_BFPATHFINDINGCOURIER_H

#include <string>
#include <vector>
#include <list>
#include <set>
#include <map>

#include "AIDllTypes.h"

namespace dice {
namespace hfe {
namespace ai {

 
 
class IAIPathfindingCourier
{
public:
    IAIPathfindingCourier();
    virtual ~IAIPathfindingCourier();
     
     
     
     
    virtual int getNumberOfVehicles() const = 0;
    virtual bool isVehicleUsed(unsigned int) const = 0;
    virtual bool isValidPosition(int, int, const Vec3&) const = 0;
    virtual bool isValidPosition(const Vec3&) const = 0;
     
    virtual Vec3 getLastValidSquadleaderPosition(const Vec3&) const = 0;
    virtual int getVehicleNumberFromName(const std::string&) const = 0;
     
     
     
    virtual bool findClosestValidInfantryPolygon(Vec3&, const Vec3&, const Vec3&, unsigned int) const = 0;
};

 
class BFPathfindingCourier : public IAIPathfindingCourier
{
public:
    BFPathfindingCourier();
    virtual ~BFPathfindingCourier();

     
    virtual int getNumberOfVehicles() const;
    virtual bool isVehicleUsed(unsigned int) const;
    virtual bool isValidPosition(int, int, const Vec3&) const;
    virtual bool isValidPosition(const Vec3&) const;
    virtual Vec3 getLastValidSquadleaderPosition(const Vec3&) const;
    virtual int getVehicleNumberFromName(const std::string&) const;
    virtual bool findClosestValidInfantryPolygon(Vec3&, const Vec3&, const Vec3&, unsigned int) const;

};

}  
}  
}  

#endif  

#line 1 "AI/AIDLL/AI/AIKnowledge/BFInformationEnvironment.h"
 
 
 

#ifndef AI_AIDLL_AI_AIKNOWLEDGE_BFINFORMATIONENVIRONMENT_H        
#define AI_AIDLL_AI_AIKNOWLEDGE_BFINFORMATIONENVIRONMENT_H

#include <vector>

#include "../../../../Math/Vec3.h"       

namespace dice {
namespace hfe {

class Frustum;

namespace ai {

class Bot;
class IAIInformationGrid;
class IAIInformationGridPredicate;
class Information;

 
class IAIInformationEnvironment
{
public:
    IAIInformationEnvironment();
    virtual ~IAIInformationEnvironment();

    virtual void getFriendlyUnits(std::vector<unsigned int>&, const Vec3&, Bot*, float) const = 0;
    virtual void getFriendlyAndNeutralUnits(std::vector<unsigned int>&, const Vec3&, Bot*, float) const = 0;
    virtual void getCover(const Bot&, std::vector<unsigned int>&) const = 0;
     
    virtual float getHardware(std::vector<unsigned int>&, const Vec3&, Bot*) const = 0;
    virtual float getHardware(std::vector<unsigned int>&, const Vec3&, float, int, Information*) const = 0;
    virtual void getEnemyObjects(std::vector<unsigned int>&, Bot*, float) const = 0;
    virtual void getObjectsWithinRadius(std::vector<unsigned int>&, float, const Bot&, bool,
                                        IAIInformationGridPredicate*) const = 0;
    virtual void getObjectsWithinRadius(std::vector<unsigned int>&, const Vec3&, float, int, bool,
                                        IAIInformationGridPredicate*) const = 0;
    virtual void getObjectsWithinRadius(std::vector<unsigned int>&, const Vec2&, float, int, bool,
                                        IAIInformationGridPredicate*) const = 0;
    virtual void getObjectsWithinRectangle(std::vector<unsigned int>&, const Vec2&, const Vec2&, int,
                                           bool, IAIInformationGridPredicate*) const = 0;
    virtual void getObjectsWithinFrustum(std::vector<unsigned int>&, const Frustum&, int, bool,
                                         IAIInformationGridPredicate*) const = 0;
    virtual void getAllInformation(std::vector<unsigned int>&, int, bool,
                                   IAIInformationGridPredicate*) const = 0;
     
     
    virtual void getAllInformation(std::vector<unsigned int>&, int, bool,
                                   IAIInformationGridPredicate*, IAIInformationGridPredicate*) = 0;
};

class IAIInformationEnvironmentModifiers
{
public:
    IAIInformationEnvironmentModifiers();
    virtual ~IAIInformationEnvironmentModifiers();

    virtual void addInfo(int, bool, unsigned int) = 0;
    virtual void addAndUpdatePosition(int, bool, unsigned int) = 0;
    virtual void updatePosition(int, bool, unsigned int) = 0;
    virtual void removeInfo(int, bool, unsigned int) = 0;
    virtual void safeRemoveInfo(int, bool, unsigned int) = 0;
    virtual void destroyRemoveInfo(int, bool, unsigned int) = 0;
};

 
 
class BFInformationEnvironment : public IAIInformationEnvironment,
                                 public IAIInformationEnvironmentModifiers
{
public:
    BFInformationEnvironment();                   
    virtual ~BFInformationEnvironment();          

     
    virtual void getFriendlyUnits(std::vector<unsigned int>&, const Vec3&, Bot*, float) const;
    virtual void getFriendlyAndNeutralUnits(std::vector<unsigned int>&, const Vec3&, Bot*, float) const;
    virtual void getCover(const Bot&, std::vector<unsigned int>&) const;
    virtual float getHardware(std::vector<unsigned int>&, const Vec3&, Bot*) const;
    virtual float getHardware(std::vector<unsigned int>&, const Vec3&, float, int, Information*) const;
    virtual void getEnemyObjects(std::vector<unsigned int>&, Bot*, float) const;
    virtual void getObjectsWithinRadius(std::vector<unsigned int>&, float, const Bot&, bool,
                                        IAIInformationGridPredicate*) const;
    virtual void getObjectsWithinRadius(std::vector<unsigned int>&, const Vec3&, float, int, bool,
                                        IAIInformationGridPredicate*) const;
    virtual void getObjectsWithinRadius(std::vector<unsigned int>&, const Vec2&, float, int, bool,
                                        IAIInformationGridPredicate*) const;
    virtual void getObjectsWithinRectangle(std::vector<unsigned int>&, const Vec2&, const Vec2&, int,
                                           bool, IAIInformationGridPredicate*) const;
    virtual void getObjectsWithinFrustum(std::vector<unsigned int>&, const Frustum&, int, bool,
                                         IAIInformationGridPredicate*) const;
    virtual void getAllInformation(std::vector<unsigned int>&, int, bool,
                                   IAIInformationGridPredicate*) const;

     
    virtual void getAllInformation(std::vector<unsigned int>&, int, bool, IAIInformationGridPredicate*,
                                   IAIInformationGridPredicate*);

     
    virtual void addInfo(int, bool, unsigned int);
    virtual void addAndUpdatePosition(int, bool, unsigned int);
    virtual void updatePosition(int, bool, unsigned int);
    virtual void removeInfo(int, bool, unsigned int);
    virtual void safeRemoveInfo(int, bool, unsigned int);
    virtual void destroyRemoveInfo(int, bool, unsigned int);

     
     
    IAIInformationGrid* getInformationGrid(int side, bool which) const;

private:
       
       
      std::vector<IAIInformationGrid*> m_gridsA;
      std::vector<IAIInformationGrid*> m_gridsB;
};

}  
}  
}  

#endif  

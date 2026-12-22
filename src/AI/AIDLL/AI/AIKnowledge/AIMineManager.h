#line 1 "AI/AIDLL/AI/AIKnowledge/AIMineManager.h"
 
 

#ifndef AI_AIDLL_AI_MAIN_AIMINEMANAGER_H
#define AI_AIDLL_AI_MAIN_AIMINEMANAGER_H

#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../Main/AIDllTypes.h"

namespace dice {
namespace hfe {
namespace ai {

 
 
class IAIMineManager
{
public:
     
     
    
#ifndef ENUMFWD_MineType
#define ENUMFWD_MineType
enum MineType {};
#endif


    IAIMineManager();
    virtual ~IAIMineManager();

    virtual void init(MineType, unsigned int) = 0;
    virtual void reset() = 0;
    virtual void update() = 0;
     
    virtual void mineRemoved(unsigned int) = 0;
    virtual void minePlaced(MineType, unsigned int, const Mat4&, float) = 0;
    virtual const std::set<unsigned int>& getMinedPolygons(MineType, unsigned int) const = 0;
     
    virtual const Vec3& getPathfindingPositionOfMine(unsigned int, MineType, unsigned int&, unsigned int&) const = 0;
};

 
 
class AIMineManager : public IAIMineManager
{
public:
     
     
    struct PolygonData
    {
        PolygonData();
        PolygonData(const PolygonData&);

          unsigned int m_mines;           
          unsigned int m_otherMines;      
    };

 
    struct MineInfo
    {
        MineInfo();
        MineInfo(const MineInfo& other);

         
        MineInfo(unsigned int, MineType, const Mat4&, float);
         
        MineInfo(unsigned int, MineType, const Mat4&, const Vec3&, const Vec3&);

         
         
          int m_id;                         
          int m_mineType;                   
          unsigned int m_quadTree;          
          unsigned int m_polygon;           
          std::list<unsigned int> m_polygons;   
         
         
          float m_radius;                   
          Mat4 m_transform;                 
         
         
          Vec3 m_corner1;                   
          Vec3 m_corner2;                   
    };

    AIMineManager();
    virtual ~AIMineManager();

     
    virtual void init(MineType, unsigned int);
    virtual void reset();
    virtual void update();
    virtual void mineRemoved(unsigned int);
    virtual void minePlaced(MineType, unsigned int, const Mat4&, float);
    virtual const std::set<unsigned int>& getMinedPolygons(MineType, unsigned int) const;
    virtual const Vec3& getPathfindingPositionOfMine(unsigned int, MineType, unsigned int&, unsigned int&) const;

private:
     
    void mineAtRest(const MineInfo& info);

     
     
    void removeMine(std::map<unsigned int, std::list<MineInfo> >::iterator& entry);
    unsigned int findSeedPolygonForAPMine(MineInfo& info);
    unsigned int findSeedPolygonForATMine(MineInfo& info);
    void addNewMineToPolygon(MineType, unsigned int, unsigned int);
    void addNewOtherMineToPolygon(MineType, unsigned int, unsigned int);
    void removeMineFromPolygon(MineType, unsigned int, unsigned int);
    void removeOtherMineFromPolygon(MineType, unsigned int, unsigned int);

public:

private:
     
     
      double m_nextUpdateTime;

     
      std::vector<std::vector<std::set<unsigned int> > > m_minedPolygons;
      std::vector<std::vector<std::map<unsigned int, PolygonData> > > m_minesInPolygon;    

      std::map<unsigned int, std::list<MineInfo> > m_mines;       
      std::map<unsigned int, MineInfo> m_settlingMines;           

      int  m_int60;               
      char m_gap64[8];            
      Vec3 m_missingMinePosition;  
      bool m_flag84;              
};

}  
}  
}  

#endif  

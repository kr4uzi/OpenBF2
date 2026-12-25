#line 1 "AI/AIDLL/AI/Main/IAIPathfinding.h"
 
 
 

#ifndef AI_AIDLL_AI_MAIN_IAIPATHFINDING_H
#define AI_AIDLL_AI_MAIN_IAIPATHFINDING_H

#include <list>
#include <set>
#include <string>
#include <vector>

#include "AIDllTypes.h"
#include "../../../../Platform/AIExtendedReturn.h"

namespace dice {
namespace hfe {
namespace ai {

 

 
 
template <class A, class B, class C>
struct triple
{
    A first;
    B second;
    C third;
};

 
 
template <class A, class B, class C>
triple<A, B, C> make_triple(const A& first, const B& second, const C& third)
{
    triple<A, B, C> result;
    result.first = first;
    result.second = second;
    result.third = third;
    return result;
}

namespace astar {
 

#include "enumfwd/Status.h"

}  

 
class BotNavigation;
class ClusterNodePath;
class QTPath;

class IAIPathfinding
{
public:
    IAIPathfinding();                     
    virtual ~IAIPathfinding();            

     
    virtual int getTraceMapIndex() const = 0;
    virtual int reset() = 0;
     
    virtual void resetDestroyableMapParts() = 0;
    virtual void lock() = 0;
    virtual void unlock() = 0;
    virtual bool isLocking() const = 0;
    virtual bool isLockComplete() const = 0;
    virtual int localSearch(int, int, unsigned int, unsigned int, const Vec3&, unsigned int, const Vec3&, int, QTPath *) = 0;
    virtual int clusterSearch(int, int, unsigned int, unsigned int, const Vec3&, unsigned int, const Vec3&, int, ClusterNodePath *) = 0;
    virtual bool isValidPosition(int, int, const Vec3&, bool) const = 0;
    virtual bool isValidPosition(int, int, const Vec3&, unsigned int, bool) const = 0;
    virtual bool isValidPosition(int, int, const Vec3&, unsigned int, unsigned int, bool) const = 0;
     
    virtual bool getPolygon(std::vector<const Vec3*>&, int, const Vec3&, int) const = 0;
    virtual bool getPolygon(std::vector<const Vec3*>&, int, const Vec3&, unsigned int&, unsigned int&, int) const = 0;
    virtual bool getPolygon(std::vector<const Vec3*>&, int, unsigned int, unsigned int) const = 0;
     
     
    virtual bool getPolygon(const Vec3&, int, unsigned int&, unsigned int&, int) const = 0;
    virtual bool getPolygon(const Vec3&, int, unsigned int&, unsigned int&, unsigned int, unsigned int, int) const = 0;
    virtual void getPolygonsInRadius(std::list<unsigned int>&, int, unsigned int, unsigned int, const Vec3&, float) const = 0;
    virtual void getPolygonsInTriangle(std::list<unsigned int>&, int, unsigned int, unsigned int, const Vec3&, const Vec3&, const Vec3&) const = 0;
    virtual bool getPolygonFromIsland(const Vec3&, int, unsigned int&, unsigned int, int) const = 0;
    virtual bool getMaterial(const Vec3&, int, int, unsigned char&) const = 0;
    virtual bool getMaterial(int, unsigned int, unsigned int, unsigned char&) const = 0;
    virtual bool setMaterial(int, unsigned int, unsigned int, unsigned char) const = 0;    
    virtual void* getQuadTree(int, unsigned int) const = 0;
    virtual void* getClusterGraph(int, unsigned int) const = 0;
    virtual void getPolygonCentre(Vec3&, int, unsigned int, unsigned int) const = 0;
    virtual bool getEdge(Vec3&, Vec3&, int, unsigned int, unsigned int, unsigned int) const = 0;
    virtual bool getLineIntersectionWithPolygon(Vec3&, int, unsigned int, unsigned int, const Vec3&, const Vec3&) const = 0;
    virtual void drawPolygon(int, unsigned int, unsigned int, float *, float) const = 0;    
    virtual int getClusterOfPolygon(int, unsigned int, unsigned int) const = 0;
    virtual bool areNeighbouringClusters(int, unsigned int, unsigned short, unsigned short) const = 0;
    virtual bool updateClusterPortalCosts(unsigned int&, triple<unsigned short, unsigned short, unsigned short>&, int, unsigned int, unsigned short) = 0;
    virtual bool trace(int, const Vec3&, const Vec3&, Vec3&, unsigned int&, int, int, float, unsigned char, unsigned char *) const = 0;
    virtual bool trace(unsigned int, unsigned int, int, const Vec3&, const Vec3&, Vec3&, unsigned int&, int, int, float, unsigned char, unsigned char *) const = 0;
    virtual bool trace(BotNavigation *, bool, const Vec3&, Vec3&, unsigned int&, int, int, float, unsigned char, unsigned char *) const = 0;
    virtual bool findClosestValidPolygon(unsigned int&, unsigned int&, Vec3&, int, const Vec3&, const Vec3&, unsigned int, int) const = 0;
    virtual bool acquireResource(unsigned int&, int) = 0;
    virtual void releaseResource(unsigned int&, int) = 0;
    virtual bool acquireClusterResource(unsigned int&, int) = 0;
    virtual void releaseClusterResource(unsigned int&, int) = 0;
    virtual void setMaxIterationsForResource(unsigned int&, unsigned int) = 0;
    virtual void setMaxSearchDepthForResource(unsigned int&, unsigned int) = 0;
    virtual void setAdditionalGoals(unsigned int, const std::set<unsigned int>*) = 0;
    virtual void setAllowedClusters(unsigned int, const std::set<unsigned short>*) = 0;
    virtual void setUsePathTopologySmoothing(unsigned int, bool) = 0;
    virtual int getStatus(unsigned int) const = 0;
    virtual void setStatus(unsigned int, astar::Status) = 0;
    virtual void updateQuadTree(unsigned int, int, unsigned int) = 0;
    virtual float calculateCostOfPath(unsigned int, int, unsigned int, const QTPath&) const = 0;
     
     
    virtual const std::string& getMapNameFromId(int) const = 0;
    virtual int getMapIdFromName(const std::string&) const = 0;
    virtual int getNumberOfMaps() const = 0;
    virtual bool isMapUsed(int) const = 0;
    virtual void updatePathfinding(double) = 0;
     
    virtual void initializeDestroyableMapPart(int&, bool, const Vec3&, const Vec3&, const Mat4&) = 0;
    virtual void destroyMapPart(int) = 0;
    virtual void restoreMapPart(int) = 0;
    virtual void resetOriginalMaterialOfDestroyableMapPart(int) = 0;
    virtual void searchPointSelected(bool) = 0;
    virtual void tryPath(const Vec3&, const Vec3&) = 0;
    virtual void tryClusterPath(const Vec3&, const Vec3&) = 0;
    virtual void setClusterSearch(bool) = 0;
    virtual bool getClusterSearch() const = 0;
    virtual void setActivatePathfindingDebugTool(bool) = 0;
    virtual bool getActivatePathfindingDebugTool() const = 0;
    virtual void setPathfindingDebugToolVehicle(const std::string&) = 0;
     
     
    virtual const std::string& getPathfindingDebugToolVehicle() const = 0;
    virtual void setPathfindingDebugToolVehicleId(int) = 0;
    virtual int getClusterCostType(int, unsigned int) const = 0;

     
    static IAIPathfinding* instance;
};

 
class IAIPathfindingSetup
{
public:
     
     
    class IMapContainer
    {
    public:
        IMapContainer();
        virtual ~IMapContainer();                                        

        virtual const std::string& getName() const = 0;                        
        virtual int getMinPolygonsInLeaf() const = 0;                          
        virtual void setMinPolygonsInLeaf(int) = 0;                      
        virtual int getMaxDepthInTree() const = 0;                             
        virtual void setMaxDepthInTree(int) = 0;                         
        virtual bf2x87::AIExtendedReturn getMaxSlope() const = 0;                
        virtual void setMaxSlope(float) = 0;                             
        virtual void setHeadClearance(float) = 0;                        
        virtual float getHeadClearance() const = 0;                            
        virtual void setRadius(float) = 0;                               
        virtual float getRadius() const = 0;                                   
        virtual void setAllowedHeightDiff(float) = 0;                    
        virtual float getAllowedHeightDiff() const = 0;                        
        virtual void draw() const = 0;                                         
        virtual void undraw() const = 0;                                       
        virtual void drawCluster() const = 0;                                  
        virtual void undrawCluster() const = 0;                                
        virtual void drawClusterNeighbourIndices(const Vec3&) const = 0;       
        virtual void loadGTSDebugMeshes() = 0;                           
        virtual void buildDebugMeshes() = 0;                             
        virtual void unloadDebugMeshes() = 0;                            
        virtual void buildDebugClusterMeshes() = 0;                      
        virtual void unloadDebugClusterMeshes() = 0;                     
        virtual void saveQuadTrees() = 0;                                
        virtual void loadQuadTrees() = 0;                                
        virtual void loadGTSData(int, float) = 0;                        
        virtual void addVehicleForClusterCost(const std::string&) = 0;   
        virtual void recalculatePortalCosts() = 0;                       
    };

    IAIPathfindingSetup();
    virtual ~IAIPathfindingSetup();                                      

    virtual void init() = 0;                                             
     
     
     
    virtual int reset() = 0;                                             
     
     
    virtual bool createMap(const std::string&) = 0;                      
    virtual bool deleteMap(const std::string&) = 0;                      
    virtual void setActiveMap(const std::string&) = 0;                   
    virtual const std::string& getActiveMap() const = 0;                 
    virtual void setTraceMap(const std::string&) = 0;                    
    virtual const std::string& getTraceMap() const = 0;                  
    virtual void saveQuadTrees() = 0;                                    
    virtual void loadQuadTrees() = 0;                                    
    virtual void loadGTSData() = 0;                                      
    virtual bool exportGTSMeshes() const = 0;                            
    virtual bool exportGTSMeshesWithinBoundary(const Vec2&, const Vec2&) const = 0;   
    virtual std::string getMapList() = 0;                                
    virtual void setMaxWaterDepth(float) = 0;                            
    virtual float getMaxWaterDepth() const = 0;                          
    virtual void drawDynamicAIObjects() const = 0;                       
    virtual void initMaps() = 0;                                         
    virtual IMapContainer* getActiveMapContainer() const = 0;            

     
    static IAIPathfindingSetup* instance;
};

}  
}  
}  

#endif  

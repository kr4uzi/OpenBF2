#line 1 "AI/AIInterface/BFKnowledge/AIPlayer.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIPLAYER_H       
#define AI_AIINTERFACE_BFKNOWLEDGE_AIPLAYER_H

#include <string>
#include "../../../Platform/AIExtendedReturn.h"

namespace dice {
namespace hfe {

namespace world { class IPlayer; }

struct Mat4;

namespace ai {

class IAIObject;
class IWeapon;

class IAIPlayer
{
public:
    virtual ~IAIPlayer();                                            

    virtual void reset() = 0;                                        
    virtual world::IPlayer* getPlayer() const = 0;                   
    virtual void setPlayer(int playerId) = 0;                        
    virtual void setPlayer(world::IPlayer* player) = 0;              
    virtual const std::string& getName() const = 0;                  
    virtual int getId() const = 0;                                   
    virtual int getInputId() const = 0;                              
    virtual bool getIsAlive() const = 0;                             
    virtual void setIsAlive(bool alive) = 0;                         
    virtual bool isManDown() const = 0;                              
    virtual bool isClimbingLadder() const = 0;                       
    virtual bool isParachuting() const = 0;                          
    virtual void setSpawnGroup(int group) = 0;                       
    virtual void setSpawnKit(int kit) = 0;                           
    virtual int getSpawnGroup() const = 0;                           
    virtual int getSpawnKit() const = 0;                             
    virtual unsigned int getPlayerControlObjectId() = 0;              
    virtual IAIObject* getSoldier() = 0;                             
    virtual IAIObject* getDefaultVehicle() = 0;                      
    virtual IAIObject* getCurrentVehicle() = 0;                      
     
    virtual float getFieldOfView() = 0;                              
    virtual bf2x87::AIExtendedReturn getFieldOfViewModifier() = 0;   
    virtual float getStandardFieldOfView() = 0;                      
    virtual float getViewDistance() = 0;                             
     
    virtual void setViewDistance(float distance) = 0;                
    virtual int getSide() = 0;                                       
    virtual void setSide(int side) = 0;                              
    virtual int getNumShotsFired(IWeapon* weapon) = 0;               
    virtual void removePlayerFromGame() = 0;                         
    virtual void setName(const std::string& name) = 0;               
    virtual int getScore() = 0;                                      
    virtual void setIsAIPlayer(bool isAI) = 0;                       
    virtual bool getIsAIPlayer() = 0;                                
    virtual const void* getCameraTransformation() const = 0;         
    virtual const void* getPlayerInput() const = 0;                  
};

 
 
class AIPlayer : public IAIPlayer
{
public:
    explicit AIPlayer(world::IPlayer* player);
    AIPlayer();
    virtual ~AIPlayer();

    virtual void reset();
    virtual world::IPlayer* getPlayer() const;
    virtual void setPlayer(int playerId);
    virtual void setPlayer(world::IPlayer* player);
    virtual const std::string& getName() const;
    virtual int getId() const;
    virtual int getInputId() const;
    virtual bool getIsAlive() const;
    virtual void setIsAlive(bool alive);
    virtual bool isManDown() const;
    virtual bool isClimbingLadder() const;
    virtual bool isParachuting() const;
    virtual void setSpawnGroup(int group);
    virtual void setSpawnKit(int kit);
    virtual int getSpawnGroup() const;
    virtual int getSpawnKit() const;                                 
    virtual unsigned int getPlayerControlObjectId();
    virtual IAIObject* getSoldier();
    virtual IAIObject* getDefaultVehicle();
    virtual IAIObject* getCurrentVehicle();
    virtual float getFieldOfView();
    virtual bf2x87::AIExtendedReturn getFieldOfViewModifier();
    virtual float getStandardFieldOfView();
    virtual float getViewDistance();
    virtual void setViewDistance(float distance);
    virtual int getSide();
    virtual void setSide(int side);
    virtual int getNumShotsFired(IWeapon* weapon);
    virtual void removePlayerFromGame();                             
    virtual void setName(const std::string& name);
    virtual int getScore();
    virtual void setIsAIPlayer(bool isAI);
    virtual bool getIsAIPlayer();
    virtual const void* getCameraTransformation() const;
    virtual const void* getPlayerInput() const;

     
     
    static Mat4* identityMatrix;

private:
     
       
      world::IPlayer* m_player;       
      int m_i8;                       
      float m_viewDistance;           
};

}  
}  
}  

#endif  

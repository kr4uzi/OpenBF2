#line 1 "Game/GameLogic/SquadManager/CommanderManager.h"
 
 
 

#ifndef GAME_GAMELOGIC_SQUADMANAGER_COMMANDERMANAGER_H    
#define GAME_GAMELOGIC_SQUADMANAGER_COMMANDERMANAGER_H

#include "../../../Core/WeakPtr.h"

#include <set>

namespace dice {
namespace hfe {

class Team;
namespace world { class IObject; }

class CommanderManager
{
public:
    CommanderManager();
    CommanderManager(const CommanderManager& other);
    virtual ~CommanderManager();

    int  getCommander() const;
    int  getProposedCommander() const;

     
     
    void reset();

     
     
    bool setCommander(int playerId, Team* team);
    bool setCommander(int unused, Team* team, int playerId);
    void applyForCommander(int playerId, Team* team);
    int  popNextCommanderApplicant();
     
     
    bool removeCommanderApplicant(int playerId);
    void acceptCommander(int playerId, Team* team);
    void declineCommander(int playerId, Team* team);
    void resignCommander(Team* team);
    void spawnCommanderCam(int teamId);
    world::IObject* getCommanderCam(Team* team);

public:
      int           m_commander;             
      int           m_proposedCommander;     
      std::set<int> m_applicants;            
      WeakPtr<world::IObject> m_commanderCam;  
};

}  
}  

#endif  

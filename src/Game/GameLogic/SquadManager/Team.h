/* RECON: partial */ #line 1 "Game/GameLogic/SquadManager/Team.h"
 
 
 
 

#ifndef GAME_GAMELOGIC_SQUADMANAGER_TEAM_H            
#define GAME_GAMELOGIC_SQUADMANAGER_TEAM_H

#include <list>
#include <map>
#include <string>

#include "CommanderManager.h"

namespace dice {
namespace hfe {

class Squad;                                          

class Team
{
public:
     
    Team() : m_nextSquadId(-1), m_teamId(0) /* RECON: unverified */ {}
    explicit Team(int teamId) : m_nextSquadId(-1), m_teamId(teamId) /* RECON: unverified */ {}

    int getTeamId() const /* RECON: unverified */ { return m_teamId; }        

    int    createSquad(const std::string& name);
    Squad* getSquad(int squadId);
    int    getFirstUnusedSquad() const;
    void   reset();

     
     
     
    int    getCommander() const /* RECON: unverified */ { return m_commanderManager.getCommander(); }

    void removeSquad(int squadId);
     
     
    void removeAllSquads();

     
     
    void removeCommanderApplicant(int playerId);
    void resignCommander();
    void applyForCommander(int playerId);
    int  popNextCommanderApplicant();
    bool setCommander(int playerId);
    world::IObject* getCommanderCam();
    void acceptCommander(int playerId);
    void declineCommander(int playerId);

public:
      int                             m_nextSquadId;     
      std::map<unsigned char, Squad*> m_squads;
      std::list<Squad*>               m_unusedSquads;
      CommanderManager                m_commanderManager;
      int                             m_teamId;
};

}  
}  

#endif  

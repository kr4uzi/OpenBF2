#line 1 "Scene/Object/PlayerManager.h"
 
 
 

#ifndef SCENE_OBJECT_PLAYERMANAGER_H      
#define SCENE_OBJECT_PLAYERMANAGER_H

#include <list>
#include <map>
#include <string>
#include <utility>

#include "../../Core/Hash.h"     
#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

 
class IPlayer;

 
class PlayerManager  
{
public:
     
    virtual void  addRef();                                                  
    virtual int   getRef();                                                  
    virtual int   release();                                                 
    virtual void* queryInterface(unsigned int iid) const;                    

     
    virtual void  addPlayer(IPlayer* player);                                
    virtual void  removePlayer(IPlayer* player);                             
    virtual void  removePlayerId(int id);                                    

     
    virtual IPlayer* getPlayerFromName(const std::string& name);             
    virtual IPlayer* getPlayerFromId(int id);                                
    virtual IPlayer* getNextPlayerFromId(int id);                            
    virtual IPlayer* getPlayerFromProfileId(int profileId);                  
    virtual IPlayer* getPlayerFromIdString(const std::string& id);           

     
     
    virtual IPlayer* getLocalHumanPlayer();                                  
    virtual IPlayer* setLocalHumanPlayer(IPlayer* player);                   
    virtual IPlayer* setLocalHumanPlayer(int id);                            

     
     
     
     
     
    virtual const std::list<IPlayer*>& getPlayers();                         
    virtual const std::list<IPlayer*>& getPlayersSortedByScore();            
    virtual const std::list<IPlayer*>& getPlayersSortedByRank();             
    virtual const std::list<IPlayer*>& getPlayers(int team);                 
    virtual const std::list<IPlayer*>& getPlayersSortedByScore(int team);    
    virtual const std::list<IPlayer*>& getPlayersSortedByRank(int team);     
    virtual const std::list<IPlayer*>& getPlayersInSquad(int team,
                                                         int squad);         
    virtual const std::list<IPlayer*>& getPlayersInSquadSortedByScore(
                                            int team, int squad);            
    virtual const std::list<IPlayer*>& getPlayersInSquadSortedByRank(
                                            int team, int squad);            
    virtual const std::list<IPlayer*>& getTeamSquadLeaders(int team);        

     
    virtual void  updatePlayers(float deltaTime);                            

     
     
     
     
    virtual void  registerPlayerClass(unsigned int classId,
                                      const std::string& className);         
    virtual void  getPlayerClasses(
              std::list<std::pair<unsigned int, std::string> >& out) const;  

     
     
    virtual const std::string& getClassNameFromPlayerClassID(
                                      unsigned int classId) const;           

     
    virtual IPlayer* createPlayer(unsigned int classId,
                                  const std::string& name, int id);          
    virtual IPlayer* createPlayer(const std::string& className,
                                  const std::string& name, int id);          
    virtual bool  saveAllPlayers(const std::string& fileName);               

     
    virtual IPlayer* getActivePlayer() const;                                
    virtual void  setActivePlayer(IPlayer* player);                          

     
    virtual int   getNumberOfPlayers() const;                                
    virtual int   getNumberOfHumanPlayers() const;                           
    virtual int   getNumberOfAliveHumanPlayers() const;                      
    virtual int   getNrOfPlayerInTeam(int team);                             
    virtual int   getNrOfPlayerInSquads(int team);                           
    virtual int   getNrOfPlayersInSquad(int team, int squad);                

     
     
    virtual const std::list<IPlayer*>& getInvitedPlayers(int team,
                                                         int squad);         
    virtual int   getNrOfActiveSquads(int team);                             

     
     
     
    virtual int   getTeamToAddPlayer(float team1Weight, float team2Weight);  

     
     
    virtual bool  deactivatePlayer(int id);                                  
    virtual bool  reactivatePlayer(int id);                                  

     
    virtual bool  renamePlayer(IPlayer* player, std::string name);           


    virtual ~PlayerManager();                                                

public:
     
     
    PlayerManager();

     
    static IBase* create(unsigned int iid, IBase* outer);

private:
     
     
    const std::list<IPlayer*>& sortByRank(std::list<IPlayer*> players);
    const std::list<IPlayer*>& sortByScore(std::list<IPlayer*> players);

      volatile int      m_refCount;
      IPlayer* m_activePlayer;

      std::list<IPlayer*> m_players;

     
     
     
     
      std::list<IPlayer*> m_playersByScore;
      std::list<IPlayer*> m_playersByRank;

      Hash<std::string, IPlayer*, StringHashNoCaseHashFunc> m_playerNames;

      std::map<unsigned int, std::string> m_playerClasses;

     
     
     
      std::map<int, IPlayer*> m_playersById;
      std::map<int, IPlayer*> m_inactivePlayers;

      IPlayer* m_localHumanPlayer;

     
     
      int m_unknown4C;
};

 
extern PlayerManager* playerManager;

}  
}  
}  

#endif  

#line 1 "Game/GameServer/ServerVoteManager.h"
 
 
 
 

#ifndef GAME_GAMESERVER_SERVERVOTEMANAGER_H      
#define GAME_GAMESERVER_SERVERVOTEMANAGER_H

#include <list>

#include "Vote.h"

namespace dice {
namespace hfe {

class VoteEvent;

class ServerVoteManager
{
public:
    static ServerVoteManager* getInstance();
    static void release();

    ServerVoteManager();
     
     

    void  reset();
    int   getNumberOfPotentialVoters(Vote::VoteType type, int team, int item);
    int   calcVotesNeeded(Vote::VoteType type, Vote& vote, int team, int item);
    void  setVoteMapMajority(float majority);
    float getVoteMapMajority() const;
    void  setVoteKickPlayerMajority(float majority, int team);
    float getVoteKickPlayerMajority(int team) const;
    void  setEnableMapVote(bool enable);
    bool  getEnableMapVote() const;
    void  setEnableKickPlayerVote(bool enable, int team);
    bool  getEnableKickPlayerVote(int team) const;
    float getVotingTime() const;
    int   getMinPlayersForIssue() const;
    bool  getTeamVoteOnly() const;
    void  updateKickPlayers();
    void  kickPlayer(int playerId, bool);                                      
                                                                               
    void  changeMap(int mapIndex);
    bool  voteInProgressConflictsWithNewIssue(Vote::VoteType type, int team);
    bool  castVote(Vote::VoteType type, Vote::VoteStatus status, int playerId, int item,
                   Vote::VoteOption option, int team);
    Vote* getVoteObjectFromType(Vote::VoteType type, int team);
    void  update(float dt);
    bool  handlePrematureVoteEnd(Vote& vote);
    void  updateVote(Vote& vote, float dt);
    void  discardVote(int playerId, Vote::VoteType type, int item, Vote::VoteStatus status);
    void  receiveMapVote(int playerId, const VoteEvent& event);
    void  receiveMutinyVote(int playerId, const VoteEvent& event);
    void  receiveKickVote(int playerId, const VoteEvent& event);
    void  updateVotingParticipationStatus(int playerId, Vote::VoteOption option);
    void  updateClientState(int playerId);
    void  receiveVote(int playerId, const VoteEvent& event);

    Vote            m_mapVote;                      
    bool            m_mapChangePending;             
    int             m_nextMapIndex;                 
    double          m_mapChangeRequestTime;         
    Vote            m_kickVotes[3];                 
    Vote            m_mutinyVotes[3];               
    std::list<int>  m_playersToKick;                

private:
    static ServerVoteManager* _instance;            
};

}  
}  

#endif  

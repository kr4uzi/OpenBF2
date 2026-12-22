/* RECON: partial */ #line 1 "Game/Common/ClientVoteManager.h"
 
 

#ifndef GAME_COMMON_CLIENTVOTEMANAGER_H      
#define GAME_COMMON_CLIENTVOTEMANAGER_H

#include <string>
#include "../GameServer/Vote.h"

namespace dice {
namespace hfe {

class VoteEvent;
 
 
 
 
 

#ifndef ENUMFWD_ClientVoteMessage
#define ENUMFWD_ClientVoteMessage
enum ClientVoteMessage {};
#endif


class ClientVoteManager
{
public:
    ClientVoteManager();
    static ClientVoteManager* getInstance();
    static void release();                             
     
     
    void requestStateUpdate(int playerId);
     
     
    void receiveVote(const VoteEvent& event);
     
     
     
    bool voteTypeRequiresTargetPlayer(Vote::VoteType type);
     
     
    bool votePertainsToLocalClient(const VoteEvent& event);
    bool sendMutinyIssue();                           
     
     
    bool sendKickIssue(int playerId);
     
     
     
    bool sendMapIssue(int mapIndex);
    bool sendVote(Vote::VoteOption);                   
    int getNumYesVotesCasted();  
    int getNumNoVotesCasted();   
     
    std::string getVoteIssuerName() /* RECON: unverified */ { return m_string14; }  
     
    std::string getVoteTargetName() /* RECON: unverified */ { return m_string0C; }  
    bool participatesInVoting();                      
    bool getDisallowedForTimePeriod();                 
     
     
     
     
    void displayMessage(ClientVoteMessage, bool);

#if !DEDICATED
     
    void update(float dt);
    void resetActiveVote();
    void setVotingParticipationStatus(bool participate);
#endif

#if !DEDICATED
     
    bool votingEnabled();
     
     
    bool getTeamVoteOnly();
     
    bool voteIssueAllowed();
#endif

     
     
      bool        m_messagesEnabled;  
      bool        m_messageDisplayed;  
     
      int         m_dword04;
     
      int         m_dword08;
     
      std::string m_string0C;
     
      int         m_voteCaster;      
     
      std::string m_string14;
     
      float       m_reminderTimer;   
      float       m_promptTimer;     
                                               
      int         m_votesNeeded;     
      float       m_voteTimeRemaining;  
      float       m_disallowedTime;  
      int         m_localTeam;       

     
     

private:
    static ClientVoteManager* s_instance;      
};

}  
}  

#endif  

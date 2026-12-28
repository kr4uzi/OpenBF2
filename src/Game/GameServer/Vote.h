/* RECON: partial */ #line 1 "Game/GameServer/Vote.h"
 
 
 

#ifndef GAME_GAMESERVER_VOTE_H      
#define GAME_GAMESERVER_VOTE_H

#include <map>
#include <string>
#include <vector>

namespace dice {
namespace hfe {

class Vote
{
public:
     
     
    
#ifndef ENUMDEF_VoteType
#define ENUMDEF_VoteType
enum VoteType
    {
        VTNone       = 0,
        VTMap        = 1,      
        VTKickPlayer = 2,      
        VTMutiny     = 3       
    };
#endif

    
#ifndef ENUMDEF_VoteStatus
#define ENUMDEF_VoteStatus
enum VoteStatus                      
    {
        VSIssue           = 0,           
        VSFailed          = 1,           
        VSPrematureEnd    = 2,           
        VSPassed          = 3,           
        VSUpdate          = 4,           
        VSDiscardTarget   = 5,           
        VSDiscardConflict = 6,           
        VSTooFewPlayers   = 7,           
        VSParticipation   = 8,           
        VSClientState     = 9            
    };
#endif

    
#ifndef ENUMDEF_VoteOption
#define ENUMDEF_VoteOption
enum VoteOption
    {
        VOFor      = 0,                  
        VOAgainst  = 1,                  
        VONotVoted = 2                   
    };
#endif


    Vote();                                              
    ~Vote();

    std::vector<int>& getVoteCount();                    
    bool  voteComplete();
    void  update(float);                                 
    bool  layVote(int playerId, int option);
    int   getPlayerVote(int playerId);                   
    void  issueVote(float time, int item, std::string itemName, int issuer,
                    int minOption, int maxOption, int votesNeeded, unsigned int potentialVoters);
    void  cancelVote();
    bool  voteInProgress();
    float timeRemaining();
    void  sumVotes();
    void  setMajority(float majority);
    float getMajority() const;
    int getVotesNeeded() const /* RECON: unverified */ { return m_votesNeeded; }

    bool                m_inProgress;                    
    bool                m_enabled;                       
    float               m_endTime;                       
    int                 m_minOption;                     
    int                 m_maxOption;                     
    float               m_majority;                      
    std::map<int, int>  m_playerVotes;                   
    std::vector<int>    m_voteCounts;                    
    bool                m_countsValid;                   
    int                 m_voteItem;                      
    std::string         m_voteItemName;                  
    int                 m_issuer;                        
    int                 m_type;                          
    int                 m_votesNeeded;                   
    int                 m_potentialVoters;               
};

}  
}  

#endif  

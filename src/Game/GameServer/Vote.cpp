/* RECON: partial 33:992 */ #line 1 "Game/GameServer/Vote.cpp"
 
 

#include "Vote.h"

#include "../../Core/System.h"       

namespace dice {
namespace hfe {

 
 
Vote::Vote()
    : m_inProgress(false)
    , m_enabled(true)
    , m_endTime(-1.0f)
    , m_minOption(0)
    , m_maxOption(1)
    , m_majority(0.6666667f)
    , m_voteItem(0)
    , m_issuer(0)
    , m_type(VTMap)
/* RECON: different 33:55785 33:61367 */ {
}

 
Vote::~Vote()
/* RECON: unverified */ {
}

std::vector<int>& Vote::getVoteCount()
{
    if (!m_countsValid)
        sumVotes();
    return m_voteCounts;
}

 
bool Vote::voteComplete()
/* RECON: different 33:30845 */ {
    std::vector<int>& counts = getVoteCount();
    if (counts[1] + counts[0] >= m_potentialVoters)
        return true;
    if (m_inProgress)
        return !voteInProgress();
    return false;
}

 
void Vote::update(float)
{
}

 
 
 
bool Vote::layVote(int playerId, int option)
/* RECON: different 33:13954 */ {
    if (!m_inProgress || option > m_maxOption || option < m_minOption)
        return false;
    m_playerVotes.insert(std::pair<const int, int>(playerId, option));
    m_countsValid = false;
    return true;
}

 
 
int Vote::getPlayerVote(int playerId)
/* RECON: unverified */ {
    if (!m_inProgress)
        return -1;
    if (m_playerVotes.find(playerId) == m_playerVotes.end())
        return -1;
    return m_playerVotes[playerId];
}

 
 
void Vote::issueVote(float time, int item, std::string itemName, int issuer,
                     int minOption, int maxOption, int votesNeeded, unsigned int potentialVoters)
/* RECON: different 33:46025 */ {
    m_minOption = minOption;                         
    m_maxOption = maxOption;                         
    m_voteItem  = item;                              
    m_voteItemName.assign(itemName);                 
    m_issuer    = issuer;                            
    m_playerVotes.clear();
    m_inProgress = true;
    m_voteCounts.erase(m_voteCounts.begin(), m_voteCounts.end());
    m_countsValid = false;
    m_votesNeeded = votesNeeded;                     
    m_endTime = static_cast<float>(g_system->getExactTime() + time);  
    m_potentialVoters = (int)potentialVoters;        
}

 
 
void Vote::cancelVote()
{
    m_endTime = 0.0f;
    m_inProgress = false;
    m_voteCounts.erase(m_voteCounts.begin(), m_voteCounts.end());
    m_countsValid = false;
}

 
bool Vote::voteInProgress()
/* RECON: unverified 33:30073 */ {
    const float now = static_cast<float>(g_system->getExactTime());
    return m_endTime > now;
}

float Vote::timeRemaining()
/* RECON: unverified 33:18173 */ {
    const float now = static_cast<float>(g_system->getExactTime());
    return m_endTime - now;
}

 
void Vote::sumVotes()
/* RECON: different 33:36529 */ {
    m_voteCounts.assign((size_t)(m_maxOption - m_minOption + 1), 0);
    for (std::map<int, int>::iterator it = m_playerVotes.begin(); it != m_playerVotes.end(); ++it)
        ++m_voteCounts[it->second];
    m_countsValid = true;
}

void  Vote::setMajority(float majority) { m_majority = majority; }
float Vote::getMajority() const         { return m_majority; }

}  
}  
/* RECON: missing 33:45646 _ZNSt6vectorIiSaIiEE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPiS1_EEjRKi */

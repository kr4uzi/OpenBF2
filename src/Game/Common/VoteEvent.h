/* RECON: partial */ #line 1 "Game/Common/VoteEvent.h"
#ifndef GAME_COMMON_VOTEEVENT_H
#define GAME_COMMON_VOTEEVENT_H

#include "GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEVote;

class VoteEvent : public GameEvent
{
public:
    VoteEvent() /* RECON: unverified */ {}
    explicit VoteEvent(int voteType) /* RECON: unverified */ { m_voteType = voteType; }
    virtual ~VoteEvent() {}

    virtual int getType() const { return GEVote; }
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

    void setVoteCaster(int playerId);
    void setVoteItem(int item);

    int           m_voteOption;
    unsigned char m_votesFor;
    unsigned char m_votesAgainst;
    unsigned char m_votesNeeded;
    int           m_voteStatus;
    int           m_voteType;
    float         m_time;
    unsigned char m_voteItem;
    unsigned char m_voteCaster;
};

}
}

#endif

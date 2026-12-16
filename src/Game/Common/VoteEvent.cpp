/* RECON: partial 33:565 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "VoteEvent.h"

#include "ClientVoteManager.h"
#include "../IGame.h"
#include "../GameServer/ServerVoteManager.h"
#include "../../IO/BitStream.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
const int GEVote = 39;

void VoteEvent::setVoteCaster(int playerId)
/* recon:slot_33_26358 */ {
    if (playerId == -1)
        playerId = 255;
    m_voteCaster = (unsigned char)playerId;
} /* end:slot_33_26358 */

void VoteEvent::setVoteItem(int item)
/* recon:slot_33_27957 */ {
    if (item == -1)
        item = 0xff;
    m_voteItem = (unsigned char)item;
} /* end:slot_33_27957 */

bool VoteEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_23434 */ {
    int v1 = 0;
    stream->readBits(&v1, 8);
    int t1 = v1;
    m_voteItem = (unsigned char)t1;
    int v2 = 0;
    stream->readBits(&v2, 8);
    int t2 = v2;
    m_voteOption = t2;
    int v3 = 0;
    stream->readBits(&v3, 8);
    int t3 = v3;
    m_votesFor = (unsigned char)t3;
    int v4 = 0;
    stream->readBits(&v4, 8);
    int t4 = v4;
    m_voteItem = (unsigned char)t4;
    int v5 = 0;
    stream->readBits(&v5, 8);
    int t5 = v5;
    m_votesAgainst = (unsigned char)t5;
    int v6 = 0;
    stream->readBits(&v6, 8);
    int t6 = v6;
    m_votesNeeded = (unsigned char)t6;
    int v7 = 0;
    stream->readBits(&v7, 8);
    int t7 = v7;
    m_voteCaster = (unsigned char)t7;
    int v8 = 0;
    stream->readBits(&v8, 8);
    int t8 = v8;
    m_voteStatus = t8;
    int v9 = 0;
    stream->readBits(&v9, 8);
    int t9 = v9;
    m_voteType = t9;
    stream->readBits(&m_time, 32);
    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_23434 */

bool VoteEvent::serialize(io::BitStream* stream)
/* RECON: different 33:14178 */ /* recon:slot_33_14178 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());
    int v;
    v = m_voteItem;      stream->writeBits(&v, 8);
    v = m_voteOption;    stream->writeBits(&v, 8);
    v = m_votesFor;      stream->writeBits(&v, 8);
    v = m_voteItem;      stream->writeBits(&v, 8);
    v = m_votesAgainst;  stream->writeBits(&v, 8);
    v = m_votesNeeded;   stream->writeBits(&v, 8);
    v = m_voteCaster;    stream->writeBits(&v, 8);
    v = m_voteStatus;    stream->writeBits(&v, 8);
    v = m_voteType;      stream->writeBits(&v, 8);
    stream->writeBits(&m_time, 32);
    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_14178 */

void VoteEvent::executeClient()
/* RECON: different 33:55771 */ /* recon:slot_33_55771 */ {
    if (!game->isPlayingDemo())
        ClientVoteManager::getInstance()->receiveVote(*this);
} /* end:slot_33_55771 */

bool VoteEvent::executeServer(int playerId)
/* recon:slot_33_39739 */ {
    ServerVoteManager::getInstance()->receiveVote(playerId, *this);
    return true;
} /* end:slot_33_39739 */
}
}

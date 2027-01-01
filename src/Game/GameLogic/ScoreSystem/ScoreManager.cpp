/* RECON: partial 33:883 */ #line 1 "Game/GameLogic/ScoreSystem/ScoreManager.cpp"
#include <iostream>
#include "ScoreManager.h"
#include "../../../Core/Debug.h"    
#include "../../../IO/BitStream.h"
#include "../../../IO/Network/NetworkStats.h"
#include "../../IGameLogic.h"       

#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <cstring>                  

namespace dice {
namespace hfe {
namespace world {

namespace {

Vec3 scoreManagerStatsColour()
/* RECON: unverified */ {
    Vec3 colour;
    colour.x = 240.0f;
    colour.y = 255.0f;
    colour.z = 100.0f;
    return colour;
}

 
io::RegistredNetworkStats g_scoreManagerStats("ScoreManager", scoreManagerStatsColour());

 
 
void writeSigned17(io::BitStream& stream, int value)
/* RECON: unverified */ {
    const unsigned int sign = value < 0 ? 1u : 0u;
    const unsigned int magnitude = value < 0
        ? 0u - static_cast<unsigned int>(value)
        : static_cast<unsigned int>(value);
    stream.writeBits(&sign, 1);
    stream.writeBits(&magnitude, 17);
}

void writeSigned3(io::BitStream* stream, int value)
/* RECON: unverified */ {
    const unsigned int sign = value < 0 ? 1u : 0u;
    stream->writeBits(&sign, 1);
    const unsigned int magnitude = value < 0
        ? 0u - static_cast<unsigned int>(value) : static_cast<unsigned int>(value);
    stream->writeBits(&magnitude, 3);
}

int scoreRecordInt(const unsigned char* record, unsigned int offset)
/* RECON: unverified */ {
    return *reinterpret_cast<const int*>(record + offset);
}

int& scoreRecordIntRef(unsigned char* record, unsigned int offset)
/* RECON: unverified */ {
    return *reinterpret_cast<int*>(record + offset);
}

 
int readSignedMagnitude(io::BitStream& stream, unsigned int bits)
/* RECON: unverified */ {
    unsigned int sign = 0;
    stream.readBits(&sign, 1);
    unsigned int magnitude = 0;
    stream.readBits(&magnitude, bits - 1);
    return sign ? -static_cast<int>(magnitude) : static_cast<int>(magnitude);
}

 
 
 
 
int& teamInt(unsigned char* team, unsigned int offset)
/* RECON: unverified */ {
    return *reinterpret_cast<int*>(team + offset);
}

// One team's part of a networked score state record.
struct TeamScoreState  // [CHOSEN, not recovered] file-local struct, name made up
{
    int  block[16];
    int  tickets;
    int  roundsWon;
    int  ticketState;
    bool ticketBleed;
};

// One of the four records in the score buffer (164 bytes).
struct ScoreState  // [CHOSEN, not recovered] file-local struct, name made up
{
    unsigned char  winner;
    unsigned char  victoryType;
    TeamScoreState team1;
    TeamScoreState team2;
};

inline int teamScoreInt(const TeamScore& team, const unsigned int offset)  // [CHOSEN, not recovered] file-local helper, name made up
/* RECON: unverified */ {
    return *reinterpret_cast<const int*>(reinterpret_cast<const unsigned char*>(&team) + offset);
}

inline bool teamScoreBool(const TeamScore& team, const unsigned int offset)  // [CHOSEN, not recovered] file-local helper, name made up
/* RECON: unverified */ {
    return *reinterpret_cast<const bool*>(reinterpret_cast<const unsigned char*>(&team) + offset);
}

}

 
 
bool TeamScore::writeStateToStream(io::BitStream* stream)
/* RECON: different 33:46496 */ {
    writeSigned3(stream, m_block[0]);
    writeSigned3(stream, m_block[1]);
    writeSigned3(stream, m_block[2]);
    writeSigned3(stream, m_block[3]);
    writeSigned3(stream, m_block[4]);
    writeSigned3(stream, m_block[5]);
    writeSigned3(stream, m_block[6]);
    writeSigned3(stream, m_block[7]);
    writeSigned3(stream, m_block[8]);
    writeSigned3(stream, m_block[9]);
    writeSigned3(stream, m_block[10]);
    writeSigned3(stream, m_block[11]);
    writeSigned3(stream, m_block[12]);
    writeSigned3(stream, m_tickets);
    writeSigned3(stream, m_block[13]);
    writeSigned3(stream, m_block[14]);
    writeSigned3(stream, m_block[15]);
    writeSigned3(stream, m_ticketState);
    const unsigned int bleed = m_ticketBleed ? 1u : 0u;
    stream->writeBits(&bleed, 1);
    if (stream->hasError())
    {
        Debug(DebugTypeError, "Game/GameLogic/ScoreSystem/ScoreManager.cpp", 96, "")
            << "Error writing stateToStream";
        stream->clearError();
        return false;
    }
    return true;
}

 
bool TeamScore::readStateFromStream(io::BitStream* stream)
/* RECON: different 33:21005 */ {
    m_block[0] = readSignedMagnitude(*stream, 4);
    m_block[1] = readSignedMagnitude(*stream, 4);
    m_block[2] = readSignedMagnitude(*stream, 4);
    m_block[3] = readSignedMagnitude(*stream, 4);
    m_block[4] = readSignedMagnitude(*stream, 4);
    m_block[5] = readSignedMagnitude(*stream, 4);
    m_block[6] = readSignedMagnitude(*stream, 4);
    m_block[7] = readSignedMagnitude(*stream, 4);
    m_block[8] = readSignedMagnitude(*stream, 4);
    m_block[9] = readSignedMagnitude(*stream, 4);
    m_block[10] = readSignedMagnitude(*stream, 4);
    m_block[11] = readSignedMagnitude(*stream, 4);
    m_block[12] = readSignedMagnitude(*stream, 4);
    m_tickets = readSignedMagnitude(*stream, 4);
    m_block[13] = readSignedMagnitude(*stream, 4);
    m_block[14] = readSignedMagnitude(*stream, 4);
    m_block[15] = readSignedMagnitude(*stream, 4);
    m_ticketState = readSignedMagnitude(*stream, 4);
    unsigned int bleed = 0;
    stream->readBits(&bleed, 1);
    m_ticketBleed = bleed == 1;
    if (stream->hasError())
    {
        Debug(DebugTypeError, "Game/GameLogic/ScoreSystem/ScoreManager.cpp", 131, "")
            << "Error reading stateToStream";
        stream->clearError();
        return false;
    }
    return true;
}

void ScoreManager::removeAll()
{
}
bool ScoreManager::init(void*  )
/* RECON: different 33:27444 */ {
    if (!m_scoreBuffer)
    {
         
         
        m_scoreBuffer = new unsigned char[0x290]();
    }
    return m_scoreBuffer != 0;
}
void ScoreManager::updateStateMask(unsigned int* mask)
{
     
     
    m_prev = m_head;
    m_next = (m_head + 1) & 3;
    m_head = m_next;

#define SCORE_STATE(index) (reinterpret_cast<ScoreState*>(m_scoreBuffer)[index])  // [CHOSEN, not recovered] file-local macro, name made up
#define UPDATE_FIELD(field, value, bit) \
    SCORE_STATE(m_next).field = (value); \
    if (SCORE_STATE(m_prev).field != SCORE_STATE(m_next).field) \
        *mask |= (bit)

    UPDATE_FIELD(team1.block[0],     teamScoreInt(m_teamScores[0], 0x04), 0x00000001u);
    UPDATE_FIELD(team1.block[1],     teamScoreInt(m_teamScores[0], 0x08), 0x00000002u);
    UPDATE_FIELD(team1.block[2],     teamScoreInt(m_teamScores[0], 0x0C), 0x01000000u);
    UPDATE_FIELD(team1.block[15],    teamScoreInt(m_teamScores[0], 0x40), 0x01000000u);
    UPDATE_FIELD(team1.block[3],     teamScoreInt(m_teamScores[0], 0x10), 0x04000000u);
    UPDATE_FIELD(team1.block[4],     teamScoreInt(m_teamScores[0], 0x14), 0x10000000u);
    UPDATE_FIELD(team1.block[5],     teamScoreInt(m_teamScores[0], 0x18), 0x00000004u);
    UPDATE_FIELD(team1.block[6],     teamScoreInt(m_teamScores[0], 0x1C), 0x00000008u);
    UPDATE_FIELD(team1.block[7],     teamScoreInt(m_teamScores[0], 0x20), 0x00000010u);
    UPDATE_FIELD(team1.block[14],    teamScoreInt(m_teamScores[0], 0x3C), 0x00000010u);
    UPDATE_FIELD(team1.block[8],     teamScoreInt(m_teamScores[0], 0x24), 0x00000020u);
    UPDATE_FIELD(team1.block[9],     teamScoreInt(m_teamScores[0], 0x28), 0x00000040u);
    UPDATE_FIELD(team1.block[10],    teamScoreInt(m_teamScores[0], 0x2C), 0x00000080u);
    UPDATE_FIELD(team1.block[11],    teamScoreInt(m_teamScores[0], 0x30), 0x00000100u);
    UPDATE_FIELD(team1.block[12],    teamScoreInt(m_teamScores[0], 0x34), 0x00000200u);
    UPDATE_FIELD(team1.tickets,      teamScoreInt(m_teamScores[0], 0x84), 0x00000400u);
    UPDATE_FIELD(team1.ticketBleed,  teamScoreBool(m_teamScores[0], 0x90), 0x00000400u);
    UPDATE_FIELD(team1.ticketState,  teamScoreInt(m_teamScores[0], 0x8C), 0x00000400u);
    UPDATE_FIELD(team1.roundsWon,    teamScoreInt(m_teamScores[0], 0x88), 0x00000800u);

    UPDATE_FIELD(team2.block[0],     teamScoreInt(m_teamScores[1], 0x04), 0x00001000u);
    UPDATE_FIELD(team2.block[1],     teamScoreInt(m_teamScores[1], 0x08), 0x00002000u);
    UPDATE_FIELD(team2.block[2],     teamScoreInt(m_teamScores[1], 0x0C), 0x02000000u);
    UPDATE_FIELD(team2.block[15],    teamScoreInt(m_teamScores[1], 0x40), 0x02000000u);
    UPDATE_FIELD(team2.block[3],     teamScoreInt(m_teamScores[1], 0x10), 0x08000000u);
    UPDATE_FIELD(team2.block[4],     teamScoreInt(m_teamScores[1], 0x14), 0x20000000u);
    UPDATE_FIELD(team2.block[5],     teamScoreInt(m_teamScores[1], 0x18), 0x00004000u);
    UPDATE_FIELD(team2.block[6],     teamScoreInt(m_teamScores[1], 0x1C), 0x00008000u);
    UPDATE_FIELD(team2.block[7],     teamScoreInt(m_teamScores[1], 0x20), 0x00010000u);
    UPDATE_FIELD(team2.block[14],    teamScoreInt(m_teamScores[1], 0x3C), 0x00010000u);
    UPDATE_FIELD(team2.block[8],     teamScoreInt(m_teamScores[1], 0x24), 0x00020000u);
    UPDATE_FIELD(team2.block[9],     teamScoreInt(m_teamScores[1], 0x28), 0x00040000u);
    UPDATE_FIELD(team2.block[10],    teamScoreInt(m_teamScores[1], 0x2C), 0x00080000u);
    UPDATE_FIELD(team2.block[11],    teamScoreInt(m_teamScores[1], 0x30), 0x00100000u);
    UPDATE_FIELD(team2.block[12],    teamScoreInt(m_teamScores[1], 0x34), 0x00200000u);
    UPDATE_FIELD(team2.tickets,      teamScoreInt(m_teamScores[1], 0x84), 0x00400000u);
    UPDATE_FIELD(team2.ticketBleed,  teamScoreBool(m_teamScores[1], 0x90), 0x00400000u);
    UPDATE_FIELD(team2.ticketState,  teamScoreInt(m_teamScores[1], 0x8C), 0x00400000u);
    UPDATE_FIELD(team2.roundsWon,    teamScoreInt(m_teamScores[1], 0x88), 0x00800000u);

    UPDATE_FIELD(winner,             m_winner, 0x40000000u);
    UPDATE_FIELD(victoryType,        m_victoryType, 0x80000000u);
    UPDATE_FIELD(team1.block[13],    teamScoreInt(m_teamScores[0], 0x38), 0x80000000u);
    UPDATE_FIELD(team2.block[13],    teamScoreInt(m_teamScores[1], 0x38), 0x80000000u);

#undef UPDATE_FIELD
#undef SCORE_STATE
}
bool ScoreManager::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                unsigned int stateMask, int  )
/* RECON: different 33:48840 */ {
    m_updateStartBitPos = stream.getBitPosition();
    m_next = m_head;

     
     
    if (stateMask != 0)
    {
        int requiredBits = 32;
        for (unsigned int bit = 0; bit < 32; ++bit)
        {
            if (stateMask & (1u << bit))
                requiredBits += 16;
        }
         
         
         
        if (requiredBits > static_cast<int>(stream.getRemainingBitCapacity()))
            return false;
    }

    stream.writeBits(&stateMask, 32);
    const unsigned char* const record = m_scoreBuffer + 164 * m_next;

     
    if (stateMask & 0x00000001u) writeSigned17(stream, scoreRecordInt(record, 0x04));
    if (stateMask & 0x00000002u) writeSigned17(stream, scoreRecordInt(record, 0x08));
    if (stateMask & 0x01000000u)
    {
        writeSigned17(stream, scoreRecordInt(record, 0x0C));
        writeSigned17(stream, scoreRecordInt(record, 0x40));
    }
    if (stateMask & 0x04000000u) writeSigned17(stream, scoreRecordInt(record, 0x10));
    if (stateMask & 0x10000000u) writeSigned17(stream, scoreRecordInt(record, 0x14));
    if (stateMask & 0x00000004u) writeSigned17(stream, scoreRecordInt(record, 0x18));
    if (stateMask & 0x00000008u) writeSigned17(stream, scoreRecordInt(record, 0x1C));
    if (stateMask & 0x00000010u)
    {
        writeSigned17(stream, scoreRecordInt(record, 0x20));
        writeSigned17(stream, scoreRecordInt(record, 0x3C));
    }
    if (stateMask & 0x00000020u) writeSigned17(stream, scoreRecordInt(record, 0x24));
    if (stateMask & 0x00000040u) writeSigned17(stream, scoreRecordInt(record, 0x28));
    if (stateMask & 0x00000080u) writeSigned17(stream, scoreRecordInt(record, 0x2C));
    if (stateMask & 0x00000100u) writeSigned17(stream, scoreRecordInt(record, 0x30));
    if (stateMask & 0x00000200u) writeSigned17(stream, scoreRecordInt(record, 0x34));
    if (stateMask & 0x00000400u)
    {
        writeSigned17(stream, scoreRecordInt(record, 0x44));        
        const unsigned int bleed = record[0x50] ? 1u : 0u;
        stream.writeBits(&bleed, 1);
        writeSigned17(stream, scoreRecordInt(record, 0x4C));        
    }
    if (stateMask & 0x00000800u) writeSigned17(stream, scoreRecordInt(record, 0x48));

     
    if (stateMask & 0x00001000u) writeSigned17(stream, scoreRecordInt(record, 0x54));
    if (stateMask & 0x00002000u) writeSigned17(stream, scoreRecordInt(record, 0x58));
    if (stateMask & 0x02000000u)
    {
        writeSigned17(stream, scoreRecordInt(record, 0x5C));
        writeSigned17(stream, scoreRecordInt(record, 0x90));
    }
    if (stateMask & 0x08000000u) writeSigned17(stream, scoreRecordInt(record, 0x60));
    if (stateMask & 0x20000000u) writeSigned17(stream, scoreRecordInt(record, 0x64));
    if (stateMask & 0x00004000u) writeSigned17(stream, scoreRecordInt(record, 0x68));
    if (stateMask & 0x00008000u) writeSigned17(stream, scoreRecordInt(record, 0x6C));
    if (stateMask & 0x00010000u)
    {
        writeSigned17(stream, scoreRecordInt(record, 0x70));
        writeSigned17(stream, scoreRecordInt(record, 0x8C));
    }
    if (stateMask & 0x00020000u) writeSigned17(stream, scoreRecordInt(record, 0x74));
    if (stateMask & 0x00040000u) writeSigned17(stream, scoreRecordInt(record, 0x78));
    if (stateMask & 0x00080000u) writeSigned17(stream, scoreRecordInt(record, 0x7C));
    if (stateMask & 0x00100000u) writeSigned17(stream, scoreRecordInt(record, 0x80));
    if (stateMask & 0x00200000u) writeSigned17(stream, scoreRecordInt(record, 0x84));
    if (stateMask & 0x00400000u)
    {
        writeSigned17(stream, scoreRecordInt(record, 0x94));        
        const unsigned int bleed = record[0xA0] ? 1u : 0u;
        stream.writeBits(&bleed, 1);
        writeSigned17(stream, scoreRecordInt(record, 0x9C));        
    }
    if (stateMask & 0x00800000u) writeSigned17(stream, scoreRecordInt(record, 0x98));

    if (stateMask & 0x40000000u)
    {
        const unsigned int sign = 0;
        const unsigned int winner = record[0x00];
        stream.writeBits(&sign, 1);
        stream.writeBits(&winner, 2);
    }
    if (stateMask & 0x80000000u)
    {
        const unsigned int sign = 0;
        const unsigned int victoryType = record[0x01];
        stream.writeBits(&sign, 1);
        stream.writeBits(&victoryType, 2);
        writeSigned17(stream, scoreRecordInt(record, 0x38));
        writeSigned17(stream, scoreRecordInt(record, 0x88));
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }

    g_scoreManagerStats.m_writeBits +=
        static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}
void ScoreManager::setNetUpdate(io::BitStream& stream, float  , bool ghostActive,
                                io::BaseLineData*  , int  )
/* RECON: different 33:60819 */ {
    m_updateStartBitPos = stream.getBitPosition();    
                                                      
    makeRoomForNextUpdate(ghostActive);               

    if (m_head != m_next)                             
        std::memcpy(m_scoreBuffer + 164 * m_next,
                    m_scoreBuffer + 164 * m_head, 164);    

    unsigned char* const record = m_scoreBuffer + 164 * m_next;

    unsigned int stateMask = 0;
    if (!stream.readBits(&stateMask, 32))
    {
         
         
         
        stream.clearError();
        return;                                       
    }

     
    if (stateMask & 0x00000001u) scoreRecordIntRef(record, 0x04) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000002u) scoreRecordIntRef(record, 0x08) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x01000000u)
    {
        scoreRecordIntRef(record, 0x0C) = readSignedMagnitude(stream, 18);
        scoreRecordIntRef(record, 0x40) = readSignedMagnitude(stream, 18);
    }
    if (stateMask & 0x04000000u) scoreRecordIntRef(record, 0x10) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x10000000u) scoreRecordIntRef(record, 0x14) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000004u) scoreRecordIntRef(record, 0x18) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000008u) scoreRecordIntRef(record, 0x1C) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000010u)
    {
        scoreRecordIntRef(record, 0x20) = readSignedMagnitude(stream, 18);
        scoreRecordIntRef(record, 0x3C) = readSignedMagnitude(stream, 18);
    }
    if (stateMask & 0x00000020u) scoreRecordIntRef(record, 0x24) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000040u) scoreRecordIntRef(record, 0x28) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000080u) scoreRecordIntRef(record, 0x2C) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000100u) scoreRecordIntRef(record, 0x30) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000200u) scoreRecordIntRef(record, 0x34) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00000400u)
    {
        scoreRecordIntRef(record, 0x44) = readSignedMagnitude(stream, 18);    
        unsigned int bleed = 0;
        stream.readBits(&bleed, 1);
        record[0x50] = static_cast<unsigned char>(bleed);                     
        scoreRecordIntRef(record, 0x4C) = readSignedMagnitude(stream, 18);    
    }
    if (stateMask & 0x00000800u) scoreRecordIntRef(record, 0x48) = readSignedMagnitude(stream, 18);

    if (stateMask & 0x00001000u) scoreRecordIntRef(record, 0x54) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00002000u) scoreRecordIntRef(record, 0x58) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x02000000u)
    {
        scoreRecordIntRef(record, 0x5C) = readSignedMagnitude(stream, 18);
        scoreRecordIntRef(record, 0x90) = readSignedMagnitude(stream, 18);
    }
    if (stateMask & 0x08000000u) scoreRecordIntRef(record, 0x60) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x20000000u) scoreRecordIntRef(record, 0x64) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00004000u) scoreRecordIntRef(record, 0x68) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00008000u) scoreRecordIntRef(record, 0x6C) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00010000u)
    {
        scoreRecordIntRef(record, 0x70) = readSignedMagnitude(stream, 18);
        scoreRecordIntRef(record, 0x8C) = readSignedMagnitude(stream, 18);
    }
    if (stateMask & 0x00020000u) scoreRecordIntRef(record, 0x74) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00040000u) scoreRecordIntRef(record, 0x78) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00080000u) scoreRecordIntRef(record, 0x7C) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00100000u) scoreRecordIntRef(record, 0x80) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00200000u) scoreRecordIntRef(record, 0x84) = readSignedMagnitude(stream, 18);
    if (stateMask & 0x00400000u)
    {
        scoreRecordIntRef(record, 0x94) = readSignedMagnitude(stream, 18);    
        unsigned int bleed = 0;
        stream.readBits(&bleed, 1);
        record[0xA0] = static_cast<unsigned char>(bleed);
        scoreRecordIntRef(record, 0x9C) = readSignedMagnitude(stream, 18);    
    }
    if (stateMask & 0x00800000u) scoreRecordIntRef(record, 0x98) = readSignedMagnitude(stream, 18);

     
    if (stateMask & 0x40000000u)
        record[0x00] = static_cast<unsigned char>(readSignedMagnitude(stream, 3));    
    if (stateMask & 0x80000000u)                      
    {
        record[0x01] = static_cast<unsigned char>(readSignedMagnitude(stream, 3));    
        scoreRecordIntRef(record, 0x38) = readSignedMagnitude(stream, 18);    
        scoreRecordIntRef(record, 0x88) = readSignedMagnitude(stream, 18);    
    }

    if (stream.hasError())
    {
         
         
        stream.clearError();
    }

    g_scoreManagerStats.m_readBits +=
        static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (stateMask == 0)                               
        return;

     
     
     
    unsigned char* const t1 = reinterpret_cast<unsigned char*>(&m_teamScores[0]);
    unsigned char* const t2 = reinterpret_cast<unsigned char*>(&m_teamScores[1]);

    if (stateMask & 0x00000001u) teamInt(t1, 0x04) = scoreRecordInt(record, 0x04);
    if (stateMask & 0x00000002u) teamInt(t1, 0x08) = scoreRecordInt(record, 0x08);
    if (stateMask & 0x01000000u)
    {
        teamInt(t1, 0x0C) = scoreRecordInt(record, 0x0C);
        teamInt(t1, 0x40) = scoreRecordInt(record, 0x40);
    }
    if (stateMask & 0x04000000u) teamInt(t1, 0x10) = scoreRecordInt(record, 0x10);
    if (stateMask & 0x10000000u) teamInt(t1, 0x14) = scoreRecordInt(record, 0x14);
    if (stateMask & 0x00000004u) teamInt(t1, 0x18) = scoreRecordInt(record, 0x18);
     
     
     
     
    if (stateMask & 0x00000008u) teamInt(t1, 0x18) = scoreRecordInt(record, 0x1C);
    if (stateMask & 0x00000010u)
    {
        teamInt(t1, 0x20) = scoreRecordInt(record, 0x20);
        teamInt(t1, 0x3C) = scoreRecordInt(record, 0x3C);
    }
    if (stateMask & 0x00000020u) teamInt(t1, 0x24) = scoreRecordInt(record, 0x24);
    if (stateMask & 0x00000040u) teamInt(t1, 0x28) = scoreRecordInt(record, 0x28);
    if (stateMask & 0x00000080u) teamInt(t1, 0x2C) = scoreRecordInt(record, 0x2C);
    if (stateMask & 0x00000100u) teamInt(t1, 0x30) = scoreRecordInt(record, 0x30);
    if (stateMask & 0x00000200u) teamInt(t1, 0x34) = scoreRecordInt(record, 0x34);
    if (stateMask & 0x00000400u)
    {
        m_teamScores[0].setTickets(scoreRecordInt(record, 0x44));
        m_teamScores[0].setTicketBleed(record[0x50] != 0);
        m_teamScores[0].setTicketState(scoreRecordInt(record, 0x4C));
    }
    if (stateMask & 0x00000800u) teamInt(t1, 0x88) = scoreRecordInt(record, 0x48);    

    if (stateMask & 0x00001000u) teamInt(t2, 0x04) = scoreRecordInt(record, 0x54);
    if (stateMask & 0x00002000u) teamInt(t2, 0x08) = scoreRecordInt(record, 0x58);
    if (stateMask & 0x02000000u)
    {
        teamInt(t2, 0x0C) = scoreRecordInt(record, 0x5C);
        teamInt(t2, 0x40) = scoreRecordInt(record, 0x90);
    }
    if (stateMask & 0x08000000u) teamInt(t2, 0x10) = scoreRecordInt(record, 0x60);
    if (stateMask & 0x20000000u) teamInt(t2, 0x14) = scoreRecordInt(record, 0x64);
    if (stateMask & 0x00004000u) teamInt(t2, 0x18) = scoreRecordInt(record, 0x68);
     
    if (stateMask & 0x00008000u) teamInt(t2, 0x18) = scoreRecordInt(record, 0x6C);
    if (stateMask & 0x00010000u)
    {
        teamInt(t2, 0x20) = scoreRecordInt(record, 0x70);
        teamInt(t2, 0x3C) = scoreRecordInt(record, 0x8C);
    }
    if (stateMask & 0x00020000u) teamInt(t2, 0x24) = scoreRecordInt(record, 0x74);
    if (stateMask & 0x00040000u) teamInt(t2, 0x28) = scoreRecordInt(record, 0x78);
    if (stateMask & 0x00080000u) teamInt(t2, 0x2C) = scoreRecordInt(record, 0x7C);
    if (stateMask & 0x00100000u) teamInt(t2, 0x30) = scoreRecordInt(record, 0x80);
    if (stateMask & 0x00200000u) teamInt(t2, 0x34) = scoreRecordInt(record, 0x84);
    if (stateMask & 0x00400000u)
    {
        m_teamScores[1].setTickets(scoreRecordInt(record, 0x94));
        m_teamScores[1].setTicketBleed(record[0xA0] != 0);
        m_teamScores[1].setTicketState(scoreRecordInt(record, 0x9C));
    }
    if (stateMask & 0x00800000u) teamInt(t2, 0x88) = scoreRecordInt(record, 0x98);

    if (stateMask & 0x40000000u)
        m_winner = record[0x00];                      
    if (stateMask & 0x80000000u)
    {
        m_victoryType   = record[0x01];               
        teamInt(t1, 0x38) = scoreRecordInt(record, 0x38);    
        teamInt(t2, 0x38) = scoreRecordInt(record, 0x88);    
    }
}
void ScoreManager::forceSetWinner(unsigned char winner)  { m_winner = winner; }            
unsigned int ScoreManager::getMinimumBitSize() const
{
    return 40;
}
int ScoreManager::getDeath()                  { return m_death; }                   
int ScoreManager::getKill()                   { return m_kill; }                    
int ScoreManager::getAssistKill()             { return m_assistKill; }              
int ScoreManager::getInDirectKill()           { return m_inDirectKill; }            
int ScoreManager::getTK()                     { return m_TK; }                      
int ScoreManager::getHeal()                   { return m_heal; }                    
int ScoreManager::getSoldierRevive()          { return m_soldierRevive; }           
int ScoreManager::getRepair()                 { return m_repair; }                  
int ScoreManager::getAmmo()                   { return m_ammo; }                    
int ScoreManager::getVehicleRevive()          { return m_vehicleRevive; }           

 
int ScoreManager::getFlagCapture()            { return m_flagCapture; }             
int ScoreManager::getFlagReturn()             { return m_flagReturn; }              
int ScoreManager::getControlPointCapture()    { return m_controlPointCapture; }     
int ScoreManager::getObjective()              { return m_objective; }               
int ScoreManager::getDriverPassenger()        { return m_driverPassenger; }         

 
 
int ScoreManager::getTeamDamage()             { return m_teamDamage; }              

 
 
 
int ScoreManager::getTeamVehicleDamage()      { return m_teamVehicleDamage; }       

 
 
float ScoreManager::getHealScoreLimit()          { return m_healScoreLimit; }           

 
 
 
 
float ScoreManager::getRepairScoreLimit()        { return m_repairScoreLimit; }         

 
 
 
 
float ScoreManager::getAmmoScoreLimit()          { return m_ammoScoreLimit; }           

float ScoreManager::getTeamDamageLimit()         { return m_teamDamageLimit; }          

 
float ScoreManager::getTeamVehicleDamageLimit()  { return m_teamVehicleDamageLimit; }   

}  
}  
}  

namespace dice {
namespace hfe {
namespace world {

 
void ScoreManager::addRef()
{
    ++m_refCount;
}

int ScoreManager::getRef()
{
    return m_refCount;
}

int ScoreManager::release()
{
     
    int remaining = m_refCount; --remaining; m_refCount = remaining;

    if (remaining == 0)
        delete this;

    return remaining;
}

void* ScoreManager::queryInterface(unsigned int iid) const
/* RECON: different 33:62483 */ {
     
    if (iid == IID_IBase || iid == 0xC4B8)
        return static_cast<IScoreManager*>(const_cast<ScoreManager*>(this));

     
     
    if (iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(const_cast<ScoreManager*>(this));

    return 0;
}

 
static int stub_42(int*) /* RECON: stub */ { int a[40]; stub_42(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_42(a); } return x+y+z; }  
ScoreManager::ScoreManager()
    : m_refCount(1)
    , m_death(0)
    , m_kill(2)
    , m_assistKill(1)
    , m_inDirectKill(1)
    , m_TK(-4)
    , m_heal(1)
    , m_soldierRevive(2)
    , m_repair(1)
    , m_vehicleRevive(2)
    , m_ammo(1)
    , m_flagCapture(5)
    , m_flagReturn(2)
    , m_controlPointCapture(4)
    , m_objective(5)
    , m_driverPassenger(1)
    , m_teamDamage(-2)
    , m_teamVehicleDamage(-1)
    , m_healScoreLimit(100.0f)
    , m_repairScoreLimit(100.0f)
    , m_ammoScoreLimit(100.0f)
    , m_teamDamageLimit(50.0f)
    , m_teamVehicleDamageLimit(25.0f)
    , m_winner(0)
    , m_victoryType(4)
    , m_scoreBuffer(0)
{
#if defined(_M_IX86)
#if DEDICATED
    
    
#else
    
    
#endif
#endif
    m_teamScores[0].m_teamId = 1;
    m_teamScores[1].m_teamId = 2;
}

 
 
ScoreManager::~ScoreManager()
{
    removeAll();
    if (m_scoreBuffer)
        delete[] m_scoreBuffer;
}

 
static int stub_44(int*) /* RECON: stub 33:45475 */ { int a[40]; a[0] = 0; stub_44(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_44(a); } return x+y+z; }  
TeamScore* ScoreManager::getTeamScore(unsigned int teamId)
{
    if (teamId - 1 > 1)
    {
         
        Debug(DEBUGTYPE_7, "Game/GameLogic/ScoreSystem/ScoreManager.cpp", 222, "")
            << "TBM: Incorrect team number " << teamId;
    }

     
     
    return reinterpret_cast<TeamScore*>(
        reinterpret_cast<char*>(&m_teamScores[0]) - 148 + 148 * static_cast<int>(teamId));
}

 
 
void ScoreManager::setWinner(unsigned char w)
{
    if (gameLogic->getGameStatus() == GameStatus_EndGame)
        return;
    if (gameLogic->getGameStatus() == GameStatus_Restart)
        return;
    m_winner = w;                                                           
    if (static_cast<unsigned char>(w - 1) <= 1)                             
    {
        TeamScore* teams = &m_teamScores[0];
        ++teams[w - 1].m_roundsWon;
    }
}
void ScoreManager::setVictoryType(unsigned char t) { m_victoryType = t; }
void ScoreManager::reset()
{
    m_teamScores[0].reset();
    m_teamScores[1].reset();
    m_victoryType = 4;                            
    m_winner      = 0;                            
}
int ScoreManager::getWinner()      { return m_winner; }
int ScoreManager::getVictoryType() { return m_victoryType; }
void ScoreManager::setDeath(int v)               { m_death = v; }
void ScoreManager::setKill(int v)                { m_kill = v; }
void ScoreManager::setAssistKill(int v)          { m_assistKill = v; }
void ScoreManager::setInDirectKill(int v)        { m_inDirectKill = v; }
void ScoreManager::setTK(int v)                  { m_TK = v; }
 
 
void ScoreManager::setHeal(int v)                { m_heal = v; }
void ScoreManager::setSoldierRevive(int v)       { m_soldierRevive = v; }
void ScoreManager::setRepair(int v)              { m_repair = v; }
void ScoreManager::setAmmo(int v)                { m_ammo = v; }
void ScoreManager::setVehicleRevive(int v)       { m_vehicleRevive = v; }
void ScoreManager::setFlagCapture(int v)         { m_flagCapture = v; }
void ScoreManager::setFlagReturn(int v)          { m_flagReturn = v; }

void ScoreManager::setControlPointCapture(int v) { m_controlPointCapture = v; }
void ScoreManager::setObjective(int v)           { m_objective = v; }
void ScoreManager::setDriverPassenger(int v)     { m_driverPassenger = v; }
void ScoreManager::setTeamDamage(int v)          { m_teamDamage = v; }
void ScoreManager::setTeamVehicleDamage(int v)   { m_teamVehicleDamage = v; }

 
void ScoreManager::setHealScoreLimit(float v)         { m_healScoreLimit = v; }
void ScoreManager::setRepairScoreLimit(float v)       { m_repairScoreLimit = v; }

 
void ScoreManager::setAmmoScoreLimit(float v)         { m_ammoScoreLimit = v; }

 
 
 
void ScoreManager::setTeamDamageLimit(float v)        { m_teamDamageLimit = v; }

 
 
 
void ScoreManager::setTeamVehicleDamageLimit(float v) { m_teamVehicleDamageLimit = v; }


 
static int stub_72(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_72(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_72(a); } return x+y+z; }  
IBase* ScoreManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    ScoreManager* self = new ScoreManager();

    void* itf = self->queryInterface(iid);
    if (itf == 0)
        self->release();

    return static_cast<IBase*>(itf);
}

}  

}  
}  

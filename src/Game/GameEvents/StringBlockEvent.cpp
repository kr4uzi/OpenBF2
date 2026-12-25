/* RECON: partial 33:487 */ #line 1 "Game/GameEvents/StringBlockEvent.cpp"
#include "../../IO/Input/Input.h"
#include <iostream>
#include "StringBlockEvent.h"

#include <cstring>

#include "../IGame.h"
#include "../IGameClient.h"
#include "../IGameServer.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../IO/BitStream.h"
#include "../Common/IClientConnection.h"
#include "../Common/StringManager.h"
namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
const int GEStringBlock = 15;

namespace {
void dispatchToStringManager(IClientConnection* connection, bool newString,
                             unsigned char stringSize,
                             void* data, unsigned char dataSize, bool trustSenderId)
/* RECON: unverified */ {
    StringManager* manager = connection->getStringManager();
    if (newString)
        manager->newStringDataBlock(stringSize);
    else
        manager->addStringDataChunk(data, dataSize, trustSenderId);
}
}
static int stub_1(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }
StringBlockEvent::StringBlockEvent(void* data, unsigned char size)
    : GameEvent()
/* RECON: different 33:42293 */ {
    if (size > MAX_CHUNK_SIZE)
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/StringBlockEvent.cpp", 26, "")
            << " Data out of range";
    }

    m_newString = false;
    m_dataSize  = size;
    memcpy(m_dataBuffer, data, size);
}

StringBlockEvent::StringBlockEvent(unsigned char stringSize)
    : GameEvent()
    , m_newString(true)
    , m_stringSize(stringSize)
    , m_dataSize(0)
/* RECON: unverified */ {
}

StringBlockEvent::StringBlockEvent()
    : GameEvent()
    , m_newString(false)
    , m_stringSize(0)
    , m_dataSize(0)
/* RECON: unverified */ {
    memset(m_dataBuffer, 0, MAX_CHUNK_SIZE);
}

/* RECON_SIMILAR 33:37296 -> 33:60446 dice::hfe::DataBlockEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/DataBlockEvent.cpp [41/66] */
bool StringBlockEvent::deSerialize(io::BitStream* stream)
{
    struct BitReader
    {
        static bool readBool(io::BitStream* s)
        {
            int value = 0;
            s->readBits(&value, 1);
            return value == 1;
        }
        static int readInt(io::BitStream* s, unsigned int bits)
        {
            int value = 0;
            s->readBits(&value, bits);
            return value;
        }
    };

    m_newString = BitReader::readBool(stream);

    if (m_newString)
    {
        m_stringSize = BitReader::readInt(stream, 8);
    }
    else
    {
        m_dataSize = BitReader::readInt(stream, 8);
        stream->readBits(m_dataBuffer, m_dataSize * 8);
    }

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} 

/* RECON_SIMILAR 33:33376 -> 33:64014 dice::hfe::DataBlockEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/DataBlockEvent.cpp [59/99] */
bool StringBlockEvent::serialize(io::BitStream* stream)
/* RECON: different 33:33376 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int newString = m_newString ? 1 : 0;
    stream->writeBits(&newString, 1);

    if (m_newString)
    {
        int stringSize = m_stringSize;
        stream->writeBits(&stringSize, 8);
    }
    else
    {
        int dataSize = m_dataSize;
        stream->writeBits(&dataSize, 8);
        stream->writeBits(m_dataBuffer, static_cast<unsigned int>(m_dataSize) * 8);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} 
void StringBlockEvent::executeClient()
/* RECON: different 33:46657 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (!gameClient)
        return;

    IClientConnection* connection = gameClient->getConnection();
    if (!connection)
        return;

    dispatchToStringManager(connection, m_newString, m_stringSize,
                            m_dataBuffer, m_dataSize, true);
} 
bool StringBlockEvent::executeServer(int connectionId)
/* RECON: different 33:40869 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    IClientConnection* connection = server->getConnection(connectionId);
    if (!connection)
        return true;

    dispatchToStringManager(connection, m_newString, m_stringSize,
                            m_dataBuffer, m_dataSize, false);
    return true;
} 
}
}

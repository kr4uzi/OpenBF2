/* RECON: partial 33:237 */ #line 1 "Game/GameEvents/DataBlockEvent.cpp"
#include "../../IO/Input/Input.h"
#include <iostream>
#include "DataBlockEvent.h"

#include <cstring>

#include "../IGame.h"
#include "../IGameClient.h"
#include "../IGameServer.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../IO/BitStream.h"
#include "../Common/IClientConnection.h"
#include "../Common/DataBlockManager.h"
namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
const int GEDataBlock = 4;

namespace {
void dispatchToDataBlockManager(IClientConnection* connection, bool isNewBlock,
                                unsigned int blockEventId, unsigned int blockLength,
                                void* data, unsigned char size)
/* RECON: unverified */ {
    if (isNewBlock)
    {
        DataBlockManager* manager = connection->getDataBlockManager();
        manager->newDataBlock(blockEventId, blockLength);
    }
    else
    {
        DataBlockManager* manager = connection->getDataBlockManager();
        manager->addDataChunk(data, size);
    }
}
}

DataBlockEvent::DataBlockEvent(void* data, unsigned int size)
    : GameEvent()
    , m_blockEventId(0)
    , m_blockLength(0)
/* RECON: different 33:47409 33:57350 */ {
    if (size > MAX_CHUNK_SIZE)
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/DataBlockEvent.cpp", 26, "")
            << " Data out of range";
    }

    m_isNewBlock = false;
    m_size = static_cast<unsigned char>(size);
    memcpy(m_data, data, size);
}

DataBlockEvent::DataBlockEvent(unsigned int blockEventId, unsigned int blockLength)
    : GameEvent()
    , m_isNewBlock(true)
    , m_blockEventId(blockEventId)
    , m_blockLength(blockLength)
    , m_size(0)
/* RECON: unverified */ {
}

DataBlockEvent::DataBlockEvent()
    : GameEvent()
    , m_isNewBlock(false)
    , m_blockEventId(0)
    , m_blockLength(0)
    , m_size(0)
/* RECON: unverified */ {
    memset(m_data, 0, MAX_CHUNK_SIZE);
}
static int stub_4(int*) /* RECON: stub 33:57350 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_4(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_4(a); } return x+y+z; }
/* RECON_SIMILAR 33:60446 -> 33:37296 dice::hfe::StringBlockEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/StringBlockEvent.cpp [41/66] */
bool DataBlockEvent::deSerialize(io::BitStream* stream)
{
    struct Reader
    {
        static bool readBool(io::BitStream* s)
        {
            int v = 0;
            s->readBits(&v, 1);
            return v == 1;
        }
        static unsigned int readUInt(io::BitStream* s, unsigned int bits)
        {
            unsigned int v = 0;
            s->readBits(&v, bits);
            return v;
        }
    };

    m_isNewBlock = Reader::readBool(stream);

    if (m_isNewBlock)
    {
        m_blockEventId = Reader::readUInt(stream, 32);
        m_blockLength = Reader::readUInt(stream, 32);
    }
    else
    {
        m_size = Reader::readUInt(stream, 8);
        stream->readBits(m_data, m_size * 8);
    }

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} 

/* RECON_SIMILAR 33:64014 -> 33:33376 dice::hfe::StringBlockEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/StringBlockEvent.cpp [59/99] */
bool DataBlockEvent::serialize(io::BitStream* stream)
/* RECON: different 33:64014 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int isNewBlock = m_isNewBlock ? 1 : 0;
    stream->writeBits(&isNewBlock, 1);

    if (m_isNewBlock)
    {
        int blockEventId = static_cast<int>(m_blockEventId);
        stream->writeBits(&blockEventId, 32);

        int blockLength = static_cast<int>(m_blockLength);
        stream->writeBits(&blockLength, 32);
    }
    else
    {
        int size = m_size;
        stream->writeBits(&size, 8);
        stream->writeBits(m_data, static_cast<unsigned int>(m_size) * 8);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} 
void DataBlockEvent::executeClient()
/* RECON: different 33:42946 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (!gameClient)
        return;

    IClientConnection* connection = gameClient->getConnection();
    if (!connection)
        return;

    dispatchToDataBlockManager(connection, m_isNewBlock,
                               m_blockEventId, m_blockLength, m_data, m_size);
} 
bool DataBlockEvent::executeServer(int connectionId)
/* RECON: different 33:48371 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    IClientConnection* connection = server->getConnection(connectionId);
    if (!connection)
        return true;

    dispatchToDataBlockManager(connection, m_isNewBlock,
                               m_blockEventId, m_blockLength, m_data, m_size);
    return true;
} 
}
}

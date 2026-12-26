/* RECON: partial 33:493 */ #line 1 "Game/GameEvents/StringManagerEvent.cpp"
#include <iostream>
#line 1
#include "StringManagerEvent.h"

#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"
#include "../../IO/BitStream.h"
#include "../../IO/Localization/ExcelLexicon.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../IGameServer.h"
#include "../IGameLogic.h"
#include "../Common/IClientConnection.h"
#include "../Main/Game.h"
#include "../Objects/IPlayer.h"

#include <algorithm>
#include <cstring>

namespace dice { namespace hfe {

 
StringManagerEvent::StringManagerEvent() : GameEvent() {}

static inline unsigned int minLength(unsigned int a, unsigned int b)
/* RECON: unverified */ {
    return a > b ? b : a;
}

 
StringManagerEvent::StringManagerEvent(const std::string& text, SayTarget target,
                                     int recipient, bool flag5C, bool flag5D)
    : GameEvent(), m_target(target), m_recipient(recipient)
/* RECON: different 33:19915 33:65101 */ {
    char buffer[320];
    m_length = minLength(63, std::strlen(text.c_str()));
    std::strncpy(m_text, text.c_str(), m_length);
    m_text[m_length] = 0;
    m_flag5C = flag5C;
    m_flag5D = flag5D;
}

 
bool StringManagerEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:47448 */ {
    int target = 0;
    stream->readBits(&target, 1);
    switch (target) {
    case 1:
        m_target = SayTargetTeam;
        break;
    default:
        m_target = SayTargetAll;
        break;
    }
    unsigned int length = 0;
    stream->readBits(&length, 6);
    m_length = length;
    if (stream->readBits(m_text, length * 8)) {
        m_text[m_length] = 0;
        int hasRecipient = 0;
        stream->readBits(&hasRecipient, 1);
        if (hasRecipient == 1) {
            int recipient = 0;
            stream->readBits(&recipient, 8);
            m_recipient = recipient;
        } else {
            m_recipient = -1;
        }
        int flag5C = 0;
        stream->readBits(&flag5C, 1);
        m_flag5C = flag5C == 1;
        int flag5D = 0;
        stream->readBits(&flag5D, 1);
        m_flag5D = flag5D == 1;
        if (!stream->m_error)
            return true;
    }
    stream->clearError();
    return false;
}

 
bool StringManagerEvent::serialize(io::BitStream* stream)
/* RECON: different 33:46509 */ {
    io::BSPosition* cache = reinterpret_cast<io::BSPosition*>(&stream->m_dword3C);
    stream->m_byte38 = true;
    cache->m_position = stream->getBitPosition();
    cache->m_readWriteSwitch = stream->m_readWriteSwitch;
    stream->m_lengthCache = stream->m_highWaterBits;
    stream->writeBool(m_target == SayTargetTeam);
    stream->writeUnsigned(m_length, 6);
    stream->writeBits(m_text, m_length * 8);
    const bool hasRecipient = m_recipient != -1;
    stream->writeBool(hasRecipient);
    if (hasRecipient)
        stream->writeUnsigned(m_recipient, 8);
    stream->writeBool(m_flag5C);
    stream->writeBool(m_flag5D);
    if (!stream->m_error) {
        stream->m_byte38 = false;
        return true;
    }
    stream->clearError();
    stream->setPosition(*cache);
    stream->m_byte38 = false;
    stream->clearError();
    stream->m_highWaterBits = stream->m_lengthCache;
    return false;
}

 
bool StringManagerEvent::executeServer(int connectionId)
/* RECON: unverified 33:18143 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;
    const bool all = m_target == SayTargetAll;
    const bool flag5C = m_flag5C;
    const bool flag5D = m_flag5D;
    std::wstring formatted;
    world::IPlayer* local = world::playerManager->getLocalHumanPlayer();
    if (!flag5C && !flag5D) {
        if (connectionId != -1) {
            IClientConnection* connection = server->getConnection(connectionId);
            if (connection && connection->getPlayer()) {
                connection->getPlayer();
                connection->getPlayer()->getIsAlive();
                const int team = connection->getPlayer()->getTeam();
                if (all) {
                    std::wstring suffix = L" [" +
                        static_cast<io::ILexicon*>(io::lexicon)->getString(gameLogic->getTeamName(team));
                    suffix.append(L"]: ");
                    const std::wstring message = makeWide(std::string(m_text));
                    const std::wstring name = makeWide(connection->getPlayer()->getName());
                    formatted = name + suffix + message;
                } else {
                    const std::wstring message = makeWide(std::string(m_text));
                    const std::wstring name = makeWide(connection->getPlayer()->getName());
                    std::wstring prefix(name);
                    prefix.append(L": ");
                    formatted = prefix + message;
                }
            }
        }
        if (formatted.empty() && local)
            local->getId();
    }
    return true;
}

 
void StringManagerEvent::executeClient() /* RECON: different 33:13917 */ {}

 
StringManagerEvent::~StringManagerEvent() /* RECON: unverified */ {}

 
int StringManagerEvent::getType() const { return 0; }

} }
static int stub_end(int*) /* RECON: stub 33:498 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:37681 dice::hfe::io::BitStream::setPosition */

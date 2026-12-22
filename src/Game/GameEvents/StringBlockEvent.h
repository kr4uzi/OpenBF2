/* RECON: partial */ #line 1 "Game/GameEvents/StringBlockEvent.h"
#ifndef GAME_GAMEEVENTS_STRINGBLOCKEVENT_H
#define GAME_GAMEEVENTS_STRINGBLOCKEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEStringBlock;

class StringBlockEvent : public GameEvent
{
public:
    enum { MAX_CHUNK_SIZE = 63 };

    StringBlockEvent(void* data, unsigned char size);
    StringBlockEvent();

    explicit StringBlockEvent(unsigned char stringSize);
    virtual ~StringBlockEvent() /* RECON: different 33:39145 33:66299 */ {}

    virtual int getType() const { return GEStringBlock; }
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      bool          m_newString;
      unsigned char m_stringSize;
      unsigned char m_dataSize;
      unsigned char m_dataBuffer[MAX_CHUNK_SIZE];
};

}
}

#endif

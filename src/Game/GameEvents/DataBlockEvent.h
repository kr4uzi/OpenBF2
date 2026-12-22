/* RECON: partial */ #line 1 "Game/GameEvents/DataBlockEvent.h"
#ifndef GAME_GAMEEVENTS_DATABLOCKEVENT_H
#define GAME_GAMEEVENTS_DATABLOCKEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

extern const int GEDataBlock;

class DataBlockEvent : public GameEvent
{
public:
    enum { MAX_CHUNK_SIZE = 63 };

    DataBlockEvent(void* data, unsigned int size);
    DataBlockEvent();

    DataBlockEvent(unsigned int blockEventId, unsigned int blockLength);
    virtual ~DataBlockEvent() /* RECON: different 33:44448 33:60611 */ {}

    virtual int getType() const { return GEDataBlock; }
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      bool          m_isNewBlock;

      unsigned int  m_blockEventId;
      unsigned int  m_blockLength;
      unsigned char m_size;
      unsigned char m_data[MAX_CHUNK_SIZE];
};

}
}

#endif

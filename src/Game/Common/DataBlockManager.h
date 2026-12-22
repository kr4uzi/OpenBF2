#line 1 "Game/Common/DataBlockManager.h"
 
 
 
 

#ifndef GAME_COMMON_DATABLOCKMANAGER_H      
#define GAME_COMMON_DATABLOCKMANAGER_H

#include <deque>

#include "../../Core/EventManager.h"        

namespace dice {
namespace hfe {

class GameEventManager;

 
 
struct DataBlock
{
      unsigned int   m_blockEventId;
      unsigned int   m_size;
      unsigned int   m_position;
      unsigned char* m_data;
};

 
 
class DataBlockReadyEvent : public EventNode
{
public:
    DataBlockReadyEvent(int connectionId, unsigned int blockEventId,
                        unsigned int size, unsigned char* data);
    virtual ~DataBlockReadyEvent();
    virtual int getType() const;                              

      int            m_connectionId;
      unsigned int   m_blockEventId;
      unsigned int   m_size;
      unsigned char* m_data;
};

 
 
 
class DataBlockManager
{
public:
     
     
     
     
     
     
    enum { MAX_RECEIVE_SIZE = 0x100000 };

    DataBlockManager(GameEventManager* gameEvents, bool isRecording);

     
    virtual bool enqueueDataBlock(unsigned int blockEventId,
                                  const void* data, int size);          
    virtual void update();                                              
    virtual bool newDataBlock(unsigned int blockEventId,
                              unsigned int size);                       
    virtual bool addDataChunk(void* chunk, int size);                   

    virtual ~DataBlockManager();

public:
      std::deque<DataBlock*> m_pending;
      DataBlock*             m_sending;
      DataBlock*             m_receiving;
      GameEventManager*      m_gameEvents;
      bool                   m_isRecording;
};

}  
}  

#endif  

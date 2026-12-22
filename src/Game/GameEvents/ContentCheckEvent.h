/* RECON: partial */ #line 1 "Game/GameEvents/ContentCheckEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_CONTENTCHECKEVENT_H      
#define GAME_GAMEEVENTS_CONTENTCHECKEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

} }                                               
#include "../../IO/ChecksumContext.h"             
                                                  
                                                  
namespace dice { namespace hfe {

class ContentCheckEvent : public GameEvent                    
{
public:
    enum { HASH_SIZE = 16 };

    explicit ContentCheckEvent(const io::ChecksumContext* context);
    ContentCheckEvent();                                      
    virtual ~ContentCheckEvent() /* RECON: different 33:44976 33:50056 */ {}

    virtual int  getType() const;                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     

protected:
      unsigned char m_miscHash[HASH_SIZE];
      unsigned char m_archiveHash[HASH_SIZE];
      unsigned char m_levelHash[HASH_SIZE];
};

}  
}  

#endif  

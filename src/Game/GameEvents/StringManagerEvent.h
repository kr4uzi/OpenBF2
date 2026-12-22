#line 1 "Game/GameEvents/StringManagerEvent.h"
 
 
#ifndef GAME_GAMEEVENTS_STRINGMANAGEREVENT_H
#define GAME_GAMEEVENTS_STRINGMANAGEREVENT_H

#include "../Common/GameEvent.h"

namespace dice { namespace hfe {

 

#ifndef ENUMDEF_SayTarget
#define ENUMDEF_SayTarget
enum SayTarget { SayTargetAll = 0, SayTargetTeam = 1 };
#endif


class StringManagerEvent : public GameEvent
{
public:
    StringManagerEvent();
    StringManagerEvent(const std::string& text, SayTarget target, int recipient,
                       bool flag5C, bool flag5D);
    virtual ~StringManagerEvent();
    virtual int getType() const;
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     
     
    SayTarget m_target;          
    char m_text[64];             
    char m_unused50[4];          
    unsigned int m_length;       
    int m_recipient;             
    bool m_flag5C;               
    bool m_flag5D;               
};

} }
#endif

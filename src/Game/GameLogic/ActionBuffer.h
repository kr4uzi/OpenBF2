#ifndef GAME_GAMELOGIC_ACTIONBUFFER_H
#define GAME_GAMELOGIC_ACTIONBUFFER_H

#include <list>

#include "../Common/PlayerAction.h"

namespace dice {
namespace hfe {

class ActionBufferEntry
{
public:
    PlayerAction m_action;
};

class ActionBuffer
{
public:
    ActionBuffer();
    ~ActionBuffer();

    ActionBufferEntry* add(const PlayerAction& action);

    void removeOlderThanIndex(int index);
    void clear(int index);
    int  size() const;
    bool pushBack(PlayerAction& action);

    void popFront()
    {
        if (!m_entries.empty())
        {
            m_currentInputIndex = m_entries.front().m_action.m_inputIndex;
            m_current = m_entries.front().m_action;
        }
        if (!m_entries.empty())
            m_entries.pop_front();
    }

    std::list<ActionBufferEntry> m_entries;
    int          m_lastInputIndex;
    int          m_currentInputIndex;
    PlayerAction m_current;

    int          m_replayCount;
};

}
}

#endif

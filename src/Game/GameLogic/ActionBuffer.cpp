#include <iostream>
#include "ActionBuffer.h"
#include "../../IO/Input/PlayerInput.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
static inline void resetPlayerInput(io::PlayerInput& input)
{
    input.mappingFlags = 0;
    input.dword0 = 0;
    input.dword1 = 0;
    input.flag = 0;
    for (unsigned int i = 0; i < 64; ++i)
        input.inputs[i] = 0.0f;
}

ActionBuffer::ActionBuffer()
    : m_lastInputIndex(0)
    , m_currentInputIndex(-1)
    , m_replayCount(0)
{
    clear(0);

    m_current.m_inputIndex = -1;

    io::PlayerInput input;
    resetPlayerInput(input);
    m_current.set(input);
}

ActionBuffer::~ActionBuffer()
{
    clear(0);
}

ActionBufferEntry* ActionBuffer::add(const PlayerAction& action)
/* recon:slot_33_49812 */ {
    ActionBufferEntry entry;
    entry.m_action = action;
    entry.m_action.m_inputIndex = m_lastInputIndex;
    ++m_lastInputIndex;

    m_entries.push_back(entry);

    return &m_entries.back();
} /* end:slot_33_49812 */

void ActionBuffer::removeOlderThanIndex(int index)
/* recon:slot_33_34358 */ {
    if (!m_entries.empty() && index < m_entries.front().m_action.m_inputIndex)
        return;
    while (!m_entries.empty())
    {
        if (m_entries.front().m_action.m_inputIndex == index)
            break;
        m_entries.pop_front();
    }
} /* end:slot_33_34358 */

void ActionBuffer::clear(int index)
/* recon:slot_33_24738 */ {
    m_entries.clear();

    m_lastInputIndex       = index;
    m_currentInputIndex    = index;
    m_current.m_inputIndex = index;

    io::PlayerInput input;
    resetPlayerInput(input);
    m_current.set(input);
} /* end:slot_33_24738 */

int ActionBuffer::size() const
/* recon:slot_33_45664 */ {
    return static_cast<int>(m_entries.size());
} /* end:slot_33_45664 */

bool ActionBuffer::pushBack(PlayerAction& action)
/* recon:slot_33_46565 */ {
    ActionBufferEntry entry;
    entry.m_action = action;

    m_entries.push_back(entry);

    m_lastInputIndex = action.m_inputIndex;
    return true;
} /* end:slot_33_46565 */
}
}

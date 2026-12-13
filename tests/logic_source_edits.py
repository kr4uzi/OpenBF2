"""Source hypotheses for the complete ActionBuffer and Vote discovery units."""
import re


def _edit(text, old, new, count=1):
    if text.count(old) != count:
        raise ValueError('unexpected discovery source at '+repr(old))
    return text.replace(old, new)


def apply(sources):
    # The action ends in a byte load/store at +24. Natural tail padding keeps
    # sizeof(PlayerAction) at 28 without declaring three more data members.
    action = 'Game/Common/PlayerAction.h'
    sources[action] = _edit(sources[action],
                            '    /* +0x19 */ unsigned char  m_pad19[3];   // to 0x1C\n', '')
    buffer = 'Game/GameLogic/ActionBuffer.cpp'
    text, count = re.subn(r'    io::PlayerInput input;\n.*?    m_current.set\(input\);',
                          '''    io::PlayerInput input;
    resetPlayerInput(input);
    m_current.set(input);''', sources[buffer], flags=re.S)
    if count != 2:
        raise ValueError('expected two neutral action resets')
    text = _edit(text, 'namespace hfe {', '''namespace hfe {

static inline void resetPlayerInput(io::PlayerInput& input)
{
    input.mappingFlags = 0;
    input.dword0 = 0;
    input.dword1 = 0;
    input.flag = 0;
    for (unsigned int i = 0; i < 64; ++i)
        input.inputs[i] = 0.0f;
}''')
    text = _edit(text, 'm_entries.insert(m_entries.end(), entry);',
                 'm_entries.push_back(entry);', 2)
    text = _edit(text, '    if (m_entries.empty() || index >= m_entries.front().m_action.m_inputIndex)\n'
                 '    {\n'
                 '        while (!m_entries.empty() && m_entries.front().m_action.m_inputIndex != index)\n'
                 '            m_entries.pop_front();\n'
                 '    }', '''    if (!m_entries.empty() && index < m_entries.front().m_action.m_inputIndex)
        return;
    while (!m_entries.empty())
    {
        if (m_entries.front().m_action.m_inputIndex == index)
            break;
        m_entries.pop_front();
    }''')
    sources[buffer] = text

    vote = 'Game/GameServer/Vote.cpp'
    # The original initializer is 0x3f2aaa9f.
    text = _edit(sources[vote], 'm_majority(0.6666667f)', 'm_majority(0.666666f)')
    text = _edit(text, '    if (m_inProgress)\n        return !voteInProgress();\n    return false;',
                 '    return m_inProgress && !voteInProgress();')
    text = _edit(text, 'std::pair<const int, int>(playerId, option)', 'std::make_pair(playerId, option)')
    # Both growth and shrinkage are present twice before the map walk.
    text = _edit(text, '''    m_voteCounts.assign((size_t)(m_maxOption - m_minOption + 1), 0);
    for (std::map<int, int>::iterator it = m_playerVotes.begin(); it != m_playerVotes.end(); ++it)''',
                 '''    std::map<int, int>::iterator it;
    m_voteCounts.resize(0);
    m_voteCounts.resize(m_maxOption - m_minOption + 1);
    for (it = m_playerVotes.begin(); it != m_playerVotes.end(); ++it)''')
    sources[vote] = text

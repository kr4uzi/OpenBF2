/* RECON: partial 33:2874 */ #line 1 "Game/Persistence/KeyParser.cpp"
 
#include "KeyParser.h"
#include "SimpleTokenizer.h"
#include "../../Core/StringUtil.h"
#include <cstdlib>

namespace dice { namespace hfe {

SimpleTokenizer::SimpleTokenizer(const std::string& text, const std::string& delimiters)
    : m_delimiters(), m_position(0)
{
    init(text, delimiters);
}
void SimpleTokenizer::init(const std::string& text, const std::string& delimiters)
{
    m_position = 0;
    m_text = text;
    for (unsigned int i = 0; i < delimiters.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(delimiters[i]);
        m_delimiters.set(c);
    }
}
SimpleTokenizer::~SimpleTokenizer() {}
bool SimpleTokenizer::next(std::string& token)
{
    token.clear();
    while (m_position < m_text.size() && m_delimiters[static_cast<unsigned char>(m_text[m_position])])
        ++m_position;
    const unsigned int start = m_position;
    if (start >= m_text.size())
        return false;
    while (m_position < m_text.size() && !m_delimiters[static_cast<unsigned char>(m_text[m_position])])
        ++m_position;
    token = mid(m_text, start, m_position - start);
    return true;
}

std::string SimpleTokenizer::mid(const std::string& text, unsigned long start, unsigned long count) const
{
    return text.substr(start, count);
}

KeyMap::KeyMap() {}
KeyMap::~KeyMap() {}
KeyMap::Key* KeyMap::findKey(const std::string& name)
/* RECON: different 33:15791 */ {
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    for (unsigned int i = 0; i < m_keys.size(); ++i)
        if (compareIgnoreCase(m_keys[i].key, name) == 0)
            return &m_keys[i];
    return 0;
}
KeyMap::Key* KeyMap::getKey(unsigned int index)
{
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    return index < m_keys.size() ? &m_keys[index] : 0;
}
void KeyMap::addKey(const Key& key) { m_keys.push_back(key); }
void KeyMap::clear() { m_keys.clear(); }
unsigned int KeyMap::getNumKeys() const { return static_cast<unsigned int>(m_keys.size()); }

KeyParser::KeyParser() {}
KeyParser::~KeyParser() {}
void KeyParser::clear() { m_keyMaps.clear(); }
bool KeyParser::parse(const std::string& text, Type type, void* metadata)
/* RECON: different 33:41504 */ {
    SimpleTokenizer tokenizer(text, "\t\n");
    std::string token;
    tokenizer.next(token);
    if (token != "O")
        return false;
    int* numbers = static_cast<int*>(metadata);
    if (type == Unlocks)
    {
        for (int i = 0; i < 13; ++i)
            tokenizer.next(token);
        if (numbers)
            numbers[0] = std::atoi(token.c_str());
        tokenizer.next(token);
        if (numbers)
            numbers[1] = std::atoi(token.c_str());
    }
    else if (type == Type2)
    {
        for (int i = 0; i < 5; ++i)
            tokenizer.next(token);
        if (numbers)
            numbers[0] = std::atoi(token.c_str());
        tokenizer.next(token);
        if (numbers)
            numbers[1] = std::atoi(token.c_str());
    }
    else if (type == Search)
    {
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        const bool hasRank = token == "rnk";
        if (hasRank)
            tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        if (numbers)
            numbers[0] = std::atoi(token.c_str());
        tokenizer.next(token);
        if (hasRank)
        {
            if (numbers)
                numbers[1] = 1;
            tokenizer.next(token);
        }
    }
    else if (type == Validation)
    {
        std::string* strings = static_cast<std::string*>(metadata);
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        strings[0] = token;
        tokenizer.next(token);
        strings[1] = token;
        tokenizer.next(token);
        strings[2] = token;
        for (int i = 0; i < 5; ++i)
            tokenizer.next(token);
        strings[3] = token;
    }
    else
    {
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
        tokenizer.next(token);
    }

    bool hasData = false;
    while (tokenizer.next(token))
    {
        if (token == "H")
        {
            KeyMap map;
            m_keyMaps.push_back(map);
            while (tokenizer.next(token))
            {
                if (token == "D")
                {
                    hasData = true;
                    unsigned int index = 0;
                    while (tokenizer.next(token))
                    {
                        if (token == "D")
                        {
                            KeyMap nextMap;
                            KeyMap* first = getKeyMap(0);
                            for (unsigned int i = 0; i < first->getNumKeys(); ++i)
                            {
                                KeyMap::Key key;
                                key.key = first->getKey(i)->key;
                                key.value = "";
                                nextMap.addKey(key);
                            }
                            m_keyMaps.push_back(nextMap);
                            index = 0;
                        }
                        else
                        {
                            if (token == "$")
                                return true;
                            KeyMap::Key* key = getKeyMap(m_keyMaps.size() - 1)->getKey(index);
                            if (key)
                            {
                                ++index;
                                key->value = token;
                            }
                        }
                    }
                }
                else if (token == "$")
                {
                    if (!hasData)
                        m_keyMaps.clear();
                    return true;
                }
                else
                {
                    KeyMap::Key key;
                    char name[272];
                    key.key = token;
                    key.value = "";
                    getKeyMap(m_keyMaps.size() - 1)->addKey(key);
                }
            }
            return true;
        }
        if (token == "$")
            return true;
    }
    return false;
}
bool KeyParser::addKeyMap(const KeyMap& map) { m_keyMaps.push_back(map); return true; }
KeyMap* KeyParser::getKeyMap(unsigned int index)
{
    return index < m_keyMaps.size() ? &m_keyMaps[index] : 0;
}

 
 
 
unsigned int KeyParser::getNumKeyMaps() const
{
    return static_cast<unsigned int>(m_keyMaps.size());
}
} }

/* RECON: partial */ #line 1 "Game/Persistence/SimpleTokenizer.h"
 
#ifndef GAME_PERSISTENCE_SIMPLETOKENIZER_H
#define GAME_PERSISTENCE_SIMPLETOKENIZER_H
#include <string>
#include <cstdint>
namespace dice { namespace hfe {
 

 
class SimpleTokenizer
{
public:
     
    SimpleTokenizer()
        : m_delimiters(), m_position(0)
    /* RECON: unverified */ {
    }
    SimpleTokenizer(const std::string& text, const std::string& delimiters)
        : m_delimiters(), m_position(0)
    /* RECON: unverified */ {
        init(text, delimiters);
    }
    void init(const std::string& text, const std::string& delimiters)
    /* RECON: unverified */ {
        m_position = 0;
        m_text = text;
        for (unsigned int i = 0; i < delimiters.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(delimiters[i]);
            m_delimiters[c >> 5] |= uint32_t(1) << (c & 31);
        }
    }
    bool next(std::string& token)
    /* RECON: unverified */ {
        token.clear();
        while (m_position < m_text.size() && isDelimiter(m_text[m_position]))
            ++m_position;
        const unsigned int start = m_position;
        if (start >= m_text.size())
            return false;
        while (m_position < m_text.size() && !isDelimiter(m_text[m_position]))
            ++m_position;
        token = mid(m_text, start, m_position - start);
        return true;
    }
     
    std::string mid(const std::string& text, unsigned long start, unsigned long count) const
    /* RECON: unverified */ {
        return text.substr(start, count);
    }
private:
    bool isDelimiter(unsigned char c) const
    /* RECON: unverified */ {
        return (m_delimiters[c >> 5] & (uint32_t(1) << (c & 31))) != 0;
    }
    std::string m_text;
    uint32_t m_delimiters[8];
    unsigned int m_position;
};
} }
#endif


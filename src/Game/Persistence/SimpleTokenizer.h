/* RECON: partial */ #line 1 "Game/Persistence/SimpleTokenizer.h"
 
#ifndef GAME_PERSISTENCE_SIMPLETOKENIZER_H
#define GAME_PERSISTENCE_SIMPLETOKENIZER_H
#include <string>
#include <bitset>
namespace dice { namespace hfe {
 

 
class SimpleTokenizer
{
public:
     
    SimpleTokenizer()
        : m_delimiters(), m_position(0)
    /* RECON: unverified */ {
    }
    SimpleTokenizer(const std::string& text, const std::string& delimiters);
    ~SimpleTokenizer();
    void init(const std::string& text, const std::string& delimiters);
    bool next(std::string& token);
     
    std::string mid(const std::string& text, unsigned long start, unsigned long count) const;
private:
    bool isDelimiter(unsigned char c) const
    /* RECON: unverified */ {
        return m_delimiters[c];
    }
    std::string m_text;
    std::bitset<256> m_delimiters;
    unsigned int m_position;
};
} }
#endif


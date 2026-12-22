/* RECON: partial */ #line 1 "IO/Tokenizer.h"
 
 
 
 
 
#ifndef BF2_IO_TOKENIZER_H
#define BF2_IO_TOKENIZER_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {

class Tokenizer;

class Token
{
public:
     
     
    Token();

     
    Token& operator++();
     
    Token& operator--();
     
    Token& operator+=(unsigned int count);
     
    const Token& operator[](unsigned int count) const;

    Tokenizer*     owner;      
    unsigned int   index;      
    std::string    text;       
    unsigned short line;       
    unsigned short column;     
    int            type;       
};

 
inline bool operator==(const Token& a, const Token& b)
/* RECON: unverified */ {
    return a.line == b.line && a.column == b.column;
}
inline bool operator!=(const Token& a, const Token& b)
/* RECON: unverified */ {
    return !(a == b);
}

class Tokenizer
{
public:
     
    Tokenizer();
     
     
    ~Tokenizer();

     
    bool init(const char* fileName);
     
    bool init(const char* data, unsigned int size);
     
    void clean();

     
     
    static long long getInt64Number(Token& token);
     
    static float getNumber(Token& token);
    static int getIntNumber(Token& token);

     
     
    const Token& token(unsigned int i) const /* RECON: unverified */ { return m_tokens[i]; }
    unsigned int count() const               /* RECON: unverified */ { return m_count; }

private:
    friend class Token;    

    std::vector<Token> m_tokens;      
    unsigned int       m_count;       
    std::string        m_fileName;    
};

}  
}  

#endif  

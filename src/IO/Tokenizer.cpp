/* RECON: partial 33:4515 */ #line 1 "IO/Tokenizer.cpp"
 
 
 
#if defined(BF2_IMAGE_RENDDX9) || (!defined(_WIN32) && DEDICATED)

#if defined(BF2_IMAGE_RENDDX9)
#include "../../RendDX9Abi/PluginAbi.h"
#include "../../RendDX9Abi/PluginEntry.h"
#include "../../RendDX9Abi/HostFileAbi.h"
#include "../../RendDX9Abi/BfMemory.h"
#else
#include "File/FileManager.h"
#endif
#include <string>
#include "Tokenizer.h"
#include "../Core/Debug.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace dice {
namespace hfe {

namespace {

#if defined(BF2_IMAGE_RENDDX9)
 

 
typedef ::dice::hfe::io::FileInfo TokenizerFileInfo;

inline ::dice::hfe::io::FileInfo& hostFileInfo(TokenizerFileInfo& info)
/* RECON: unverified */ {
    return info;
}
#endif

 
const char kEndTokenText[] = "\x03";

}  

 
 
 
Token::Token()
    : owner(0),
      index(0xFFFFFFFFu),
      line(0xFFFF),
      column(0xFFFF),
      type(0)
{
}

 
Token& Token::operator++()
/* RECON: different 33:51065 */ {
    Tokenizer* const tokenizer = owner;
    if (index < tokenizer->m_count)
        ++index;
    *this = tokenizer->m_tokens[index];
    return *this;
}

 
 
Token& Token::operator--()
/* RECON: different 33:58920 */ {
    if (index > 0)
        --index;
    *this = owner->m_tokens[index];
    return *this;
}

 
 
 
Token& Token::operator+=(unsigned int count)
{
    if (index + count >= owner->m_count)
    {
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            Debug(DebugTypeError, "IO/Tokenizer.cpp", 100, "") << "token index out of range";
        index = owner->m_tokens[owner->m_count].index;
    }
    else
    {
        index += count;
    }
    *this = owner->m_tokens[index];
    return *this;
}

 
 
const Token& Token::operator[](unsigned int count) const
/* RECON: different 33:16426 */ {
    const Tokenizer* const tokenizer = owner;
    int target = static_cast<int>(index + count);
    const int end = static_cast<int>(tokenizer->m_count);
    if (target >= end)
        target = end;
    return tokenizer->m_tokens[target];
}

 
static int stub_6(int*) /* RECON: stub 33:26416 */ { int a[40]; a[0] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
long long Tokenizer::getInt64Number(Token& token)
{
    std::string number(token.text.c_str());
    ++token;
    if (number == "-" || number == "+")
    {
        number += token.text.c_str();
        ++token;
    }
#if !DEDICATED || defined(_WIN32)
    return _atoi64(number.c_str());
#else
     
    Debug(DebugTypeError, "IO/Tokenizer.cpp", 373, "") << "we need atoi64 or similar";
    return 0;
#endif
}

 
Tokenizer::Tokenizer()
{
}

 
Tokenizer::~Tokenizer()
{
    clean();
}

 
 
void Tokenizer::clean()
{
    m_fileName = '\0';
    m_tokens.resize(0);
    m_count = 0;
}

 
float Tokenizer::getNumber(Token& token)
{
    std::string number(token.text.c_str());
    ++token;
    if (number == "-" || number == "+")
    {
        number += token.text.c_str();
        ++token;
    }
    const char* decimalPoint = ".";
    if (std::strcmp(token.text.c_str(), decimalPoint) == 0)
    {
        ++token;
        number += std::string(".") + token.text.c_str();
        ++token;
    }
    return static_cast<float>(std::atof(number.c_str()));
}

static int stub_11(int*) /* RECON: stub 33:50698 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_11(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_11(a); } return x+y+z; }  
int Tokenizer::getIntNumber(Token& token)
{
    std::string number(token.text.c_str());
    ++token;
    if (number == "-" || number == "+")
    {
        number += token.text.c_str();
        ++token;
    }
    int value = std::atoi(number.c_str());
    return value;
}

 
 
bool Tokenizer::init(const char* fileName)
/* RECON: different 33:49066 */ {
#if defined(BF2_IMAGE_RENDDX9)
    TokenizerFileInfo info;
    if (!::dice::hfe::fileManager->getFileInfo(::renddx9abi::HostString(fileName), hostFileInfo(info)))
        return false;

    char* const buffer = static_cast<char*>(::renddx9abi::engineAlloc(info.size));
    unsigned int bytesRead;
    if (!::dice::hfe::fileManager->readFile(::renddx9abi::HostString(fileName), buffer, info.size,
                                            bytesRead))
    {
        ::renddx9abi::engineFree(buffer);
        return false;
    }

    const bool ok = init(buffer, bytesRead);
    ::renddx9abi::engineFree(buffer);
    m_fileName = fileName;
    return ok;
#else
     
    io::FileInfo info;
    if (!io::fileManager->getFileInfo(std::string(fileName), info))
        return false;
    char* const buffer = new char[info.size];
    unsigned int bytesRead;
    if (!io::fileManager->readFile(std::string(fileName), buffer, info.size, bytesRead))
    {
        delete[] buffer;
        return false;
    }
    const bool ok = init(buffer, bytesRead);
    delete[] buffer;
    m_fileName = fileName;
    return ok;
#endif
}

 
 
 
 
 
bool Tokenizer::init(const char* data, unsigned int size)
/* RECON: different 33:10697 */ {
    clean();                                                        

    Token token;
    token.owner = this;
    unsigned int tokenIndex = 0;
    unsigned int line = 1;
    unsigned int column = 1;
    bool inQuote = false;
    bool startToken = true;
    bool escaped = false;
    bool isOperator = false;

    for (unsigned int i = 0; i < size; ++i)
    {
        const char c = data[i];
        bool append = false;
        const char next = (i + 1 == size) ? '\0' : data[i + 1];

        if (startToken)
        {
            startToken = false;
            if (token.text.size() != 0 || token.type == 3)          
            {
                m_tokens.push_back(token);
                ++m_count;
                ++tokenIndex;
                token.text.clear();                                 
            }
            token.line = static_cast<unsigned short>(line);
            token.index = tokenIndex;
            token.column = static_cast<unsigned short>(column);
            token.type = 1;
        }

        ++column;                                                   

        switch (c)
        {
        case '\t':
        case ' ':
            if (inQuote)
                append = true;
            else
                startToken = true;
            break;

        case '\n':
            if (inQuote)
                return false;                                       
            column = 1;
            ++line;
            startToken = true;
            break;

        case '\r':                                                  
            break;

        case '!': case '%': case '&': case '*': case '+': case '-':
        case '<': case '=': case '>': case '^': case '|': case '~':
            isOperator = true;
             
        case '(': case ')': case ',': case '.': case ':':
        case ';': case '[': case ']': case '{': case '}':
            if (token.text.size() != 0)
            {
                if (!inQuote)
                {
                     
                     
                    --column;
                    --i;
                    startToken = true;
                }
                else
                {
                    append = true;
                }
            }
            else
            {
                append = true;
                if (!inQuote)
                {
                    startToken = true;
                    token.type = isOperator ? 5 : 4;                
                }
            }
            isOperator = false;
            break;

        case '"':
        case '\'':
            if (c == '\'' && inQuote && token.type == 3)
            {
                append = true;                                      
                break;
            }
            if (inQuote)
            {
                if (escaped)
                {
                    append = true;                                  
                    break;
                }
                startToken = true;                                  
            }
            inQuote = !inQuote;                                     
            token.type = (c == '\'') ? 2 : 3;                       
            break;

        case '/':
            if (inQuote)
            {
                append = true;
                break;
            }
            if (next == '*')
            {
                 
                i += 2;
                const unsigned int last = size - 1;
                while (i < last)
                {
                    const char ch = data[i];
                    if (ch == '\n')
                    {
                        column = 1;
                        ++line;
                        startToken = true;
                    }
                    if (ch == '*' && data[i + 1] == '/')
                    {
                        ++i;                                        
                        break;
                    }
                    ++i;
                    ++column;                                       
                }
                break;
            }
            if (next == '/')
            {
                 
                 
                while (i < size)
                {
                    if (data[i] == '\n')
                    {
                        column = 1;
                        ++line;
                        startToken = true;
                        break;
                    }
                    ++i;
                }
                break;
            }
            append = true;                                          
            startToken = true;                                      
            token.type = 5;
            break;

        case '\\':
            append = true;
            escaped = true;
            break;

        default:
            append = true;
            break;
        }

         
        if (c != '\\')
            escaped = false;
        if (append)
            token.text += c;                                        
    }

     
    if (token.text.size() != 0)
    {
        m_tokens.push_back(token);
        ++m_count;
    }

     
    token.line = static_cast<unsigned short>(line + 1);
    token.index = tokenIndex;
    token.column = 1;
    token.text = kEndTokenText;
    m_tokens.push_back(token);
    return true;
}

}  
}  

#endif  

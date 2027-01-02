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

 
 
bool Tokenizer::init(const char* data, unsigned int size) // [CHOSEN, not recovered] parameter names and overload order inferred
{
    clean(); // [CHOSEN, not recovered] prologue omitted from the listing

    Token token; // [CHOSEN, not recovered] retained local token name
    token.owner = this;
    unsigned int tokenIndex = 0; // [CHOSEN, not recovered] retained name for token index
    unsigned int line = 1; // [CHOSEN, not recovered] retained line counter name
    unsigned int column = 1; // [CHOSEN, not recovered] retained column counter name
    bool inQuote = false; // [CHOSEN, not recovered] retained quote flag name
    bool startToken = true; // [CHOSEN, not recovered] retained token boundary flag name
    bool escaped = false; // [CHOSEN, not recovered] retained escape flag name
    bool isOperator = false; // [CHOSEN, not recovered] retained operator flag name

    for (unsigned int i = 0; i < size; ++i) // [CHOSEN, not recovered] index name and loop spelling
    {
        bool append = false; // [CHOSEN, not recovered] retained append flag name
        const char c = data[i]; // [CHOSEN, not recovered] retained current character name
        const char next = (i + 1 == size) ? '\0' : data[i + 1]; // [CHOSEN, not recovered] lookahead name and conditional form

        if (startToken)
        {
            startToken = false;
            if (token.text.size() != 0 || token.type == 3) // [CHOSEN, not recovered] retained combined boundary test
            {
                m_tokens.push_back(token);
                ++m_count;
                ++tokenIndex;
                token.text.clear(); // [CHOSEN, not recovered] clear inferred from string mutation
            }
            token.line = static_cast<unsigned short>(line); // [CHOSEN, not recovered] retained explicit narrowing cast
            token.column = static_cast<unsigned short>(column); // [CHOSEN, not recovered] retained explicit narrowing cast
            token.index = tokenIndex;
            token.type = 1;
        }

        ++column;

        switch (c)
        {
        case '\n': // [CHOSEN, not recovered] newline inferred from line increment
            if (inQuote)
                return false;
            ++line;
            startToken = true;
            column = 1;
            break;

        case '\r': // [CHOSEN, not recovered] retained carriage return handling
            break;

        case '\t': // [CHOSEN, not recovered] inferred whitespace case grouping
        case ' ': // [CHOSEN, not recovered] inferred whitespace case grouping
            if (inQuote)
                append = true;
            else
                startToken = true;
            break;

        case '!': case '%': case '&': case '*': case '+': case '-': // [CHOSEN, not recovered] retained operator case grouping
        case '<': case '=': case '>': case '^': case '|': case '~': // [CHOSEN, not recovered] retained operator case grouping
            isOperator = true;

        case '(': case ')': case ',': case '.': case ':': // [CHOSEN, not recovered] retained punctuation case grouping
        case ';': case '[': case ']': case '{': case '}': // [CHOSEN, not recovered] retained punctuation case grouping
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

        case '\'': // [CHOSEN, not recovered] inferred separate apostrophe case
            if (inQuote && token.type == 3) // [CHOSEN, not recovered] inferred fallthrough into quote handling
            {
                append = true;
                break;
            }
        case '"': // [CHOSEN, not recovered] inferred shared quote handling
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

        case '/': // [CHOSEN, not recovered] slash inferred from comment checks
            if (inQuote)
            {
                append = true;
                break;
            }
            switch (next) // [CHOSEN, not recovered] inferred dispatch on lookahead
            {
            case '/': // [CHOSEN, not recovered] comment case order inferred
                while (i < size) // [CHOSEN, not recovered] retained line comment loop form
                {
                    if (data[i] == '\n')
                    {
                        ++line;
                        startToken = true;
                        column = 1;
                        break;
                    }
                    ++i;
                }
                break;

            case '*': // [CHOSEN, not recovered] comment case order inferred
            {
                i += 2;
                const unsigned int last = size - 1; // [CHOSEN, not recovered] retained named comment scan limit
                while (i < last) // [CHOSEN, not recovered] retained block comment loop form
                {
                    const char ch = data[i]; // [CHOSEN, not recovered] retained named comment character
                    if (ch == '\n') // [CHOSEN, not recovered] test omitted in listing excerpt
                    {
                        ++line;
                        startToken = true;
                        column = 1;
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

            default: // [CHOSEN, not recovered] isolated slash as default
                append = true;
                startToken = true;
                token.type = 5;
                break;
            }
            break;

        case '\\': // [CHOSEN, not recovered] inferred from escape flag reset
            append = true;
            escaped = true;
            break;

        default: // [CHOSEN, not recovered] retained default character handling
            append = true;
            break;
        }

        if (c != '\\')
            escaped = false;
        if (append)
            token.text += c; // [CHOSEN, not recovered] retained character append spelling
    }

    if (token.text.size() != 0)
    {
        m_tokens.push_back(token);
        ++m_count;
    }

    token.index = tokenIndex; // [CHOSEN, not recovered] sentinel assignment order inferred
    token.line = static_cast<unsigned short>(++line); // [CHOSEN, not recovered] combined increment and narrowing cast
    token.column = 1;
    const char* endTokenText = "\x03"; // [CHOSEN, not recovered] local sentinel name and byte inferred
    token.text = endTokenText; // [CHOSEN, not recovered] local pointer like decimalPoint above
    m_tokens.push_back(token);
    return true;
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

}  
}  

#endif  

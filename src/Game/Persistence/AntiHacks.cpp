/* RECON: partial 33:2855 */ #line 1 "Game/Persistence/AntiHacks.cpp"
#include <iostream>
#include "AntiHacks.h"

#include <cctype>                                 

namespace dice {
namespace hfe {

 
 
AntiHacks* AntiHacks::theInstance = 0;

namespace {

 
 
 
int djb2LowerHash(const char* s)
/* RECON: unverified */ {
    unsigned int h = 5381;
    for (int c = static_cast<unsigned char>(*s); c; c = static_cast<unsigned char>(*++s))
    {
        if (isupper(c))
            c = tolower(c);
        h = static_cast<unsigned int>(c) ^ (33u * h);
    }
    return static_cast<int>(h);
}

}  

 
AntiHacks* AntiHacks::instance()
/* RECON: different 33:11641 */ {
    if (!theInstance)
        theInstance = new AntiHacks();
    return theInstance;
}

AntiHacks::AntiHacks()
    : m_playerNameHash(18193)                     
    , m_playerIdHash(0)
    , m_gsAuth()
/* RECON: unverified */ {
}

 
void AntiHacks::addPlayerName(const std::string& name)
/* RECON: different 33:37469 */ {
    m_playerNameHash = djb2LowerHash(name.c_str());
}

 
void AntiHacks::addPlayerID(const std::string& id)
/* RECON: different 33:18528 */ {
    m_playerIdHash = djb2LowerHash(id.c_str());
}

 
void AntiHacks::addGSAuth(const std::string& auth)
{
    m_gsAuth = auth;
}

 
AntiHacks::~AntiHacks()
{
}

}  
}  

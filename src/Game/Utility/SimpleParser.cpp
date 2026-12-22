/* RECON: partial 33:1105 */ #line 1 "Game/Utility/SimpleParser.cpp"
 

#include "SimpleParser.h"

#include <cstring>       
#include <cctype>        
#include <iostream>      
                         
#include <sstream>       

namespace dice {
namespace hfe {

namespace {

 
 
 
void assignValue(std::string* value, const std::string& str, std::string::size_type begin,
                 std::string::size_type count)
/* RECON: unverified */ {
    const char* text = str.c_str() + begin;
    const char* nul = static_cast<const char*>(std::memchr(text, 0, count));
    value->assign(text, nul ? static_cast<std::string::size_type>(nul - text) : count);
}

}  

 
SimpleParser::SimpleParser(char optionPrefix)
    : myOptionPrefix(optionPrefix)
/* RECON: unverified */ {
}

 
void SimpleParser::add(int id, const std::string& optionName, const std::string& helpText)
{
    myOptionNames.insert(std::make_pair(id, optionName));   
    myHelpTexts.insert(std::make_pair(id, helpText));       
     
}

 
void SimpleParser::remove(int id)
{
    myOptionNames.erase(id);    
    myHelpTexts.erase(id);
}

 
bool SimpleParser::getKey(const std::string& str, int* keyId, std::string* value)
/* RECON: different 33:23790 */ {
    *keyId = -1;                                               

     
    std::map<int, std::string>::iterator it = myOptionNames.begin();
    for ( ; it != myOptionNames.end(); ++it )
    {
        std::string name = it->second;
        name += " ";
         
         
        if (str.compare(0, it->second.length() + 1, name) == 0)
        {
            *keyId = it->first;
            break;
        }
    }
    if (*keyId == -1)
        return false;

     
     
     
     
    std::string::size_type start = it->second.length() + 1;    
    if (str.c_str()[start] != '"')                             
    {
        std::string::size_type end = start;
        if (start < str.length())
        {
            while (!isspace(str.c_str()[end]))                 
            {
                if (++end >= str.length())
                    break;
            }
        }
        assignValue(value, str, start, end - start);
        return true;
    }

     
    std::string::size_type endQuote = str.find('"', it->second.length() + 2);
    if (endQuote == std::string::npos)
        return false;    
    assignValue(value, str, start + 1, endQuote - start - 1);
    return true;
}

 
bool SimpleParser::parseString(const std::string& str, std::list<std::pair<int, std::string> >& keyList)
/* RECON: different 33:40997 */ {
    keyList.clear();
    int numFound = 0;
    int keyId;
    std::string value;                                         
    std::string work(str);
    work += " ";
    std::string::size_type pos = 0;
    for (;;)
    {
        std::string::size_type hit = work.find(myOptionPrefix, pos);    
        if (hit == std::string::npos)
            break;
        pos = hit + 1;    
                          
        if (getKey(work.substr(pos), &keyId, &value))          
            keyList.insert(keyList.end(), std::make_pair(keyId, value));   
        ++numFound;       
    }
    return numFound != 0;
}

 
void SimpleParser::showHelp(const std::string& appName)
/* RECON: different 33:45335 */ {
    std::stringstream help;    
                               

    help << "Usage: " << appName << " <options>" << std::endl;
    help << std::endl;
    help << "Available options are:" << std::endl;

    {
        std::map<int, std::string>::iterator name = myOptionNames.begin();    
        std::map<int, std::string>::iterator text = myHelpTexts.begin();      
         
        for ( ; name != myOptionNames.end() && text != myHelpTexts.end(); ++name, ++text )
        {
            if (!text->second.empty())
            {
                 
                 
                help << " " << myOptionPrefix << name->second
                     << "  -  " << text->second << std::endl;
            }
        }
    }

    help << std::endl;
    help << "Advanced options:" << std::endl;

    {
        std::map<int, std::string>::iterator name = myOptionNames.begin();
        std::map<int, std::string>::iterator text = myHelpTexts.begin();
        for ( ; name != myOptionNames.end() && text != myHelpTexts.end(); ++name, ++text )
        {
            if (text->second.empty())    
                help << " " << myOptionPrefix << name->second << std::endl;
        }
    }

    std::cout << help.str();    
}

}  
}  

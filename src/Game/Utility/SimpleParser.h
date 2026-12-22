#line 1 "Game/Utility/SimpleParser.h"
 
 
 

#ifndef GAME_UTILITY_SIMPLEPARSER_H      
#define GAME_UTILITY_SIMPLEPARSER_H

#include <string>
#include <map>
#include <list>
#include <utility>

namespace dice {
namespace hfe {

class SimpleParser
{
public:
     
     
     
     
    explicit SimpleParser(char optionPrefix);

     
     
    void add(int id, const std::string& optionName, const std::string& helpText);

     
    void remove(int id);

     
     
     
     
    bool getKey(const std::string& str, int* keyId, std::string* value);

     
     
     
    bool parseString(const std::string& str,
                     std::list<std::pair<int, std::string> >& keyList);

     
     
    void showHelp(const std::string& appName);

private:
    std::map<int, std::string> myOptionNames;     
    std::map<int, std::string> myHelpTexts;       
    char                       myOptionPrefix;    
};

}  
}  

#endif  

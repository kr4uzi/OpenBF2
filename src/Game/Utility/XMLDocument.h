#line 1 "Game/Utility/XMLDocument.h"
 
 
 

#ifndef GAME_UTILITY_XMLDOCUMENT_H           
#define GAME_UTILITY_XMLDOCUMENT_H

#include <string>
#include <vector>

class TiXmlNode;                             

namespace dice {
namespace hfe {

 
 
 
 
class XMLAttribute
{
public:
    XMLAttribute();
    ~XMLAttribute();

    std::string name;                        
    std::string value;                       
};

 
class XMLNode
{
public:
    XMLNode();
    virtual ~XMLNode();
                                                             

     
     
    bool addNode(XMLNode* node);
    bool addAttribute(XMLAttribute* attribute);

     
     
    void setAttribute(const std::string& name, const std::string& value);

     
     
    std::string getAttribute(const std::string& name) const;

public:
    std::string                 name;                        
    std::string                 value;                       
    std::vector<XMLNode*>       nodes;                       
    std::vector<XMLAttribute*>  attributes;                  
};

 
class XMLDocument : public XMLNode
{
public:
    XMLDocument();
    virtual ~XMLDocument();

     
     
     
     
    bool parse(const std::string& file);
};

 
 
 
void parseNode(XMLNode* out, TiXmlNode* in);

}  
}  

#endif  

/* RECON: partial */ #line 1 "Animation/BoneAnimation/ValueHolder.h"
 

 


#ifndef ANIMATION_BONEANIMATION_VALUEHOLDER_H      
#define ANIMATION_BONEANIMATION_VALUEHOLDER_H

#include <map>
#include <string>

#include "../../IO/File/IFileSystem.h"      

namespace dice {

namespace hfe { namespace io { class IStream; } }

namespace anim {


 

class ValueHolder
{
public:
    ValueHolder();
    ~ValueHolder();

     
    void makeScript(hfe::io::IStream* stream);

     
     
      float min;                     
      float max;                     
      float normal;                  
      unsigned int stopOnMessage;    
      unsigned int passOnMessage;    
};

class ValueHolderManager
{
public:
    ValueHolderManager();
    ~ValueHolderManager();

     
     
     
    void loadValueHolders();
    void saveValueHolders();

     
    static const std::string& getFilename();

    ValueHolder* createValueHolder(const std::string& name);
    ValueHolder* get(const std::string& name);
    void setActiveByName(const std::string& name);
    const std::string& getActiveByName();
    const std::string& findName(ValueHolder* holder);

    std::string listValueHolders() const;

     
    void setActive(ValueHolder* holder) /* RECON: unverified */ { m_activeValueHolder = holder; }
     
     
    ValueHolder* getActive() const /* RECON: unverified */ { return m_activeValueHolder; }

private:
      std::map<std::string, ValueHolder*, hfe::NoCaseStringCompare> m_valueHolders;
      ValueHolder* m_activeValueHolder;                  
      bool m_valueHoldersLoaded;                         
};

 
extern ValueHolderManager* valueHolderManager;

}  
}  

#endif  

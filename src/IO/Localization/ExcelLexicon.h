/* RECON: partial */ #line 1 "IO/Localization/ExcelLexicon.h"
 
 
 

#ifndef IO_LOCALIZATION_EXCELLEXICON_H           
#define IO_LOCALIZATION_EXCELLEXICON_H

#include <string>

#include "../../Core/IBase.h"
#include "../../Core/Hash.h"

namespace dice {
namespace hfe {
namespace io {

 
extern IBase* lexicon;

 
class ILexicon : public IBase
{
public:
    virtual bool         load(const std::string& filename)          = 0;    
    virtual std::wstring getString(const std::string& key) const    = 0;    

    virtual ~ILexicon() /* RECON: unverified */ {}                                                  
};

 
 
class ExcelLexicon : public ILexicon
{
public:
    ExcelLexicon();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;            

     
    virtual bool         load(const std::string& filename);
    virtual std::wstring getString(const std::string& key) const;

     
    virtual ~ExcelLexicon();

     
     
    static IBase* create(unsigned int iid, IBase* outer);

private:
      volatile int          m_refCount;
      std::wstring m_default;       
      Hash<std::string, std::wstring, StringHashFunc> m_strings;
};

}  
}  
}  

#endif  

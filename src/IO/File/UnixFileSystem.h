#line 1 "IO/File/UnixFileSystem.h"
 
 
 

#ifndef IO_FILE_UNIXFILESYSTEM_H      
#define IO_FILE_UNIXFILESYSTEM_H

#include <list>
#include <string>

#include "IFileSystem.h"

namespace dice {
namespace hfe {
namespace io {

class UnixFileStream;

class UnixFileSystem : public IFileSystem
{
public:
    UnixFileSystem();
    virtual ~UnixFileSystem();                                  

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual IStream* open(const std::string& name, FileMode, FileAccess, unsigned int);    
    virtual bool   fileExists(const std::string& name);                                  
    virtual bool   deleteFile(const std::string& name);                                  
    virtual bool   moveFile(const std::string& from, const std::string& to);             
    virtual bool   copyFile(const std::string& from, const std::string& to,
                            bool failIfExists);                                          
    virtual bool   readFile(const std::string& name, void* buffer, unsigned int size,
                            unsigned int& bytesRead);                                    
    virtual bool   writeFile(const std::string& name, const void* buffer,
                             unsigned int size, bool append);                            
    virtual int    findFiles(const std::string& path, bool recursive,
                             std::list<FileInfo>& out);                                  
    virtual bool   getFileInfo(const std::string& name, FileInfo& out);                  
    virtual bool   compareFileTime(const std::string& a, const std::string& b);         
    virtual bool   getFullFileName(std::string& path);                                   
    virtual void   update();                                                             
    virtual const std::string& getHomeSubstitution() const;                              
    virtual const std::string& getRootSubstitution() const;                              

     
    static IBase* create(unsigned int iid, IBase* outer);

     
    static void fixUnixPath(std::string& path);

     
     
    bool createDirectory(const std::string& path);

private:
     
    friend class UnixFileStream;

    int findFiles_recursionHelper(const std::string& path, bool recursive,
                                  std::list<FileInfo>& out, unsigned int baseLen);

     
    static void logError(const char* what, const std::string& detail);

    volatile int         m_refCount;         
     
    int         m_openStreamCount;  
    std::string m_unknown0C;        
    std::string m_unknown10;        
    std::string m_unknown14;        
    std::string m_unknown18;        
};

}  
}  
}  

#endif  

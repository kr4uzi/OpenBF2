/* RECON: partial */ #line 1 "IO/File/IFileSystem.h"
 

#ifndef IO_FILE_IFILESYSTEM_H      
#define IO_FILE_IFILESYSTEM_H

#include "../Stream/IStream.h"    
#include <list>
#include <string>
#include <string.h>      

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {

 
struct NoCaseStringCompare
{
     
     
    bool operator()(const std::string& a, const std::string& b) const
    /* RECON: unverified */ {
#ifdef _MSC_VER
        return _stricmp(a.c_str(), b.c_str()) < 0;
#else
        return strcasecmp(a.c_str(), b.c_str()) < 0;
#endif
    }
};

namespace io {

 
 

 
 
struct FileInfo
{
    std::string  name;                    
    bool         isDirectory;             
                                          
    unsigned int size;                    
                                          
    unsigned int creationTimeLow;         
    unsigned int creationTimeHigh;        
    unsigned int lastAccessTimeLow;       
    unsigned int lastAccessTimeHigh;      
    unsigned int lastWriteTimeLow;        
    unsigned int lastWriteTimeHigh;       
};

 

#ifndef ENUMDEF_FileMode
#define ENUMDEF_FileMode
enum FileMode
{
     
     
    FILEMODE_READ = 2
};
#endif



#ifndef ENUMDEF_FileAccess
#define ENUMDEF_FileAccess
enum FileAccess
{
     
     
    FILEACCESS_1 = 1,
    FILEACCESS_2 = 2
};
#endif


class IFileSystem : public IBase
{
public:
    typedef io::FileMode   FileMode;       
    typedef io::FileAccess FileAccess;
    static const FileMode   FILEMODE_READ = io::FILEMODE_READ;    
    static const FileAccess FILEACCESS_1  = io::FILEACCESS_1;     
    static const FileAccess FILEACCESS_2  = io::FILEACCESS_2;

     
    virtual void init();                                                           
    virtual bool isLastFileOpenedFromArchive() const;                              

    virtual IStream* open(const std::string& name, FileMode, FileAccess,
                        unsigned int)                                       = 0;   
    virtual bool   fileExists(const std::string&)                           = 0;   
    virtual bool   deleteFile(const std::string&)                           = 0;   
    virtual bool   moveFile(const std::string& from,
                            const std::string& to)                          = 0;   
     
     
    virtual bool   copyFile(const std::string& from, const std::string& to,
                            bool failIfExists)                              = 0;   
    virtual bool   readFile(const std::string& name, void* buffer, unsigned int size,
                            unsigned int& bytesRead)                        = 0;   
    virtual bool   writeFile(const std::string& name, const void* buffer,
                             unsigned int size, bool append)                = 0;   
    virtual int    findFiles(const std::string& path, bool recursive,
                             std::list<FileInfo>& out)                      = 0;   
    virtual bool   getFileInfo(const std::string& name, FileInfo& out)      = 0;   
    virtual bool   compareFileTime(const std::string& a,
                                    const std::string& b)                    = 0;   
    virtual bool   getFullFileName(std::string& path)                       = 0;   
    virtual void   update()                                                 = 0;   

     
     
     
    virtual const std::string& getHomeSubstitution() const                  = 0;   
    virtual const std::string& getRootSubstitution() const                  = 0;   

protected:
     
    ~IFileSystem() /* RECON: unverified */ {}
};

class IArchiveHandler;       

 
class IArchive : public IFileSystem
{
public:
    virtual ~IArchive() /* RECON: unverified */ {}                                                         

    virtual IArchiveHandler*   getHandler()                                 = 0;   
    virtual const std::string& getFilename() const                          = 0;   
    virtual void               setPath(const std::string&)                  = 0;   
    virtual void               setContentCheck(bool)                        = 0;   
    virtual bool               getContentCheck()                            = 0;   
};

 
class ZipArchive;            

 
 
 
class IArchiveHandler : public IBase
{
public:
     
     
    virtual IArchive*   open(const std::string& file, IFileSystem* baseSystem,
                             bool flag)             = 0;    

     
    virtual const std::string& getExtensions() const = 0;   
    virtual bool        canWrite() const            = 0;    
};

 
class IFileManager : public IFileSystem
{
public:
    virtual void         setBaseSystem(IFileSystem*) = 0;                          
    virtual IFileSystem* getBaseSystem() = 0;                                      
    virtual IStream*     openwin32(const std::string&, FileMode, FileAccess,
                                   unsigned int) = 0;                              
    virtual void         addArchiveHandler(IArchiveHandler*) = 0;                  
    virtual void         removeArchiveHandler(IArchiveHandler*) = 0;               
    virtual bool         addPathOverload(const std::string&, const std::string&) = 0;  
    virtual bool         removePathOverload(const std::string&, const std::string&) = 0;  
    virtual bool         addMergeDirectory(const std::string&, const std::string&) = 0;  
    virtual bool         removeMergeDirectory(const std::string&) = 0;             
    virtual IArchive*    openArchive(const std::string&, int, bool) = 0;            
    virtual void         permitMountArchives(bool) = 0;                             
    virtual IArchive*    mountArchive(const std::string&, const std::string&,
                                      bool) = 0;                                    
    virtual bool         unmountArchive(const std::string&) = 0;                   
    virtual void         unmountAllArchives() = 0;                                  
    virtual void         getAllArchives(std::vector<IArchive*>&) = 0;               
    virtual bool         hasMountedArchives() const = 0;                            
    virtual std::string  stripModPath(const std::string&) = 0;                     
    virtual void*        getPathList() const = 0;                                   
    virtual void         addPath(const std::string&) = 0;                          
    virtual void         removePath(const std::string&) = 0;                       
    virtual void         removeAllPaths() = 0;                                      
    virtual void         getWritePath(const std::string&, std::string&) = 0;        
    virtual int          getFileResolveMode() const = 0;                            
    virtual void         setFileResolveMode(int) = 0;                               
    virtual std::string  fileExistsEx(const std::string&, bool) = 0;               
    virtual std::string  fileExistsEx2(const std::string&) = 0;                    
    virtual ~IFileManager() /* RECON: unverified */ {}                                                       
    virtual void         setModPaths(std::vector<std::string>) = 0;                 
};

 
class ZipArchiveHandler;     

 

}  
}  
}  

#endif  

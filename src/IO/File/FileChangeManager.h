/* RECON: partial */ #line 1 "IO/File/FileChangeManager.h"
 
 
 
 
 

#ifndef IO_FILE_FILECHANGEMANAGER_H      
#define IO_FILE_FILECHANGEMANAGER_H

#include <map>
#include <string>
#include <vector>

#include "../../Core/IBase.h"
#include "../../Core/Ids.h"             
#include "IFileSystem.h"                 

namespace dice {
namespace hfe {
namespace io {

 
 
class IFileChangeListener : public IBase
{
public:
     
     
    virtual void onFileChange(const std::string& fullName, unsigned int userData) = 0;   

protected:
    ~IFileChangeListener() /* RECON: unverified */ {}
};

 
class IDirectoryChangeListener : public IBase
{
public:
     
    virtual void onDirectoryChange(const std::string& dir,
                                   bool               unknownB,       
                                   unsigned int       unknownJ) = 0;  

protected:
    ~IDirectoryChangeListener() /* RECON: unverified */ {}
};

 
class IDirectoryChangeNotifier : public IBase
{
public:
     
     
    virtual bool addListener(IDirectoryChangeListener* listener,
                             const std::string&        path,
                             bool                      unknown0,
                             unsigned int              unknown16) = 0;    
    virtual void removeListener(IDirectoryChangeListener* listener) = 0;  

protected:
    ~IDirectoryChangeNotifier() /* RECON: unverified */ {}
};

 
class IFileChangeManager : public IBase
{
public:
    virtual std::string addListener(IFileChangeListener* listener,
                                    const std::string&   fileName,
                                    unsigned int         userData)      = 0;   
    virtual bool        removeListener(IFileChangeListener* listener,
                                       const std::string&   fileName)   = 0;   
    virtual bool        removeListener(IFileChangeListener* listener)   = 0;   
    virtual void        setEnable(bool enable)                          = 0;   
    virtual bool        getEnable()                                     = 0;   
    virtual void        setDelayTime(float seconds)                     = 0;   
    virtual float       getDelayTime()                                  = 0;   
    virtual void        update()                                        = 0;   

protected:
    ~IFileChangeManager() /* RECON: unverified */ {}
};

 
 
class FileChangeManager : public IFileChangeManager, public IDirectoryChangeListener
{
public:
     
    struct File
    {
        IFileChangeListener* listener;    
        std::string          name;        
        unsigned int         userData;    
                                          
        long long            time;        
    };

     
    struct DirChange
    {
        std::string dir;     
        float       time;    
    };

    typedef std::map<std::string, std::vector<File>, NoCaseStringCompare> Files;

    FileChangeManager();

     
    virtual void  addRef();                                      
    virtual int   getRef();                                      
    virtual int   release();                                     
    virtual void* queryInterface(unsigned int iid) const;        

     
     
     
    virtual std::string addListener(IFileChangeListener* listener,
                                    const std::string&   fileName,
                                    unsigned int         userData);         
    virtual bool        removeListener(IFileChangeListener* listener,
                                       const std::string&   fileName);      
    virtual bool        removeListener(IFileChangeListener* listener);      
    virtual void        setEnable(bool enable);                             
    virtual bool        getEnable();                                        
    virtual void        setDelayTime(float seconds);                        
    virtual float       getDelayTime();                                     
    virtual void        update();                                           

     
    virtual ~FileChangeManager();                                           

    virtual void onDirectoryChange(const std::string& dir,
                                   bool               unknownB,
                                   unsigned int       unknownJ);            

     
     
    virtual bool allowFileChange(const std::string& fullName);              

     
    void      init();                               
    bool      addPath(const std::string& path);
    long long getFileTime(const std::string& name);
    void      removeAll();
    void      processChange(const std::string& dir);

     
    static IBase* create(unsigned int iid, IBase* outer);

private:
     
    volatile int                      m_refCount;       
    bool                     m_initialised;    
                                               
    Files                    m_files;          
    std::vector<std::string> m_paths;          
                                               
    bool                     m_dirty;          
                                               
                                               
                                               
                                               
                                               
    std::vector<DirChange>   m_dirChanges;     
    float                    m_delayTime;      
    bool                     m_enable;         
};

 
 
extern FileChangeManager* fileChangeManager;

 
 
 
 
 

}  
}  
}  

#endif  

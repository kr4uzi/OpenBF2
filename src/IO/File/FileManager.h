#line 1 "IO/File/FileManager.h"
 
 

#ifndef IO_FILE_FILEMANAGER_H      
#define IO_FILE_FILEMANAGER_H

#include <list>
#include <iosfwd>
#include <map>
#include <string>
#include <vector>

#include "IFileSystem.h"

namespace dice {
namespace hfe {
namespace io {


#ifndef ENUMDEF_FileResolveMode
#define ENUMDEF_FileResolveMode
enum FileResolveMode { FRM_Any = 0, FRM_ArchivesOnly = 1 };
#endif

std::ostream& operator<<(std::ostream&, FileResolveMode);

 

 
 
class FileManager : public IFileManager
{
public:
     
     
     

     
    virtual void  addRef();                                           
    virtual int   getRef();                                           
    virtual int   release();                                          
    virtual void* queryInterface(unsigned int iid) const;                   

     
    virtual bool isLastFileOpenedFromArchive() const;                 

    virtual IStream* open(const std::string& name, FileMode, FileAccess,
                        unsigned int);                                
    virtual bool  fileExists(const std::string&);               
     
     
     
    virtual bool  deleteFile(const std::string&);                     
    virtual bool  moveFile(const std::string& from,
                           const std::string& to);                    
    virtual bool  copyFile(const std::string& from, const std::string& to,
                           bool overwrite);                           
     
     
    virtual bool  readFile(const std::string& name, void* buffer, unsigned int size,
                           unsigned int& bytesRead);                  
    virtual bool  writeFile(const std::string& name, const void* buffer,
                            unsigned int size, bool append);          
     
     
    virtual int   findFiles(const std::string& path, bool recursive,
                            std::list<FileInfo>& out);                
     
     
    virtual bool  getFileInfo(const std::string& name,
                              FileInfo& out);                         
     
     
    virtual bool  compareFileTime(const std::string& a,
                                  const std::string& b);              
     
    virtual bool  getFullFileName(std::string&);                 
    virtual void  update();                                           

    virtual const std::string& getHomeSubstitution() const;                  
    virtual const std::string& getRootSubstitution() const;                  
     
    const wchar_t* createMiniDumpDirectory();

     

    virtual void  setBaseSystem(IFileSystem*);                        
    virtual IFileSystem* getBaseSystem();                       
     
     
    virtual IStream* openwin32(const std::string& name, FileMode, FileAccess,
                             unsigned int);                           

     
    virtual void addArchiveHandler(IArchiveHandler*);                 
    virtual void removeArchiveHandler(IArchiveHandler*);              
    virtual bool addPathOverload(const std::string& from,
                                 const std::string& to);              
     
     
    virtual bool removePathOverload(const std::string& from,
                                    const std::string& to);           
    virtual bool addMergeDirectory(const std::string&, const std::string&);   
    virtual bool removeMergeDirectory(const std::string&);            
     
     
     
     
    virtual IArchive* openArchive(const std::string& file, int unused,
                                  bool flag);                         
    virtual void permitMountArchives(bool);                           

     
     
    virtual IArchive* mountArchive(const std::string& archiveName,
                                   const std::string& mountPath,
                                   bool contentCheck);                
    virtual bool unmountArchive(const std::string&);                  
    virtual void unmountAllArchives();                                
     
    virtual void getAllArchives(std::vector<IArchive*>& out);   
    virtual bool hasMountedArchives() const;                          

     
     
     
    virtual std::string stripModPath(const std::string&);       
    virtual void* getPathList() const;                                
     
     
    virtual void  addPath(const std::string&);                        
     
     
    virtual void  removePath(const std::string&);                     
    virtual void  removeAllPaths();                                   

     
     
    virtual void getWritePath(const std::string& name, std::string& out);   

     
     
    virtual int  getFileResolveMode() const;                          
    virtual void setFileResolveMode(int);                             

     
     
     
    virtual std::string fileExistsEx(const std::string&, bool skipArchives);   
    virtual std::string fileExistsEx2(const std::string&);                     

    virtual ~FileManager();                                           
     
     
    virtual void setModPaths(std::vector<std::string>);               

    FileManager();
     
    static IBase* create(unsigned int iid, IBase* outer);

     
     
    static void destroyArchive(IArchive*);

    void updateArchiveExts();

     
    void findAllMatchingArchives(const std::string& pattern,
                                 std::vector<std::vector<IArchive*>*>& out) const;
     
    std::vector<IArchive*>* findArchives(const std::string& dir);

private:
     
      volatile int             m_refCount;

     
      std::map<std::string, std::vector<IArchive*>, NoCaseStringCompare> m_archives;
       
     
      IFileSystem*    m_fileSystem;              
     
      std::vector<IArchiveHandler*> m_archiveHandlers;    

     
     
    struct MergeDirectory { std::string path; std::vector<void*> targets; };
    bool findMergeDir(const std::string&, std::string&, MergeDirectory*&);
      std::list<MergeDirectory> m_mergeDirectories;

     
     
      std::multimap<std::string, std::string, NoCaseStringCompare> m_pathOverloads;

     
     
      std::string     m_archiveExtensions;
     
      std::list<std::string> m_pathList;
      int             m_fileResolveMode;         
      bool            m_isLastFileOpenedFromArchive;
      bool            m_permitMountArchives;
     
      bool            byte42;                    
      bool            byte43;                    
};

 
 
 
 
#if defined(_WIN64)
 
 
 
 







#elif defined(__LP64__) && defined(_LIBCPP_VERSION)
 
 



#elif defined(__LP64__)
 
 
 
 



#else



#endif

extern FileManager* fileManager;      

}  
}  
}  

#endif  

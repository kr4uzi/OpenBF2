/* RECON: partial */ #line 1 "IO/File/ZipArchive.h"
 
 
 
 

#ifndef IO_FILE_ZIPARCHIVE_H         
#define IO_FILE_ZIPARCHIVE_H

#include <list>
#include <map>
#include <string>

#include "IFileSystem.h"             
#include "unzip.h"                   
                                     

namespace dice {
namespace hfe {
namespace io {

class ZipReadStream;

class ZipArchive : public IArchive
{
public:
     
    struct Entry
    {
        Entry() /* RECON: unverified */ { memset(this, 0, sizeof(*this)); }

        unz_file_info info;
        unz_file_pos  pos;           
    };

     
     
     
     
     
    struct FileHandle
    {
        FileHandle();                                
        ~FileHandle();                               

        bool init(const std::string& archiveName);   

        unzFile fileHandle;          
        char*   buffer;              
    };

    explicit ZipArchive(ZipArchiveHandler& handler);
    virtual ~ZipArchive();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                                 
    virtual void* queryInterface(unsigned int iid) const;    

     
     
    virtual IStream* open(const std::string& name, FileMode mode, FileAccess access,
                          unsigned int flags);

     
    virtual bool fileExists(const std::string& name);

    virtual bool deleteFile(const std::string&);             
    virtual bool moveFile(const std::string&, const std::string&);           
    virtual bool copyFile(const std::string&, const std::string&, bool);     

     
     
    virtual bool readFile(const std::string& name, void* buffer, unsigned int size,
                          unsigned int& bytesRead);

     
    virtual bool writeFile(const std::string& name, const void* buffer, unsigned int size,
                           bool append);

     
     
    virtual int findFiles(const std::string& pattern, bool recursive, std::list<FileInfo>& out);

     
    virtual bool getFileInfo(const std::string& name, FileInfo& out);

     
    virtual bool compareFileTime(const std::string& a, const std::string& b);
    virtual bool getFullFileName(std::string& path);

    virtual void update();                                   

    virtual const std::string& getHomeSubstitution() const;  
    virtual const std::string& getRootSubstitution() const;  

     
    virtual IArchiveHandler*   getHandler();                 
    virtual const std::string& getFilename() const;          
    virtual void               setPath(const std::string&);  
    virtual void               setContentCheck(bool);        
    virtual bool               getContentCheck();            

     
    bool open(const std::string& file, IFileSystem* baseSystem, bool flag);

    bool readEntries(FileHandle* handle);

    FileHandle* openFileHandle();                            
    void        closeFileHandle(FileHandle* handle);

     
     
     
    bool checkAndFixPathToFitZip(std::string& path);

    Entry* findEntry(const std::string& fixedPath);          

private:
    volatile int                             m_refCount;      
    ZipArchiveHandler*              m_handler;       
    std::string                     m_filename;      
    std::string                     m_path;          
    std::string                     m_string14;      
    std::map<std::string, Entry>    m_entries;       
    std::list<FileHandle*>          m_freeHandles;   
    std::list<FileHandle>           m_handles;       
    bool                            m_contentCheck;  
};

 
 
 
class ZipReadStream : public INonlinearStream
{
public:
    ZipReadStream(ZipArchive& archive, ZipArchive::Entry& entry);
    ZipReadStream(const ZipReadStream& other);
    ~ZipReadStream();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                                 
    virtual void* queryInterface(unsigned int iid) const;    

     
    virtual unsigned int read(void* dest, unsigned int n);
    virtual unsigned int write(const void* src, unsigned int n);     
    virtual int  skip(unsigned int n);                       
    virtual int  getAvailableBytes();                        
    virtual IStream* clone();                                
    virtual bool canRead();                                  
    virtual bool canWrite();                                 
    virtual int  seek(SeekOrigin origin, int offset);
    virtual int  getPosition();
    virtual int  getSize();                                  

     
    virtual const std::string& getName();

private:
    int init();                                              

    volatile int                     m_refCount;      
    ZipArchive*             m_archive;       
    ZipArchive::Entry*      m_entry;         
    ZipArchive::FileHandle* m_handle;        
    unsigned int            m_position;      
    unsigned int            m_buffered;      
    unsigned int            m_bufferPos;     
};

 
class ZipArchiveHandler : public IArchiveHandler
{
public:
     
    ZipArchiveHandler() : m_refCount(1) /* RECON: unverified */ {}

    virtual void  addRef();                                     
    virtual int   getRef();                                     
    virtual int   release();                                    
    virtual void* queryInterface(unsigned int iid) const;       

     
    virtual IArchive*   open(const std::string& file, IFileSystem* baseSystem,
                             bool flag);
    virtual const std::string& getExtensions() const;           
    virtual bool        canWrite() const;                       

    static IBase* create(unsigned int iid, IBase* outer);

private:
       
      int m_refCount;
};

}  
}  
}  

#endif  

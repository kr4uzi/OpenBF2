#line 1 "IO/File/UnixFileStream.h"
 
 

#ifndef IO_FILE_UNIXFILESTREAM_H      
#define IO_FILE_UNIXFILESTREAM_H

#include <string>

#include "IFileSystem.h"     

namespace dice {
namespace hfe {
namespace io {

class UnixFileSystem;

class UnixFileStream : public INonlinearStream
{
public:
    UnixFileStream(UnixFileSystem& fileSystem);
    UnixFileStream(const UnixFileStream& other);
    virtual ~UnixFileStream();                              

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual unsigned int read(void* buffer, unsigned int size);
    virtual unsigned int write(const void* buffer, unsigned int size);
    virtual int          skip(unsigned int offset);
    virtual int          getAvailableBytes();
    virtual IStream*     clone();
    virtual bool         canRead();
    virtual bool         canWrite();

     
    virtual int seek(SeekOrigin origin, int offset);
    virtual int getPosition();
    virtual int getSize();

     
     
     
    bool open(const std::string& name, FileMode mode, FileAccess access,
              unsigned int flags = 0);
    void close();

private:
    int             m_refCount;       
    int             m_fd;             
    FileAccess      m_access;         
    std::string     m_unknown10;      
    int             m_unknown14;      
    UnixFileSystem& m_fileSystem;     
};

}  
}  
}  

#endif  

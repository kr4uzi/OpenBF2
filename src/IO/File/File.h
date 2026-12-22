#line 1 "IO/File/File.h"
 

#ifndef IO_FILE_FILE_H      
#define IO_FILE_FILE_H

#include <string>
#include <sstream>

#include "IFileSystem.h"      

namespace dice {
namespace hfe {

 
 
 
 
 struct Vec2; struct Vec3; struct Vec4; 
typedef Vec2 Vec2;
typedef Vec3 Vec3;
typedef Vec4 Vec4;

namespace io {

 

class File
{
public:
    File();
    File(const std::string& path, IFileSystem::FileMode mode, IFileSystem::FileAccess access,
         unsigned int flags);
    ~File();

    bool open(const std::string& path, IFileSystem::FileMode mode, IFileSystem::FileAccess access,
              unsigned int flags);
    bool isOpen();
    void close();

     
    unsigned int read(void* buffer, unsigned int size);          
 
 
    unsigned int write(const void* buffer, unsigned int size);   

    int  seek(SeekOrigin origin, int offset);                    
    int  getPosition();                                          
    int  getAvailableBytes();                                    
    int  getSize();                                              

     
    IStream* getStream();

     
    bool read(unsigned int& v);
    bool read(int& v);
    bool read(unsigned short& v);
    bool read(short& v);
    bool read(unsigned char& v);
    bool read(char& v);
    bool read(float& v);
    bool read(double& v);
    bool read(bool& v);
    bool read(Vec2& v);
    bool read(Vec3& v);
    bool read(Vec4& v);

     
    bool write(unsigned int v);
    bool write(int v);
    bool write(unsigned short v);
    bool write(short v);
    bool write(unsigned char v);
    bool write(char v);
    bool write(float v);
    bool write(double v);
    bool write(bool v);
    bool write(const Vec2& v);
    bool write(const Vec3& v);
    bool write(const Vec4& v);

     
     
     
    bool read(std::string& out, char delimiter);
    bool read(std::wstring& out, wchar_t delimiter);
    bool write(const std::string& v);
     
    bool write(const std::wstring& v);
    unsigned int write(std::ostringstream& s);

private:
     
      INonlinearStream* m_file;     
};

}  
}  
}  

#endif  

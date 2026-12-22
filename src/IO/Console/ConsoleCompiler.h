#line 1 "IO/Console/ConsoleCompiler.h"
 
 
 
 
 
 

#ifndef IO_CONSOLE_CONSOLECOMPILER_H      
#define IO_CONSOLE_CONSOLECOMPILER_H

#include <string>

namespace dice {
namespace hfe {
namespace io {

class File;

class ConsoleCompiler
{
public:
    ConsoleCompiler(const std::string& fileName, bool writing);
    ~ConsoleCompiler();

 
 
    void setWorkingDir(const std::string&);    
    void addLine(const std::string&);          
    void executeCompiled();                    

private:
    File* m_file;
};

}  
}  
}  

#endif

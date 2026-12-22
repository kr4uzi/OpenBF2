/* RECON: partial 33:4528 */ #line 1 "IO/Console/ConsoleCompiler.cpp"
 
 
#include "ConsoleCompiler.h"
#include "../File/File.h"
#include "Console.h"

namespace dice { namespace hfe { namespace io {

 
ConsoleCompiler::ConsoleCompiler(const std::string& fileName, bool writing)
    : m_file(new File(fileName, static_cast<FileMode>(writing ? 0 : 2),
                      static_cast<FileAccess>(writing ? 2 : 0), 0))
/* RECON: different 33:50666 33:64747 */ {
}

ConsoleCompiler::~ConsoleCompiler()
{
    m_file->close();
    delete m_file;
}

 
 
void ConsoleCompiler::setWorkingDir(const std::string& directory)
/* RECON: different 33:17660 */ {
    const int size = static_cast<int>(directory.size());
    m_file->write("W", 1);
    m_file->write(size);
    m_file->write(directory.c_str(), static_cast<unsigned int>(size));
}

 
 
 
 
void ConsoleCompiler::addLine(const std::string& line)
{
    if (line.find("include ", 0) == 0) return;
    if (line.find("run ", 0)     == 0) return;
    if (line.find("rem ", 0)     == 0) return;

    const unsigned int size = static_cast<unsigned int>(line.size());
    m_file->write("E", 1);
    m_file->write(static_cast<int>(size + 1));
    m_file->write(line.c_str(), size);
    m_file->write("\n", 1);
}

 
 
void ConsoleCompiler::executeCompiled()
/* RECON: different 33:53042 */ {
    char buffer[1024];
    char tag;
    int size;
    while (m_file->getAvailableBytes() != 0)
    {
        m_file->read(&tag, 1);
        m_file->read(size);
        m_file->read(buffer, static_cast<unsigned int>(size));
        buffer[size] = '\0';
        if (tag == 'W')
            mainConsole->setWorkingPath(std::string(buffer));
        else
            mainConsole->executeLine(std::string(buffer), Console::ignoredString_,
                                     false, false, false, false, false);
    }
}

} } }


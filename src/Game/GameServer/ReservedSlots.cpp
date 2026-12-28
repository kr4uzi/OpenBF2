/* RECON: partial 33:701 */ #line 1 "Game/GameServer/ReservedSlots.cpp"
 
 
 
#include <iostream>
#include "ServerSettings.h"
#include "../../IO/Console/Console.h"     
#include "../../IO/File/FileManager.h"    
#include "../../IO/Stream/IStream.h"
#include <algorithm>
#include <sstream>

namespace dice {
namespace hfe {

ReservedSlots::ReservedSlots()
{
}

 
ReservedSlots::~ReservedSlots()
{
}

 
 
 
ReservedSlots* ReservedSlots::instance()
/* RECON: different 33:19749 */ {
    static ReservedSlots obj;
    return &obj;
}

 
 
 
 
const std::string& ReservedSlots::getConfigFile() const
{
    return m_configFile;
}

 
 
 
void ReservedSlots::setConfigFile(const std::string& configFile)
{
    m_configFile.assign(configFile);
}

 
 
bool ReservedSlots::load()
{
    if (m_configFile.empty()
        || !io::fileManager->fileExists(m_configFile))     
        return false;

    const bool useRelative = io::mainConsole->getUseRelativePaths();
    io::mainConsole->setUseRelativePaths(false);

    io::mainConsole->run(m_configFile, "", "", "", "", "", "", "", "",
                         io::Console::ignoredString_);     

    io::mainConsole->setUseRelativePaths(useRelative);
    return true;                                           
}

 
bool ReservedSlots::save()
/* RECON: different 33:52732 */ {
    if (m_configFile.empty())
        return false;
    io::IStream* stream = io::fileManager->open(m_configFile,
        static_cast<io::FileMode>(0), io::FILEACCESS_2, 0);
    if (!stream)
        return false;
    std::ostringstream script;
    save(script);
    const std::string text = script.str();
    const unsigned int written = stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
    stream->release();
    return written == text.size();
}

 
void ReservedSlots::save(std::ostream& stream)
{
    for (std::vector<std::string>::const_iterator it = m_nicks.begin(); it != m_nicks.end(); ++it)
        stream << "reservedSlots.addNick \"" << *it << '"' << std::endl;
}

 
void ReservedSlots::clear()
{
    m_nicks.clear();
}

 
std::string ReservedSlots::list()
{
    std::vector<std::string>::const_iterator it = m_nicks.begin();
    std::string result;
    for (; it != m_nicks.end(); ++it)
    {
        result += *it;
        result += "\n";
    }
    return result;
}

 
void ReservedSlots::addNick(const std::string& nick)
/* RECON: different 33:24443 */ {
    std::string name = nick;
    const std::string::size_type space = name.find(" ");
    if (space != std::string::npos)
        name = name.substr(space + 1);
    if (std::find(m_nicks.begin(), m_nicks.end(), name) == m_nicks.end())
        m_nicks.push_back(name);
}

 
void ReservedSlots::removeNick(const std::string& nick)
/* RECON: different 33:11076 */ {
    const std::vector<std::string>::iterator it = std::find(m_nicks.begin(), m_nicks.end(), nick);
    if (it != m_nicks.end())
        m_nicks.erase(it);
}

 
bool ReservedSlots::isNickReserved(const std::string& nick) const
/* RECON: different 33:61297 */ {
    for (std::vector<std::string>::const_iterator it = m_nicks.begin(); it != m_nicks.end(); )
    {
        std::string name = nick;
        const std::string::size_type space = name.find(" ");
        if (space != std::string::npos)
            name = name.substr(space + 1, name.length());
        if (*it == name)
            return true;
        ++it;
    }
    return false;
}

 
ReservedSlots* reservedSlots = ReservedSlots::instance();    

}  
}  

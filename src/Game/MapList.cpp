/* RECON: partial 33:125 */ #line 1 "Game/MapList.cpp"
 

#include "MapList.h"

#include "IGame.h"                      
#include "IModInfo.h"                   
#include "../Core/Ids.h"                
#include "../Core/ClassManager.h"       
#include "../Core/StringUtil.h"         
#include "../Core/Debug.h"
#include "../IO/Console/Console.h"       
#include "../IO/File/FileManager.h"       
#include "../IO/Stream/IStream.h"
#include <sstream>

#include <string.h>                     

namespace dice {
namespace hfe {

extern ClassManager* classManager;      
                                        
MapList::MapList()
/* RECON: different 33:29410 33:64830 */ {
    m_currentMap = -1;           
    m_dirty = false;             
    m_dataBlockValid = false;    
    m_dataBlockSize = 0;         
    m_dataBlock = 0;             
    m_modifiableOverride = false;    
     
     
}

 
 
MapList* MapList::instance()
/* RECON: different 33:46860 */ {
    static MapList s;
    return &s;
}

 
MapList* mapList = MapList::instance();

 
 
 
bool MapList::save() const
/* RECON: different 33:13188 */ {
    if (m_configFile.empty())
        return false;
    io::IStream* stream = io::fileManager->open(m_configFile, (io::FileMode)0, (io::FileAccess)2, 0);
    if (!stream)
        return false;
    std::stringstream script(std::ios::in | std::ios::out);
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
        script << "maplist.append \"" << it->name << "\" \"" << it->gameMode << "\" " << it->mapSize
               << std::endl;
    std::string text = script.str();
    const unsigned int written = stream->write(text.data(), (unsigned int)text.size());
    stream->release();
    return written == text.size();
}

 
int  MapList::getMapCount() const  { return (int)m_entries.size(); }       
int  MapList::getCurrentMap() const { return m_currentMap; }
bool MapList::isDirty() const      { return m_dirty; }
void MapList::setDirty(bool v)     { m_dirty = v; }
void MapList::internalSetDirty()   { m_dirty = true; m_dataBlockValid = false; }

 
int MapList::getIndexFromName(const std::string& name) const
{
    int index = 0;
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end();
         ++it, ++index)
        if (name == it->name)
            return index;
    return -1;
}

 
 
 
}  
}  
namespace {
 
void write_raw(unsigned char*& p, unsigned short v)
/* RECON: unverified */ {
    *reinterpret_cast<unsigned short*>(p) = v;
    p += 2;
}
 
void write_raw(unsigned char*& p, const void* src, unsigned int n)
/* RECON: unverified */ {
    memcpy(p, src, n);
    p += n;
}
 
void write_raw(unsigned char*& p, const std::string& s)
/* RECON: unverified */ {
    const unsigned short length = static_cast<unsigned short>(s.length());
    write_raw(p, length);
    write_raw(p, s.c_str(), length);
}

 
 
void read_raw(unsigned char const*& p, unsigned short* v)
/* RECON: unverified */ {
    *v = *reinterpret_cast<const unsigned short*>(p);
    p += 2;
}
 
 
inline void write_raw(unsigned char*& p, short v)
/* RECON: unverified */ {
    *reinterpret_cast<short*>(p) = v;
    p += 2;
}

 
inline void read_raw(unsigned char const*& p, short* v)
/* RECON: unverified */ {
    *v = *reinterpret_cast<const short*>(p);
    p += 2;
}
 
void read_raw(unsigned char const*& p, std::string* s)
/* RECON: unverified */ {
    unsigned short length = 0;
    read_raw(p, &length);
    *s = std::string(reinterpret_cast<const char*>(p), length);
    p += length;
}
}  

namespace dice {
namespace hfe {

unsigned char* MapList::generateDataBlock() const
/* RECON: different 33:28715 */ {
    unsigned int size = 4;                                                 
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
        size += static_cast<unsigned int>(it->name.length() + it->gameMode.length()) + 4 + 2;
    m_dataBlockSize = static_cast<int>(size);

    unsigned char* block = new unsigned char[size];
    unsigned char* p = block;
    write_raw(p, static_cast<unsigned short>(m_entries.size()));
    write_raw(p, static_cast<unsigned short>(m_currentMap));
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
    {
        write_raw(p, it->name);
        write_raw(p, it->gameMode);
        write_raw(p, it->mapSize);
    }
    return block;
}

 
 
 
void MapList::updateFromDataBlock(const unsigned char* data, unsigned int  )
/* RECON: different 33:28453 */ {
    m_entries.clear();

    const unsigned char* p = data;
    unsigned short count      = 0;
    unsigned short currentMap = 0;
    read_raw(p, &count);
    read_raw(p, &currentMap);

    for (unsigned short i = 0; i < count; ++i)
    {
        Entry entry;
        read_raw(p, &entry.name);
        read_raw(p, &entry.gameMode);
        read_raw(p, &entry.mapSize);
        m_entries.push_back(entry);
    }

    m_currentMap = currentMap;
}

 
void MapList::assertDataBlockValid() const
{
    if (!m_dataBlockValid)
    {
        if (m_dataBlock)
            delete[] m_dataBlock;
        m_dataBlock = generateDataBlock();
        m_dataBlockValid = true;
    }
}

int MapList::getDataBlockSize() const
{
    assertDataBlockValid();
    return m_dataBlockSize;
}

const unsigned char* MapList::getDataBlock() const
{
    assertDataBlockValid();
    return m_dataBlock;
}

 
 
bool MapList::validateIndex(int idx) const
/* RECON: different 33:58425 */ {
    return idx >= 0 && idx < (int)m_entries.size();
}

 
 
bool MapList::isModifiable() const
/* RECON: different 33:35285 */ {
    if (game && game->queryInterface(IID_IGameServer))
        return true;
    return m_modifiableOverride;
}

 
 
void MapList::setCurrentMap(int idx, bool modifiableOverride)
/* RECON: different 33:68084 */ {
    bool saved = m_modifiableOverride;
    if (modifiableOverride)
        m_modifiableOverride = modifiableOverride;
    if (!isModifiable())
    {
        m_modifiableOverride = saved;
        return;
    }
    m_currentMap = idx;              
    internalSetDirty();
    m_modifiableOverride = saved;
}

 
const MapList::Entry* MapList::getEntry(int idx) const
/* RECON: different 33:26379 */ {
    if (!validateIndex(idx))
        return 0;
    return &m_entries[idx];
}

 
 
bool MapList::moveDown(int index)
/* RECON: different 33:40029 */ {
    if (!validateIndex(index))
        return false;
    const std::size_t count = m_entries.size();
    if (static_cast<std::size_t>(index) > count - 2 || count <= 1)
        return false;
    const Entry* entry = getEntry(index);
    m_entries.insert(m_entries.begin() + index + 2, *entry);
    removeEntry(index, false);
    return true;
}

 
bool MapList::moveUp(int index)
/* RECON: different 33:67034 */ {
    if (!validateIndex(index) || index <= 0)
        return false;
    const Entry* entry = getEntry(index);
    m_entries.insert(m_entries.begin() + index - 1, *entry);
    removeEntry(index + 1, false);
    return true;
}

 
 
bool MapList::isCurrentEntryPlasma() const
/* RECON: different 33:19007 */ {
    if (!getEntry(m_currentMap))
        return false;
    IModInfo* modInfo = static_cast<IModInfo*>(classManager->getSingleton("ModInfo"));
    if (!modInfo)
        return false;
    const IModInfo::Map* map = modInfo->findMapFromCurrentMod(
        mapList->getEntry(mapList->getCurrentMap())->name);
    return map ? map->plasma : false;
}

 
 
 
std::string MapList::formatListForConsole(bool bare) const
/* RECON: different 33:11279 */ {
    std::ostringstream out;
    int index = 0;
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
    {
        if (bare)
        {
            out << it->name << " " << it->gameMode << " " << it->mapSize << "\n";
        }
        else
        {
            out << index << ": \"" << it->name << "\" " << it->gameMode;
            if (it->mapSize)
                out << " " << it->mapSize;
            out << "\n";
        }
        ++index;
    }
    return out.str();
}

 
 
 
bool MapList::checkIfValidEntry(const std::string& mapName, const std::string& gameMode)
/* RECON: different 33:28158 */ {
    IModInfo* modInfo = (IModInfo*)classManager->getSingleton("ModInfo");     
    if (!modInfo)
        return false;

    const IModInfo::Map* map = modInfo->findMapFromCurrentMod(mapName);       
    if (!map)
    {
        Debug(DEBUGTYPE_1, "Game/MapList.cpp", 277, "")
            << "could not add to maplist. map not found:" << mapName << " gameMode:" << gameMode;
        return false;
    }

    bool foundGameMode = false;
    if (compareIgnoreCase(gameMode, "sp1") != 0)
    {
         
         
        for (std::vector<IModInfo::GameMode>::const_iterator it = map->gameModes.begin();
             it != map->gameModes.end(); ++it)
        {
            if (compareIgnoreCase(it->name, gameMode) == 0)
            {
                foundGameMode = true;
                break;
            }
        }

         
        std::string modPath = modInfo->getCurrentModPath();                   
        bool stockMod = (compareIgnoreCase(modPath, "mods/bf2") == 0)
                     || (compareIgnoreCase(modPath, "mods/xpack") == 0);
        if (stockMod && !m_entries.empty())
        {
            if (compareIgnoreCase(m_entries.front().gameMode, gameMode) != 0)
            {
                Debug(DEBUGTYPE_1, "Game/MapList.cpp", 306, "")
                    << "could not add to maplist. game mode must be the same:" << mapName
                    << " gameMode:" << gameMode;
                return false;
            }
        }
    }
    else
    {
        foundGameMode = true;
    }

    if (!foundGameMode)
    {
        Debug(DEBUGTYPE_1, "Game/MapList.cpp", 317, "")
            << "could not add to maplist. gameMode not found:" << mapName
            << " gameMode:" << gameMode;
        return false;
    }
    return true;
}

 
bool MapList::appendEntry(const std::string& name, const std::string& gameMode,
                          int mapSize, bool modifiableOverride)
/* RECON: different 33:65824 */ {
    unsigned short clamped = 0;
    if (mapSize >= 0)
    {
        clamped = static_cast<unsigned short>(mapSize);
        if (mapSize >= 65)
            clamped = 64;
    }

    if (!checkIfValidEntry(name, gameMode))
        return false;

    bool saved = m_modifiableOverride;
    if (modifiableOverride)
        m_modifiableOverride = modifiableOverride;
    if (!isModifiable())
    {
        m_modifiableOverride = saved;
        return false;
    }

    Entry e;
    e.name = name;
    e.gameMode = gameMode;
    e.mapSize = clamped;
    m_entries.push_back(e);

    internalSetDirty();
    m_modifiableOverride = saved;
    return true;
}

 
 
bool MapList::insertEntry(int idx, const std::string& name, const std::string& gameMode,
                          int mapSize, bool modifiableOverride)
/* RECON: different 33:68013 */ {
    unsigned short clamped = 0;
    if (mapSize >= 0)
    {
        clamped = static_cast<unsigned short>(mapSize);
        if (mapSize >= 65)
            clamped = 64;
    }

    if (!checkIfValidEntry(name, gameMode))
        return false;

    bool saved = m_modifiableOverride;
    if (modifiableOverride)
        m_modifiableOverride = modifiableOverride;

    if (!validateIndex(idx))
    {
        m_modifiableOverride = saved;
        return false;
    }
    if (!isModifiable())
    {
        m_modifiableOverride = saved;
        return false;
    }

    Entry e;
    e.name = name;
    e.gameMode = gameMode;
    e.mapSize = clamped;
    m_entries.insert(m_entries.begin() + idx, e);

    if (idx <= m_currentMap)
        ++m_currentMap;              

    internalSetDirty();
    m_modifiableOverride = saved;
    return true;
}

 
 
 
bool MapList::removeEntry(int idx, bool modifiableOverride)
/* RECON: different 33:21238 */ {
    const bool saved = m_modifiableOverride;
    if (modifiableOverride)
        m_modifiableOverride = modifiableOverride;

    if (!validateIndex(idx) || !isModifiable())
    {
        m_modifiableOverride = saved;
        return false;
    }

    internalSetDirty();
    m_entries.erase(m_entries.begin() + idx);
    if (idx <= m_currentMap)
        --m_currentMap;

    m_modifiableOverride = saved;
    return true;
}

 
 
MapList* MapList::consoleReadAccess()
/* RECON: unverified 33:21002 */ {
    return mapList;                                        
}

MapList* MapList::consoleWriteAccess()
/* RECON: unverified 33:35027 */ {
    if (!mapList->isModifiable())
        return 0;
    return mapList;
}

 
bool MapList::clear(bool modifiableOverride)
/* RECON: different 33:30807 */ {
    const bool saved = m_modifiableOverride;               
    if (modifiableOverride)
        m_modifiableOverride = modifiableOverride;         

    if (!isModifiable())
    {
        m_modifiableOverride = saved;
        return false;                                      
    }

    m_currentMap = -1;                                     
    m_entries.clear();
    internalSetDirty();

    m_modifiableOverride = saved;
    return true;                                           
}

 
 
 
bool MapList::load(bool modifiableOverride)
/* RECON: unverified 33:22571 */ {
    if (m_configFile.empty())                              
        return false;

    internalSetDirty();                                    

    const bool saved = m_modifiableOverride;               
    if (modifiableOverride)
        m_modifiableOverride = modifiableOverride;
    if (isModifiable())
        clear(false);                                      

    const bool useRelative = io::mainConsole->getUseRelativePaths();
    io::mainConsole->setUseRelativePaths(false);

    const bool ok = io::mainConsole->run(m_configFile, "", "", "", "", "", "", "", "",
                                         io::Console::ignoredString_);    

    io::mainConsole->setUseRelativePaths(useRelative);
    m_modifiableOverride = saved;
    return ok;
}

}  
}  
/* RECON: missing 33:10723 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE15_M_pop_back_auxEv */
/* RECON: missing 33:12101 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE5eraseESt15_Deque_iteratorIS2_RS2_PS2_E */
/* RECON: missing 33:17506 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE13_M_insert_auxESt15_Deque_iteratorIS2_RS2_PS2_ERKS2_ */
/* RECON: missing 33:21976 _ZNSt11_Deque_baseIN4dice3hfe12MapListEntryESaIS2_EE17_M_initialize_mapEj */
/* RECON: missing 33:25784 _ZNSt11_Deque_baseIN4dice3hfe12MapListEntryESaIS2_EE15_M_create_nodesEPPS2_S6_ */
/* RECON: missing 33:31378 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE17_M_reallocate_mapEjb */
/* RECON: missing 33:41142 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE17_M_push_front_auxERKS2_ */
/* RECON: missing 33:42322 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE16_M_push_back_auxERKS2_ */
/* RECON: missing 33:42943 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE5clearEv */
/* RECON: missing 33:58781 _ZNSt11_Deque_baseIN4dice3hfe12MapListEntryESaIS2_EE16_M_destroy_nodesEPPS2_S6_ */
/* RECON: missing 33:60759 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE16_M_pop_front_auxEv */
/* RECON: missing 33:64668 _ZNSt5dequeIN4dice3hfe12MapListEntryESaIS2_EE6insertESt15_Deque_iteratorIS2_RS2_PS2_ERKS2_ */
/* RECON: missing 33:68333 _ZNSt11_Deque_baseIN4dice3hfe12MapListEntryESaIS2_EED2Ev */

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
#include <iostream>
#include <sstream>

#include <string.h>                     

namespace dice {
namespace hfe {

extern ClassManager* classManager;      
                                        
static int stub_1(int*) /* RECON: stub 33:35027 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }  
MapList::MapList()
    : m_currentMap(-1)
{
    m_dirty = false;             
    m_dataBlockValid = false;    
    m_dataBlockSize = 0;         
    m_dataBlock = 0;             
    m_modifiableOverride = false;


}

MapList::~MapList()
{
    delete[] m_dataBlock;
}

MapList* MapList::instance()
/* RECON: different 33:46860 */ {
    static MapList obj;
    return &obj;
}


MapList* mapList = MapList::instance();

 
 
 

 
int  MapList::getCurrentMap() const { return m_currentMap; }
int MapList::getIndexFromName(const std::string& name) const
{
    int index = 0;
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end();
         ++it, ++index)
        if (name == it->name)
            return index;
    return -1;
}
bool MapList::isDirty() const      { return m_dirty; }
void MapList::setDirty(bool v)     { m_dirty = v; }

 
void MapList::internalSetDirty()   { m_dirty = true; m_dataBlockValid = false; }

 
 
 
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

 
 
MapList* MapList::consoleReadAccess()
{
    return mapList;                                        
}

 
 
MapList* MapList::consoleWriteAccess()
{
    if (!mapList->isModifiable())
        return 0;
    return mapList;
}

 
 
bool MapList::isModifiable() const
/* RECON: different 33:35285 */ {
    bool result = false;
    if (game)
    {
        if (game->queryInterface(IID_IGameServer))
            result = true;
    }
    else if (m_modifiableOverride)
    {
        result = true;
    }
    return result;
}


bool MapList::load(bool modifiableOverride)
{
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

bool MapList::save() const
{
    if (m_configFile.empty())
        return false;
    io::IStream* stream = io::fileManager->open(m_configFile, (io::FileMode)0, (io::FileAccess)2, 0);
    if (!stream)
        return false;
    std::stringstream script;
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
    {
        const Entry& entry = *it;
        script << "maplist.append \"" << entry.name << "\" \"" << entry.gameMode << "\" " << entry.mapSize
               << std::endl;
    }
    std::string text = script.str();
    const unsigned int written = stream->write(text.c_str(), (unsigned int)text.size());
    stream->release();
    return written == text.size();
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
{
    if (!validateIndex(idx))
        return 0;
    std::deque<Entry>::const_iterator it = m_entries.begin();
    it += idx;
    return &*it;
}

 
 
bool MapList::clear(bool modifiableOverride)
{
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

 
 
 
bool MapList::removeEntry(int idx, bool modifiableOverride)
{
    const bool saved = m_modifiableOverride;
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

    internalSetDirty();
    std::deque<Entry>::iterator it = m_entries.begin();
    it += idx;
    m_entries.erase(it);
    if (idx <= m_currentMap)
        --m_currentMap;

    m_modifiableOverride = saved;
    return true;
}


bool MapList::moveDown(int index) // [CHOSEN, not recovered] place in file chosen for register state
/* RECON: different 33:40029 */ {
    if (validateIndex(index))
    {
        const std::size_t count = m_entries.size();
        if (static_cast<std::size_t>(index) <= count - 2 && count > 1)
        {
            const Entry* entry = getEntry(index);
            std::deque<Entry>::iterator it = m_entries.begin();
            it += index + 2;
            m_entries.insert(it, *entry);
            removeEntry(index, false);
            return true;
        }
    }
    return false;
}

 
 
 

bool MapList::moveUp(int index) // [CHOSEN, not recovered] place in file chosen for register state
{
    if (!validateIndex(index))
        return false;
    if (index <= 0)
        return false;
    const Entry* entry = getEntry(index);
    std::deque<Entry>::iterator it = m_entries.begin();
    it += index - 1;
    m_entries.insert(it, *entry);
    removeEntry(index + 1, false);
    return true;
}




std::string MapList::formatListForConsole(bool bare) const
{
    std::stringstream out;
    int index = 0;
    for (std::deque<Entry>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
    {
        const Entry& entry = *it;
        std::ostringstream size;
        if (entry.mapSize)
            size << " " << entry.mapSize;
        else
            size << "";
        if (!bare)
            out << index++ << ": \"" << entry.name << "\" " << entry.gameMode << size.str() << '\n';
        else
            out << entry.name << " " << entry.gameMode << " " << entry.mapSize << '\n';
    }
    return out.str();
}


bool MapList::checkIfValidEntry(const std::string& mapName, const std::string& gameMode)
{
    IModInfo* modInfo = (IModInfo*)classManager->getSingleton("ModInfo");     
    if (!modInfo)
        return false;

    const IModInfo::Map* map = modInfo->findMapFromCurrentMod(mapName);       
    if (!map)
    {
        Debug(DEBUGTYPE_1, "Game/MapList.cpp", 277, "").getStream() // [CHOSEN, not recovered] getStream form not proven here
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
        if (compareIgnoreCase(modPath, "mods/bf2") == 0
            || compareIgnoreCase(modPath, "mods/xpack") == 0)
        {
            if (!m_entries.empty()
                && compareIgnoreCase(m_entries.begin()->gameMode, gameMode) != 0)
            {
                Debug(DEBUGTYPE_1, "Game/MapList.cpp", 306, "").getStream() // [CHOSEN, not recovered] getStream form not proven here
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
        Debug(DEBUGTYPE_1, "Game/MapList.cpp", 317, "").getStream()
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

 
 
int  MapList::getMapCount() const  { return (int)m_entries.size(); } // [CHOSEN, not recovered] place in file chosen for register state


bool MapList::validateIndex(int idx) const
{
    return idx >= 0 && static_cast<unsigned int>(idx) < m_entries.size();
}




bool MapList::isCurrentEntryPlasma() const
/* RECON: different 33:19007 */ {
    if (getEntry(m_currentMap))
    {
        IModInfo* modInfo = static_cast<IModInfo*>(classManager->getSingleton("ModInfo"));
        if (modInfo)
        {
            char levelName[288];  // [CHOSEN, not recovered] unused buffer for frame size only
            const IModInfo::Map* map = modInfo->findMapFromCurrentMod(
                mapList->getEntry(mapList->getCurrentMap())->name);
            return map && map->plasma;
        }
    }
    return false;
}

 
 


}
}

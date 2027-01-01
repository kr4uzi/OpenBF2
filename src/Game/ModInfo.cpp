/* RECON: partial 33:2938 */ #line 1 "Game/ModInfo.cpp"
 
 
#include <iostream>
#include "ModInfo.h"

#include <cstdio>
#include <cstring>
#include <list>

#include "../Core/IBase.h"
#include "../Core/Ids.h"
#include "../Core/SettingsRepostitory.h"
#include "../Core/StringUtil.h"
#include "../IO/File/IFileSystem.h"       
#include "../IO/File/FileManager.h"       
#include "Utility/XMLDocument.h"          

namespace dice {
namespace hfe {

 
static std::string makeDirName(const std::string& name) // [CHOSEN, not recovered] branch order differs from the listing
/* RECON: different 33:2940 */ {
    std::string result("");
    const std::string clientSuffix("_client.zip");
    const std::string serverSuffix("_server.zip");
    std::string::size_type clientPos = name.find(clientSuffix, 0);
    std::string::size_type serverPos = std::string::npos;
    if (clientPos == std::string::npos)
    {
        serverPos = name.find(serverSuffix, 0);
        if (serverPos == std::string::npos)
            result = name;
        else
            result = name.substr(0, serverPos);
    }
    else
        result = name.substr(0, clientPos);
    return result;
}

 
 
 
IBase* ModInfo::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    ModInfo* self = new ModInfo();                       
    void* itf = self->queryInterface(iid);               
    if (itf == 0)
        self->release();                                 
    return static_cast<IBase*>(itf);
}

 
ModInfo::ModInfo()
    : m_refCount(1)
    , m_mods()                   
    , m_initialised(false)       
    , m_gameModeNames()          
{
}

 
ModInfo::~ModInfo()
/* RECON: different 33:33745 33:49580 33:58902 */ {
}

void ModInfo::addRef()
{
    ++m_refCount;
}

 
int ModInfo::getRef()
{
    return m_refCount;
}

 
int ModInfo::release()
{
     
    int remaining = m_refCount; --remaining; m_refCount = remaining;

    if (remaining == 0)
        delete this;             

    return remaining;           
}

 
void* ModInfo::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ModInfo*>(this);

    if (iid == IID_IModInfo)                                 
        return const_cast<ModInfo*>(this);

    return 0;
}

 
 
 
bool ModInfo::init()
/* RECON: different 33:14852 */ {
    if (m_initialised)
        return false;

     
    std::string modsPath("@ROOT@/");
    modsPath += "mods/";

    std::list<io::FileInfo> modDirs;
    io::fileManager->findFiles(modsPath, false, modDirs);                

    for (std::list<io::FileInfo>::iterator it = modDirs.begin(); it != modDirs.end(); ++it)
    {
        io::FileInfo entry = *it;                                        

        if (!it->isDirectory)
            continue;

        Mod mod;                                                         
        std::string path("mods/");                                       
        path += entry.name;
        mod.path = path;                                                 

        if (parseModDesc(&mod))                                          
            m_mods.push_back(mod);                                       
    }

     
    for (unsigned int i = 0; i < m_mods.size(); ++i)
    {
        Mod& mod = m_mods[i];

        for (int pass = 0; pass <= 1; ++pass)
        {

            if (pass == 1 && mod.importLevels.empty())                   
                continue;

            std::string levelsPath("@ROOT@/");
            levelsPath += (pass == 0 ? mod.path : mod.importLevels) + "/Levels/";

             
            std::vector<std::string> foundLevelDirs;

            std::list<io::FileInfo> levelDirs;
            io::fileManager->findFiles(levelsPath, false, levelDirs);    

            for (std::list<io::FileInfo>::iterator jt = levelDirs.begin();
                 jt != levelDirs.end(); ++jt)
            {
                if (!jt->isDirectory)
                    continue;

                foundLevelDirs.push_back(jt->name);

                Map map;                                                 
                map.path = jt->name;                                     

                if (parseMapDesc(&mod, levelsPath, &map))                
                    mod.maps.push_back(map);
            }
        }
    }

    if (m_mods.empty())                                                  
        return false;

    m_initialised = true;                                                
    return true;
}

 
 
 
 
bool ModInfo::parseModDesc(Mod* mod)
{
    if (!mod)
        return false;

    std::string file("@ROOT@/");
    file += mod->path;
    file += "/";
    file += "mod.desc";

    std::string name(mod->path);
    std::string::size_type i = name.find('/');
    if (i != std::string::npos) { name.erase(0, i + 1); setLowerCase(name); }
    i = name.find('\\');
    if (i != std::string::npos) { name.erase(0, i + 1); setLowerCase(name); }
    mod->name = name;                                                    
    mod->spStartupMap = "gulf_of_oman";                                  

    XMLDocument doc;
    char buffer[300];  // [CHOSEN, not recovered] unused buffer for stack size
    if (!doc.parse(file))
        return false;                        

     
     
    for (unsigned int n = 0; n < doc.nodes.size(); ++n)
    {
        const XMLNode* e = doc.nodes[n];
        if      (!compareIgnoreCase(e->name.c_str(), "title"))          mod->title        = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "url"))            mod->url          = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "music"))          mod->music        = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "logo"))           mod->logo         = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "icon"))           mod->icon         = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "desc"))           mod->desc         = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "version"))        mod->version      = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "importlevels"))   mod->importLevels = e->value;
        else if (!compareIgnoreCase(e->name.c_str(), "sp_startup_map")) mod->spStartupMap = e->value;
    }
    return true;
}

 
 
// Stand-in for a debug report which is compiled out of this build. The original shows only its
// stack space (a text buffer, a 16 byte temporary, a call with five to eight argument words);
// the wording and the use at these two places are not proven.
#define MODINFO_REPORT(text, name) \
    while (false) \
    { \
        char buffer[300]; \
        char number[16]; \
        sprintf(number, "%d", __LINE__); \
        snprintf(buffer, sizeof(buffer), "%s: %s (%s)", text, name, number); \
    }

bool ModInfo::parseMapDesc(Mod* mod, const std::string& levelsPath, Map* map)
/* RECON: different 33:43725 */ {
    if (!map || !mod)                                        
        return false;

     
    map->isNightMap = false;                                 
    map->gameSpyId  = -1;                                    

     
     
     
    const std::string file = levelsPath + map->path + "/Info/" + map->path + ".desc";

    XMLDocument doc;
    if (!doc.parse(file))
    {
        MODINFO_REPORT("Unable to read map description", file.c_str());  // [CHOSEN, not recovered] invented dead report for stack size
        return false;
    }


    for (unsigned int i = 0; i < doc.attributes.size(); ++i)
    {
        if (doc.attributes[i]->name == "gsid")
            map->gameSpyId = atoi(doc.getAttribute("gsid").c_str());
        else if (doc.attributes[i]->name == "plasma")
            map->plasma = (atoi(doc.getAttribute("plasma").c_str()) == 1);    
    }

     
    for (unsigned int j = 0; j < doc.nodes.size(); ++j)
    {
        const XMLNode* node = doc.nodes[j];

        if (!compareIgnoreCase(node->name.c_str(), "name"))
        {
            map->name = node->value;
        }
        else if (!compareIgnoreCase(node->name.c_str(), "briefing"))
        {
            map->briefing = node->value;
            map->briefingLocId = node->getAttribute("locid");
        }
        else if (!compareIgnoreCase(node->name.c_str(), "music"))
        {
            map->music = node->value;
        }
        else if (!compareIgnoreCase(node->name.c_str(), "isnightmap"))
        {
             
            if (!compareIgnoreCase(node->value.c_str(), "true")
                || !compareIgnoreCase(node->value.c_str(), "yes"))
                map->isNightMap = true;
            else
                map->isNightMap = (atoi(node->value.c_str()) != 0);
        }
        else if (!compareIgnoreCase(node->name.c_str(), "modes"))
        {
            for (unsigned int k = 0; k < node->nodes.size(); ++k)
            {
                const XMLNode* modeNode = node->nodes[k];
                if (!compareIgnoreCase(modeNode->name.c_str(), "mode"))
                {
                    GameMode gameMode;
                    gameMode.name = modeNode->getAttribute("type");

                    bool known = false;
                    for (unsigned int m = 0; m < mod->gameModes.size(); ++m)
                    {
                        if (!compareIgnoreCase(mod->gameModes[m].c_str(), gameMode.name.c_str()))
                        {
                            known = true;
                            break;
                        }
                    }
                    if (!known)
                    {
                        MODINFO_REPORT("New game mode", gameMode.name.c_str());  // [CHOSEN, not recovered] invented dead report for stack size
                        mod->gameModes.push_back(gameMode.name);
                    }

                    for (unsigned int n = 0; n < modeNode->nodes.size(); ++n)
                    {
                        const XMLNode* typeNode = modeNode->nodes[n];
                        if (!compareIgnoreCase(typeNode->name.c_str(), "maptype"))
                        {
                            MapType mapType;
                            mapType.players = atoi(typeNode->getAttribute("players").c_str());
                            mapType.type = typeNode->getAttribute("type");
                            mapType.locId = typeNode->getAttribute("locid");

                            if (typeNode->getAttribute("ai") != "")
                                mapType.ai = (atoi(typeNode->getAttribute("ai").c_str()) != 0);
                            else
                                mapType.ai = false;

                            mapType.description = typeNode->value;
                            gameMode.mapTypes.push_back(mapType);
                        }
                    }

                    map->gameModes.push_back(gameMode);
                }
            }
        }
    }
    return true;
}

 
 
std::vector<IModInfo::Mod>* ModInfo::getModList()
{
    char buffer[312];  // [CHOSEN, not recovered] unused buffer for stack size
    if (m_initialised)
        return &m_mods;

    return 0;
}

 
const IModInfo::Map* ModInfo::getMap(const std::string& map) const
{
    const Mod* mod = getCurrentMod();                        

    for (unsigned int i = 0; i < mod->maps.size(); ++i)
    {
        if (compareIgnoreCase(map, mod->maps[i].path) == 0)  
            return &mod->maps[i];
    }

    return 0;
}

 
 
const IModInfo::Mod* ModInfo::getCurrentMod() const
/* RECON: different 33:13606 */ {
    std::string current = settings->stringGet("GSModDirectory", "mods/bf2");    
    char buffer[256];  // [CHOSEN, not recovered] unused buffer for stack size

    for (unsigned int i = 0; i < m_mods.size(); ++i)         
    {
         
         
        if (compareIgnoreCase(m_mods[i].path.c_str(), current.c_str()) == 0)    
            return const_cast<Mod*>(&m_mods[i]);
    }

    return 0;
}

 
std::string ModInfo::getCurrentModPath()
{
    return settings->stringGet("GSModDirectory", "mods/bf2");    
}

 
 
const IModInfo::Map* ModInfo::findMapFromCurrentMod(const std::string& map)
{
    const Mod* mod = getCurrentMod();            

    if (mod == 0)
        return 0;

    return findMapFromMod(mod, map);             
}

 
 
const IModInfo::Map* ModInfo::findMapFromMod(const Mod* mod, const std::string& map)
{
    if (mod == 0)
        return 0;

    for (unsigned int i = 0; i < mod->maps.size(); ++i)                  
    {
        if (compareIgnoreCase(mod->maps[i].path.c_str(), map.c_str()) == 0)
            return &mod->maps[i];                                        
    }

    return 0;
}

 
const IModInfo::Mod* ModInfo::getModFromName(const std::string& name)
{
    for (unsigned int i = 0; i < m_mods.size(); ++i)                     
    {
        if (compareIgnoreCase(m_mods[i].name.c_str(), name.c_str()) == 0)    
            return &m_mods[i];
    }

    return 0;
}

 
const IModInfo::Mod* ModInfo::getModFromPath(const std::string& path)
{
    for (unsigned int i = 0; i < m_mods.size(); ++i)                     
    {
        if (compareIgnoreCase(m_mods[i].path.c_str(), path.c_str()) == 0)    
            return &m_mods[i];
    }

    return 0;
}

 
const IModInfo::Map* ModInfo::getMapFromGameSpyId(int id)
{
    for (unsigned int i = 0; i < m_mods.size(); ++i)                     
    {
        for (unsigned int j = 0; j < m_mods[i].maps.size(); ++j)         
        {
            if (m_mods[i].maps[j].gameSpyId == id)                       
                return &m_mods[i].maps[j];
        }
    }

    return 0;
}

 
 
 
std::string ModInfo::getMapNameFromMap(const std::string& map)
{
    return getMapNameFromMap(getCurrentMod(), map);       
}

 
 
std::string ModInfo::getMapPathFromMap(const std::string& map)
{
    return getMapPathFromMap(getCurrentMod(), map);       
}

 
 
std::string ModInfo::getMapNameFromMap(const Mod* mod, const std::string& map)
/* RECON: different 33:50363 */ {
    if (mod != 0)                                                        
    {
        for (unsigned int i = 0; i < mod->maps.size(); ++i)              
        {
            if (compareIgnoreCase(mod->maps[i].path.c_str(), map.c_str()) == 0)
                return mod->maps[i].name;                                
        }
    }

    return map;                                                          
}

 
 
std::string ModInfo::getMapPathFromMap(const Mod* mod, const std::string& map)
/* RECON: different 33:39271 */ {
    if (mod != 0)                                                        
    {
        for (unsigned int i = 0; i < mod->maps.size(); ++i)              
        {
            if (compareIgnoreCase(mod->maps[i].name.c_str(), map.c_str()) == 0)
                return mod->maps[i].path;                                
        }
    }

    return map;                                                          
}

 
 
 
void ModInfo::addNameForGameMode(const std::string& gameMode, const std::string& name)
{
    m_gameModeNames[gameMode] = name;        
}

 
std::string ModInfo::getNameFromGameMode(const std::string& gameMode)
{
    std::string key(gameMode);                                           
    setLowerCase(key);                                                   

    std::map<std::string, std::string>::const_iterator it = m_gameModeNames.find(key);

    if (it == m_gameModeNames.end())                                     
        return std::string("");                                          

    return it->second;                                                   
}

}  
}  

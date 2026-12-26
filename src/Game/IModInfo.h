/* RECON: partial */ #line 1 "Game/IModInfo.h"
 
 
 
 

#ifndef GAME_IMODINFO_H      
#define GAME_IMODINFO_H

#include <string>
#include <vector>

#include "../Core/IBase.h"

namespace dice {
namespace hfe {

class IModInfo : public IBase
{
public:
     
    struct MapType
    {
        MapType() : players(0), ai(false) /* RECON: unverified */ {}             
                                                         
        int          players;         
        std::string  type;            
        std::string  locId;           
        std::string  description;     
        bool         ai;              
    };

     
    struct GameMode
    {
        std::string           name;         
        std::vector<MapType>  mapTypes;     
    };

     
     
    struct Map
    {
         
        Map() : gameSpyId(0), plasma(false) /* RECON: unverified */ {}       
        Map(const Map& other)
            : path(other.path), name(other.name), briefing(other.briefing),
              briefingLocId(other.briefingLocId), music(other.music),
              gameModes(other.gameModes), gameSpyId(other.gameSpyId),
              plasma(other.plasma), isNightMap(other.isNightMap) {}
                                                     

        std::string            path;         
        std::string            name;         
        std::string            briefing;     
        std::string            briefingLocId;  
        std::string            music;        
        std::vector<GameMode>  gameModes;    
        int                    gameSpyId;    
        bool                   plasma;       
         
        bool                   isNightMap;   
    };

     
     
    struct Mod
    {
        std::string               path;           
        std::string               name;           
        std::string               title;          
        std::string               desc;           
        std::string               url;            
        std::string               music;          
        std::string               logo;           
        std::string               icon;           
        std::string               version;        
        std::vector<Map>          maps;           
         
        std::vector<std::string>  gameModes;      
        std::string               importLevels;   
                                                  
        std::string               spStartupMap;   
    };

    ~IModInfo() /* RECON: unverified */ {}

     

    virtual bool             init()                                          = 0;   
    virtual std::vector<Mod>* getModList()                                   = 0;   
    virtual const Map*       getMap(const std::string& map) const            = 0;   
    virtual const Mod*       getCurrentMod() const                           = 0;   
    virtual std::string      getCurrentModPath()                             = 0;   
    virtual const Map*       findMapFromCurrentMod(const std::string& map)   = 0;   
    virtual const Map*       findMapFromMod(const Mod* mod,
                                            const std::string& map)          = 0;   
    virtual const Mod*       getModFromName(const std::string& name)         = 0;   
    virtual const Mod*       getModFromPath(const std::string& path)         = 0;   
    virtual const Map*       getMapFromGameSpyId(int id)                     = 0;   
    virtual std::string      getMapNameFromMap(const std::string& map)       = 0;   
    virtual std::string      getMapPathFromMap(const std::string& map)       = 0;   
    virtual std::string      getMapNameFromMap(const Mod* mod,
                                               const std::string& map)       = 0;   
    virtual std::string      getMapPathFromMap(const Mod* mod,
                                               const std::string& map)       = 0;   
    virtual void             addNameForGameMode(const std::string& gameMode,
                                                const std::string& name)     = 0;   
    virtual std::string      getNameFromGameMode(const std::string& gameMode) = 0;  

};

}  
}  

#endif  

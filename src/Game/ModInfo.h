#line 1 "Game/ModInfo.h"
 
 
 

#ifndef GAME_MODINFO_H      
#define GAME_MODINFO_H

#include <map>
#include <string>
#include <vector>

#include "IModInfo.h"

namespace dice {
namespace hfe {

class ModInfo : public IModInfo
{
public:
    ModInfo();

     
    virtual void  addRef();                                                  
    virtual int   getRef();                                                  
    virtual int   release();                                                 
    virtual void* queryInterface(unsigned int iid) const;                    

     
    virtual bool              init();                                        
    virtual std::vector<Mod>* getModList();                                  
    virtual const Map*        getMap(const std::string& map) const;          
    virtual const Mod*        getCurrentMod() const;                         
    virtual std::string       getCurrentModPath();                           
    virtual const Map*        findMapFromCurrentMod(const std::string& map); 
    virtual const Map*        findMapFromMod(const Mod* mod,
                                             const std::string& map);        
    virtual const Mod*        getModFromName(const std::string& name);       
    virtual const Mod*        getModFromPath(const std::string& path);       
    virtual const Map*        getMapFromGameSpyId(int id);                   
    virtual std::string       getMapNameFromMap(const std::string& map);     
    virtual std::string       getMapPathFromMap(const std::string& map);     
    virtual std::string       getMapNameFromMap(const Mod* mod,
                                                const std::string& map);     
    virtual std::string       getMapPathFromMap(const Mod* mod,
                                                const std::string& map);     
    virtual void              addNameForGameMode(const std::string& gameMode,
                                                 const std::string& name);   
    virtual std::string       getNameFromGameMode(const std::string& gameMode);
                                                                             

     
    virtual bool              parseMapDesc(Mod* mod, const std::string& levelsPath, Map* map);
                                                                             
    virtual ~ModInfo();                                                      

     
     
    bool parseModDesc(Mod* mod);

     
    static IBase* create(unsigned int iid, IBase* outer);

private:
    volatile int                                m_refCount;         
    std::vector<Mod>                   m_mods;             
    bool                               m_initialised;      
    std::map<std::string, std::string> m_gameModeNames;    
};

}  
}  

#endif  

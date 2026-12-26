#line 1 "Game/MapList.h"
 
#ifndef GAME_MAPLIST_H      
#define GAME_MAPLIST_H

#include <deque>
#include <string>

namespace dice {
namespace hfe {

struct MapListEntry
{
    std::string name;                                   
    std::string gameMode;                               
    unsigned short mapSize;                            
};

class MapList
{
public:
     
     
    MapList();
    static MapList* instance();

    bool load(bool);
     
    bool save() const;
     
    bool clear(bool);

    int  getMapCount() const;                               
    int  getCurrentMap() const;                             
    void setCurrentMap(int, bool);                          
    bool validateIndex(int) const;                          
    int  getIndexFromName(const std::string&) const;

     
     
    typedef MapListEntry Entry;

    const Entry* getEntry(int) const;
     
    bool insertEntry(int, const std::string&, const std::string&, int, bool);
    bool appendEntry(const std::string&, const std::string&, int, bool);
     
     
    bool removeEntry(int idx, bool modifiableOverride = false);
     
     
    bool moveUp(int);
    bool moveDown(int);
    bool checkIfValidEntry(const std::string&, const std::string&);             

    bool isModifiable() const;
    bool isDirty() const;                                   
    void setDirty(bool);
    void internalSetDirty();                                
    bool isCurrentEntryPlasma() const;

     
    static MapList* consoleReadAccess();
    static MapList* consoleWriteAccess();

     
    unsigned char* generateDataBlock() const;               
 
 
    const unsigned char* getDataBlock() const;              
    int  getDataBlockSize() const;                          
     
    void updateFromDataBlock(const unsigned char*, unsigned int);
    void assertDataBlockValid() const;
     
     
     
    std::string formatListForConsole(bool bare) const;

 
public:
     
      std::string m_configFile;
      int m_currentMap;            
      std::deque<Entry> m_entries; 
      bool m_dirty;                
      mutable bool m_dataBlockValid;       
      mutable int  m_dataBlockSize;        
      mutable unsigned char* m_dataBlock;  
                                            
      bool m_modifiableOverride;   
                                            
/* RECON: placeholder declaration */ public: ~MapList(); };

extern MapList* mapList;       

}  
}  

#endif

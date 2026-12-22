/* RECON: partial */ #line 1 "IO/Network/NetworkManager.h"
 
 
 
 
 

#ifndef IO_NETWORK_NETWORKMANAGER_H      
#define IO_NETWORK_NETWORKMANAGER_H

#include <list>
#include <map>
#include <utility>
#include <vector>

#include "../../Core/Hash.h"
#include "../../Game/IEventListener.h"

namespace dice {
namespace hfe {

class GameLogic;
class GameClient;    
namespace world { class IObject; class IPlayerControlObject; }

namespace io {

class INetworkable;
class INetworkableObject;
class BitStream;
 
struct BaseLineData
{
    unsigned char  m_data[1024];                  
    unsigned short m_cursor;                      
};
typedef char BaseLineDataLayoutCheck[sizeof(BaseLineData) == 1026 ? 1 : -1];
 
 

#ifndef ENUMFWD_StateMaskOp
#define ENUMFWD_StateMaskOp
enum StateMaskOp {};
#endif
              

struct NetworkableStateMask                      
{
    int m_opaque[12];                            

     
    void doOperation(const NetworkableStateMask& other, StateMaskOp op);
};

 
 
extern int StatePrecisionFull;                    
extern int StatePrecisionGhost;                   
extern int StatePrecisionLow;                     
extern int StatePrecisionLowest;                  

struct UniqueNetProperty                          
{
    std::vector<INetworkable*> networkables;
};

struct NetworkableDescriptor                      
{
      int            controlObjId;     
                                                 
      unsigned short descId;           
      int            dword8;           
      std::vector<UniqueNetProperty> properties;    
     
      bool           addedToNetwork;  
      bool           byte19;           
      bool           byte1A;           
      bool           byte1B;           
      int            minimumBitSize;   
                                                 
};

class NetworkManager : public IEventListener
{
public:
     
    struct OBJECTINFO
    {
        unsigned int    classId;                  
        world::IObject* object;                   
    };
    struct DescDescriptor
    {
        int                             dword0;   
        std::vector<std::vector<int> >  groups;   
    };
    struct ObjectDescriptor
    {
        std::vector<DescDescriptor>     pcoDescriptors;    
    };

    NetworkManager();
    virtual ~NetworkManager();

     
     
    virtual void handleEvent(EventCategory category, unsigned int id, EventNode* node, void* userData);

     
    void clear();                                 
                                                  
    unsigned short assignId(unsigned short requested);    
    void releaseId();                             
    unsigned short addObject(world::IObject* object);                         
    unsigned short addObject(world::IObject* object, unsigned short netId);   
    unsigned short addNetworkable(INetworkable* networkable);
    unsigned short addNetworkable(INetworkable* networkable, unsigned short netId);
    void addDescriptor(NetworkableDescriptor* desc, unsigned short netId);
    void removeNetworkable(unsigned short netId);
    unsigned short regressNetworkableIds();
    int  getHighestUsedNetID();
    void removeDescriptors(world::IObject* object);    
                                                  
    void deleteDescriptorForId(unsigned short netId);
    void addActiveDescriptor(NetworkableDescriptor* desc);
    void removeActiveDescriptor(unsigned short netId);
    void removeActiveDescriptor(NetworkableDescriptor* desc);
    world::IObject* getObject(unsigned short netId);
    std::map<unsigned short, world::IObject*>& getObjectMap();
    std::map<unsigned short, NetworkableDescriptor*>& getDescriptorMap();
    std::list<std::list<std::pair<INetworkableObject*, NetworkableDescriptor*> > >&
         getScopableRootDescriptors();
    std::map<unsigned short, NetworkableDescriptor*>& getStaticDescriptors();
    NetworkableDescriptor* getDescriptor(unsigned short netId);
    void setGlobalPredictionMode(int mode);
    int  getGlobalPredictionMode() const;
     
    int  getInterpolationTime() const /* RECON: unverified */ { return m_interpolationTime; }    
     
    int  getExtrapolationTime() const /* RECON: unverified */ { return m_extrapolationTime; }    
     
    void setInterpolationTime(int ms) /* RECON: unverified */ { m_interpolationTime = ms; }        
    void setExtrapolationTime(int ms) /* RECON: unverified */ { m_extrapolationTime = ms; }        
     
    bool getByte5C() const /* RECON: unverified */ { return m_byte5C; }                           
    void callAddedToNetworkManager(NetworkableDescriptor* desc);
    void callRemovedFromNetworkManager(NetworkableDescriptor* desc);

     
     
    unsigned short analyseObject(world::IObject* object, unsigned short netId);
    void _analyseObject(world::IObject* object, std::vector<OBJECTINFO>& out);
    bool compareProperties(OBJECTINFO& a, OBJECTINFO& b);
    void getAllPlayerControlObjects(world::IObject* object,
                                    std::vector<world::IPlayerControlObject*>& out);

     
    std::vector<std::pair<const NetworkableDescriptor*, NetworkableStateMask> >* updateStateMasks();
     
     
    bool getNetUpdate(io::BitStream& stream, NetworkableDescriptor* descriptor,
                      NetworkableStateMask* mask, int precision, bool ghostTier);
    bool getNetUpdateDelta(io::BitStream& stream, NetworkableDescriptor* descriptor,
                           BaseLineData& baseLine, NetworkableStateMask* mask, int precision,
                           bool ghostTier, bool resetBaseLineCursor);
     
     
     
    bool getBaseLine(BaseLineData& baseLine, NetworkableDescriptor* descriptor,
                     bool resetBaseLineCursor);
     
     
    bool setNetUpdateDelta(io::BitStream& stream, NetworkableDescriptor* descriptor,
                           BaseLineData& baseLine, float timeMs, bool ghostActive,
                           int precision, bool resetBaseLineCursor);

     
    bool setNetUpdate(io::BitStream& stream, NetworkableDescriptor* descriptor,
                      float timeMs, bool ghostActive, int precision);

     
     

private:
    friend class ::dice::hfe::GameLogic;           
     
    friend class ::dice::hfe::GameClient;
      std::map<unsigned short, world::IObject*>          m_networkableObjects;
      unsigned short m_idCounter;       
      unsigned short m_word12;          
      std::map<unsigned short, NetworkableDescriptor*>   m_descriptors;
      Hash<unsigned int, NetworkableDescriptor*, UIntHashFunc> m_descriptorHash;    
      std::map<unsigned short, NetworkableDescriptor*>   m_staticDescriptors;
      std::map<unsigned short, NetworkableDescriptor*>   m_scopableDescriptors;
      std::map<unsigned short, NetworkableDescriptor*>   m_activeDescriptors;
      int  m_interpolationTime;         
      int  m_extrapolationTime;         
      int  m_globalPredictionMode;      
      bool m_byte5C;                    
      std::map<int, ObjectDescriptor> m_networkedTemplates;    
                                                  
      int  m_dword6C;  
     
      int  m_ghostNetworkableUpdatesMissing;    
     
      std::vector<std::pair<const NetworkableDescriptor*, NetworkableStateMask> >
                     m_networkableStateMasks;
      std::list<std::list<std::pair<INetworkableObject*, NetworkableDescriptor*> > >
                     m_scopableRootDescriptors;
};

extern NetworkManager* networkManager;            

}  
}  
}  

#endif  

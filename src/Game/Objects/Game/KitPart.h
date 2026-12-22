#line 1 "Game/Objects/Game/KitPart.h"
 
#ifndef GAME_OBJECTS_GAME_KITPART_H
#define GAME_OBJECTS_GAME_KITPART_H
#include "../Base/Bundle.h"
#include "../Base/BundleTemplate.h"
#include "../IKitPart.h"
#include <map>

namespace dice { namespace hfe { namespace world {

class KitPartTemplate : public BundleTemplate
{
public:
    KitPartTemplate();
    virtual ~KitPartTemplate();
    virtual unsigned int getClassID() const;
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual void setBoneName(std::string);  
    virtual const std::string& getBoneName();
    virtual short getBoneNameIndex();       
    virtual void setCopyLinksCount(int);
    virtual int getCopyLinksCount();
     
    void setTeamGeometry(int team, std::string geometry);

     
     
    short m_boneNameIndex;                 
    int m_copyLinksCount;                 
    std::map<int, std::string> m_teamGeometry;  
    int m_kitPartIndex;                    
    int m_rank;                            
};

class KitPart : public Bundle, public IKitPart
{
public:
    explicit KitPart(const KitPartTemplate*);
    virtual ~KitPart();
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual int getRank() const;
    virtual int getKitPartIndex();
    void setTeam(int);
private:
    volatile int m_refCount;                      
     
     
    const KitPartTemplate* m_kitPartTemplate;  
    int m_team;                          
};

} } }
#endif

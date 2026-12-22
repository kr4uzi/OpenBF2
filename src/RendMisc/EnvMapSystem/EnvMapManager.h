/* RECON: partial */ #line 1 "RendMisc/EnvMapSystem/EnvMapManager.h"
 
 
#ifndef BF2_REND_ENVMAPMANAGER_H
#define BF2_REND_ENVMAPMANAGER_H
#ifdef BF2_IMAGE_RENDDX9
#include "IEnvMapManager.h"
#include "../../Math/Vec3.h"
#include <string>
#include <cstddef>
#include <map>
#include <string.h>
#include <string>
#include <vector>
namespace dice { namespace hfe {
namespace dx9rend { struct EngineTexture; }
namespace Rend {
class EnvMapObject;
class EnvMapObjectTemplate;
struct EnvMapEntry
{
    Vec3 position;
    bool flag;
    unsigned char pad[3];
    dx9rend::EngineTexture* texture;
    EnvMapEntry();
};
#if defined(_M_IX86)

#endif
 
struct EnvMapNameLessNoCase
{
    bool operator()(const std::string& a,const std::string& b) const
    /* RECON: unverified */ { return ::_stricmp(a.c_str(),b.c_str())<0; }
};
class EnvMapManager : public IEnvMapManager
{
public:
    EnvMapManager();
    ~EnvMapManager();  
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void reset();
    virtual EnvMapObject* createObject(world::EditableEnvMapObject* owner) ;
    virtual void queueRemoval(EnvMapObject*);
    virtual EnvMapObjectTemplate* getTemplate(const std::string&);  
    virtual void removeTemplate(EnvMapObjectTemplate*);          
    virtual void setEnabled(bool);
    virtual bool getEnabled() const;
    virtual void setPerPixelEnabled(bool);                      
    virtual bool getPerPixelEnabled() const;
    virtual bool loadInfo(const std::string&);
    virtual void clear();
    void flushRemovals();
    void clearObjects();
    void clearMaps();
    void onPostLoad();
    void update(float);
    void removeEntry(EnvMapEntry*);
     
     
     
    bool generateEnvMaps();
    bool save();
     
    EnvMapEntry* findOrCreateMapEntry(const Vec3* position);

    int m_refCount;                              
    std::vector<EnvMapObject*> m_objects;         
     
    std::map<std::string,EnvMapObjectTemplate*,EnvMapNameLessNoCase> m_templates;
    std::vector<EnvMapObject*> m_pendingRemoval;  
     
     
    std::map<unsigned int,unsigned int> m_map34;  
    std::map<unsigned int,unsigned int> m_map40;  
    std::map<std::string,EnvMapEntry*> m_maps;    
    unsigned char m_untouched58[8];               
    unsigned short m_templateCount;              
    bool m_enabled;                              
    unsigned char m_pad63;
    dx9rend::EngineTexture* m_currentTexture;     
    bool m_perPixelEnabled;                      
    unsigned char m_pad69[3];
};
extern IBase* g_EnvMapManager;
IBase* __fastcall createEnvMapManager(unsigned int iid,IBase* outer);
} } }
#endif
#endif

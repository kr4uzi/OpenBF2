#line 1 "RendMisc/EnvMapSystem/EnvMapObject.h"
 
 
 
#ifndef BF2_REND_ENVMAPOBJECT_H
#define BF2_REND_ENVMAPOBJECT_H
#include <string>
#include "../../Math/Mat4.h"
#include <cstddef>
namespace dice { namespace hfe {
namespace world { class EditableEnvMapObject; }
namespace Rend {
struct EnvMapEntry;
class EnvMapObjectTemplate
{
public:
    explicit EnvMapObjectTemplate(const std::string& name);
    virtual const std::string& getName() const;
    virtual void setSize(float);                            
    virtual float getSize() const;
    virtual void setIsStatic(bool);                         
    virtual bool getIsStatic() const;
    virtual ~EnvMapObjectTemplate();
    void resetDefaults();                                   
    float m_size;
    bool m_isStatic;
    unsigned char m_pad09[3];
    std::string m_name;
};
class EnvMapObject
{
public:
    explicit EnvMapObject(world::EditableEnvMapObject* owner);
    virtual void setEnabled(bool);
    virtual bool getEnabled() const;
    virtual bool update(const Mat4&,EnvMapObjectTemplate*,float);  
    virtual void clear();                                  
    virtual unsigned int getCount() const;
    virtual void release();
    virtual ~EnvMapObject();
    bool m_enabled;                                       
    unsigned char m_pad05[3];
    world::EditableEnvMapObject* m_owner;                  
    EnvMapEntry* m_entry;                                  
    unsigned int m_value10;                                
    unsigned int m_count;                                  
    unsigned int m_limit;                                  
};
#if defined(_M_IX86)



#endif
} } }
#endif

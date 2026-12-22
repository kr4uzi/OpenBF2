#line 1 "RendMisc/EnvMapSystem/IEnvMapManager.h"
 
 
#ifndef BF2_REND_IENVMAPMANAGER_H
#define BF2_REND_IENVMAPMANAGER_H

#include "../../Core/IBase.h"
#include <string>

namespace dice { namespace hfe {
namespace world { class EditableEnvMapObject; }
namespace Rend {
class EnvMapObject;
class EnvMapObjectTemplate;

class IEnvMapManager : public IBase
{
public:
    virtual void reset() = 0;                                       
     
     
    virtual EnvMapObject* createObject(world::EditableEnvMapObject* owner) = 0;  
    virtual void queueRemoval(EnvMapObject*) = 0;                    
    virtual EnvMapObjectTemplate* getTemplate(const std::string&) = 0;  
    virtual void removeTemplate(EnvMapObjectTemplate*) = 0;          
    virtual void setEnabled(bool) = 0;                              
    virtual bool getEnabled() const = 0;                            
    virtual void setPerPixelEnabled(bool) = 0;                      
    virtual bool getPerPixelEnabled() const = 0;                     
    virtual bool loadInfo(const std::string&) = 0;                  
    virtual void clear() = 0;                                       
};
} } }

#endif

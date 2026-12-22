#line 1 "Game/Objects/Base/SimpleSoundTemplate.h"
 
 
#ifndef GAME_OBJECTS_BASE_SIMPLESOUNDTEMPLATE_H
#define GAME_OBJECTS_BASE_SIMPLESOUNDTEMPLATE_H
#include <list>
#include <string>

namespace dice { namespace hfe {
namespace io { class IStream; }
namespace world {
class SimpleSoundTemplate
{
public:
    SimpleSoundTemplate();
    ~SimpleSoundTemplate();
    void releaseSoundScript();
    void loadSoundScript(const std::string& filename);
    void reloadSoundScript();
    void setAttachToListener(bool attach);
    bool getAttachToListener() const;
    bool makeScript(io::IStream* stream, const std::string& templateName);
protected:
    bool m_attachToListener;                  
    std::list<std::string> m_soundScripts;    
};
} } }
#endif

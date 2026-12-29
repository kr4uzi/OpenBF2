/* RECON: partial 33:1854 */ #line 1 "Game/Objects/Base/SimpleSoundTemplate.cpp"
#include <iostream>
#include "SimpleSoundTemplate.h"
#include "../../../IO/Stream/IStream.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include <sstream>

namespace dice { namespace hfe { namespace world {

 
SimpleSoundTemplate::SimpleSoundTemplate() { m_attachToListener = false; }
 
SimpleSoundTemplate::~SimpleSoundTemplate() { releaseSoundScript(); }

 
void SimpleSoundTemplate::releaseSoundScript() {}
void SimpleSoundTemplate::loadSoundScript(const std::string&) {}
void SimpleSoundTemplate::reloadSoundScript() {}
 
void SimpleSoundTemplate::setAttachToListener(bool attach) /* RECON: unverified */ { m_attachToListener = attach; }
bool SimpleSoundTemplate::getAttachToListener() const /* RECON: unverified */ { return m_attachToListener; }

 
bool SimpleSoundTemplate::makeScript(io::IStream* stream, const std::string& templateName)
/* RECON: different 33:46369 */ {
    std::ostringstream out;
    std::list<std::string>::const_iterator it = m_soundScripts.begin();
    const std::string& file = objectTemplateManager->getWorkingFolderAndFile(templateName);
    const std::string directory(file, 0, file.find_last_of("/", file.size()) + 1);
    if (m_attachToListener && it != m_soundScripts.end())
        out << "ObjectTemplate.setAttachToListener 1" << std::endl;
    while (it != m_soundScripts.end())
    {
        const std::string script(*it);
        if (directory.size() <= script.size())
            out << "ObjectTemplate.loadSoundScript " << script.substr(directory.size(), script.size()) << std::endl;
        it++;
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}
} } }

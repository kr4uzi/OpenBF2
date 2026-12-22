/* RECON: partial 33:2051 */ #line 1 "Game/Objects/GameLogicComp/RadioGLCompTemplate.cpp"
 

#include "../RadioGLCompTemplate.h"

#include "RadioGLComp.h"
#include "../../../Core/Ids.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
 
RadioGLCompTemplate::RadioGLCompTemplate()
    : m_refCount(1)
    , m_needsBuild(true)
{
    m_failMessage.assign("");
    m_useMessage.assign("");
    m_destroyedMessage.assign("");
    m_repairedMessage.assign("");
    m_spottedMessage.assign("");
}

 
 
RadioGLCompTemplate::~RadioGLCompTemplate()
/* RECON: different 33:27775 33:42884 33:51911 */ {
}

 
 
void RadioGLCompTemplate::addRef()  { ++m_refCount; }
int  RadioGLCompTemplate::getRef()  { return m_refCount; }

int RadioGLCompTemplate::release()
/* RECON: different 33:37261 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

 
 
void* RadioGLCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:62287 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IRadioGLCompTemplate)
        return const_cast<RadioGLCompTemplate*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<RadioGLCompTemplate*>(this));
    return 0;
}

unsigned int RadioGLCompTemplate::getClassID() const  { return CID_RadioGLCompTemplate; }    
unsigned int RadioGLCompTemplate::getInterfaceID()    { return IID_IRadioGLCompTemplate; }   

 
 
void* RadioGLCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == getClassID())
        return this;
    return 0;
}

 
 
 
IObjectComponent* RadioGLCompTemplate::createComponent()
{
    if (m_needsBuild)
        m_needsBuild = false;
    return new RadioGLComp(this);
}

 
void RadioGLCompTemplate::objectCreated(IObject*)          {}
void RadioGLCompTemplate::objectDestroyed(IObject*)        {}
void RadioGLCompTemplate::setTemplate(IObjectTemplate*)    {}

 
 
 
 
void        RadioGLCompTemplate::setFailMessage(std::string v)       { m_failMessage = v; }
std::string RadioGLCompTemplate::getFailMessage()                    { return m_failMessage; }
void        RadioGLCompTemplate::setUseMessage(std::string v)        { m_useMessage = v; }
std::string RadioGLCompTemplate::getUseMessage()                     { return m_useMessage; }
void        RadioGLCompTemplate::setDestroyedMessage(std::string v)  { m_destroyedMessage = v; }
std::string RadioGLCompTemplate::getDestroyedMessage()               { return m_destroyedMessage; }
void        RadioGLCompTemplate::setRepairedMessage(std::string v)   { m_repairedMessage = v; }
std::string RadioGLCompTemplate::getRepairedMessage()                { return m_repairedMessage; }
void        RadioGLCompTemplate::setSpottedMessage(std::string v)    { m_spottedMessage = v; }
std::string RadioGLCompTemplate::getSpottedMessage()                 { return m_spottedMessage; }

 
bool RadioGLCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream out;
    if (!m_failMessage.empty()) out << "ObjectTemplate.Radio.failMessage " << m_failMessage << std::endl;
    if (!m_useMessage.empty()) out << "ObjectTemplate.Radio.useMessage " << m_useMessage << std::endl;
    if (!m_destroyedMessage.empty()) out << "ObjectTemplate.Radio.destroyedMessage " << m_destroyedMessage << std::endl;
    if (!m_repairedMessage.empty()) out << "ObjectTemplate.Radio.repairedMessage " << m_repairedMessage << std::endl;
    if (!m_spottedMessage.empty()) out << "ObjectTemplate.Radio.spottedMessage " << m_spottedMessage << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
}  

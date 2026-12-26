/* RECON: partial */ #line 1 "Game/Objects/Game/DestroyableObject.cpp"
 

#include "DestroyableObjectTemplate.h"
#include "../../IO/Stream/IStream.h"
#include <sstream>

#include "../../Core/Ids.h"
#include "Game/DestroyableObject.h"                

namespace dice {
namespace hfe {
namespace world {

 
 
DestroyableObjectTemplate::DestroyableObjectTemplate()
/* RECON: different 33:29894 33:50277 */ {
    m_refCount = 1;                                
    respawnDelay = 0.0f;                           
    nrOfRespawns = 1;                              
    usedByAi = false;                              
    initiallyWalkable = true;                      
    minCorner[0] = 0.0f; minCorner[1] = 0.0f; minCorner[2] = 0.0f;
    maxCorner[0] = 0.0f; maxCorner[1] = 0.0f; maxCorner[2] = 0.0f;

    updateFlags(1, 0);
}

 
DestroyableObjectTemplate::~DestroyableObjectTemplate()
/* RECON: different 33:40351 */ {
}

 
void DestroyableObjectTemplate::addRef()  /* RECON: different 33:41263 */ { ++m_refCount; }
int  DestroyableObjectTemplate::getRef()  { return m_refCount; }

int DestroyableObjectTemplate::release()
{
    const int r = --m_refCount;
    if (r == 0)
        delete this;
    return r;
}

 
 
 
void* DestroyableObjectTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:44941 */ {
    DestroyableObjectTemplate* self = const_cast<DestroyableObjectTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplate)
        return static_cast<IObjectTemplate*>(self);
    if (iid == IID_ISimpleObjectTemplate)
        return static_cast<ISimpleObjectTemplate*>(self);
    if (iid == IID_IBundleTemplate)
        return static_cast<IBundleTemplate*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int DestroyableObjectTemplate::getClassID() const
{
    return CID_DestroyableObjectTemplate;
}

 
void* DestroyableObjectTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_DestroyableObjectTemplate)
        return this;
    return BundleTemplate::queryImplementation(classId);
}

 
 
IObject* DestroyableObjectTemplate::createObject() const
{
    return new DestroyableObject(this);
}

 
bool DestroyableObjectTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:32553 */ {
    if (!SimpleObjectTemplate::makeScript(stream)) return false;
    std::ostringstream out;
    if (respawnDelay != 0.0f) out << "ObjectTemplate.respawnDelay " << respawnDelay << std::endl;
    if (nrOfRespawns != 1) out << "ObjectTemplate.nrOfRespawns " << nrOfRespawns << std::endl;
    if (usedByAi)
    {
        out << "ObjectTemplate.usedByAi " << usedByAi << std::endl;
        out << "ObjectTemplate.initiallyWalkable " << initiallyWalkable << std::endl;
        out << "ObjectTemplate.minCorner " << minCorner[0] << '/' << minCorner[1] << '/' << minCorner[2] << std::endl;
        out << "ObjectTemplate.maxCorner " << maxCorner[0] << '/' << maxCorner[1] << '/' << maxCorner[2] << std::endl;
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
}  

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

 
void DestroyableObjectTemplate::addRef()  { ++m_refCount; }
int  DestroyableObjectTemplate::getRef()  { return m_refCount; }

int DestroyableObjectTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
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
{
    if (!SimpleObjectTemplate::makeScript(stream)) return false;
    std::ostringstream out; // [CHOSEN, not recovered] guessed local name
    if (respawnDelay != 0.0f) out << "ObjectTemplate.respawnDelay " << respawnDelay << std::endl;
    if (nrOfRespawns != 1) out << "ObjectTemplate.nrOfRespawns " << nrOfRespawns << std::endl;
    if (usedByAi)
    {
        out << "ObjectTemplate.usedByAi " << usedByAi << std::endl;
        out << "ObjectTemplate.initiallyWalkable " << initiallyWalkable << std::endl;
        std::ostream& minStream = out << "ObjectTemplate.minCorner "; // [CHOSEN, not recovered] guessed local name
        minStream << minCorner[0] << '/';
        minStream << minCorner[1] << '/';
        minStream << minCorner[2] << std::endl;
        std::ostream& maxStream = out << "ObjectTemplate.maxCorner "; // [CHOSEN, not recovered] guessed local name
        maxStream << maxCorner[0] << '/';
        maxStream << maxCorner[1] << '/';
        maxStream << maxCorner[2] << std::endl;
    }
    const std::string text = out.str(); // [CHOSEN, not recovered] guessed local name
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
}  

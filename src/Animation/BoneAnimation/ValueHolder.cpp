/* RECON: partial 33:3282 */ #line 1 "Animation/BoneAnimation/ValueHolder.cpp"
 

#include "ValueHolder.h"

#include "../../IO/Console/Console.h"      
#include "../../IO/File/File.h"            
#include "../../IO/Stream/IStream.h"
#include <sstream>

namespace dice {
namespace anim {

ValueHolderManager* valueHolderManager = 0;
 

namespace {
const char* const kValueHoldersFile = "Objects/Soldiers/Common/Animations/ValueHolders.inc";
}
 

ValueHolderManager::ValueHolderManager()
    : m_activeValueHolder(0)
    , m_valueHoldersLoaded(false)
{
}


ValueHolderManager::~ValueHolderManager()
/* RECON: different 33:11880 33:46262 */ {
    for (std::map<std::string, ValueHolder*, hfe::NoCaseStringCompare>::iterator it =
             m_valueHolders.begin(); it != m_valueHolders.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_valueHolders.clear();
}

 
void ValueHolderManager::loadValueHolders()
/* RECON: different 33:58838 */ {
    if (m_valueHoldersLoaded)
        return;

    m_valueHoldersLoaded = true;               

    const bool wasRelative = hfe::io::mainConsole->getUseRelativePaths();
    hfe::io::mainConsole->setUseRelativePaths(false);

    const std::string empty;
    hfe::io::mainConsole->run(getFilename(), empty, empty, empty, empty, empty, empty, empty, empty,
                              hfe::io::Console::ignoredString_);    

    hfe::io::mainConsole->setUseRelativePaths(wasRelative);
}

 
const std::string& ValueHolderManager::getFilename()
/* RECON: unverified */ {
    static const std::string s_filename(kValueHoldersFile);
    return s_filename;
}


 

void ValueHolderManager::saveValueHolders()
/* RECON: different 33:33675 */ {
    hfe::io::File file;
    file.open(getFilename(), static_cast<hfe::io::IFileSystem::FileMode>(0),
              hfe::io::IFileSystem::FILEACCESS_2, 0);
    hfe::io::IStream* stream = file.getStream();

    for (std::map<std::string, ValueHolder*, hfe::NoCaseStringCompare>::iterator it =
             m_valueHolders.begin(); it != m_valueHolders.end(); ++it)
    {
        it->second->makeScript(stream);
    }

    file.close();
}


 
 

ValueHolder* ValueHolderManager::createValueHolder(const std::string& name)
{
    ValueHolder* holder = get(name);
    if (holder)
        return holder;                         

    holder = new ValueHolder();                
    m_valueHolders.insert(std::make_pair(name, holder));
    m_activeValueHolder = holder;
    return holder;
}


 

void ValueHolderManager::setActiveByName(const std::string& name)
{
    m_activeValueHolder = get(name);
}

 
const std::string& ValueHolderManager::getActiveByName()
{
    return findName(m_activeValueHolder);
}

 
 
ValueHolder* ValueHolderManager::get(const std::string& name)
{
    std::map<std::string, ValueHolder*, hfe::NoCaseStringCompare>::iterator it =
        m_valueHolders.find(name);
    return it == m_valueHolders.end() ? 0 : it->second;
}

 
const std::string& ValueHolderManager::findName(ValueHolder* holder)
/* RECON: different 33:33644 */ {
    static const std::string s_notFound("ValueHolder not found");

    if (!holder)
        return s_notFound;

    for (std::map<std::string, ValueHolder*, hfe::NoCaseStringCompare>::iterator it =
             m_valueHolders.begin(); it != m_valueHolders.end(); ++it)
    {
        if (it->second == holder)
            return it->first;
    }
    return s_notFound;
}


 

std::string ValueHolderManager::listValueHolders() const
/* RECON: different 33:42083 */ {
    std::stringstream output;
    for (__typeof__(m_valueHolders.begin()) it = m_valueHolders.begin(); it != m_valueHolders.end(); ++it)
        output << it->first << "\n";
    return output.str();
}

 
ValueHolder::ValueHolder()
    : min(0.0f)
    , max(0.0f)
    , normal(0.0f)
    , stopOnMessage(0)
    , passOnMessage(0)
{
}

void ValueHolder::makeScript(hfe::io::IStream* stream)
/* RECON: unverified 33:52815 */ {
    std::ostringstream output;
    output << "AnimationSystem.createValueHolder " << valueHolderManager->findName(this) << std::endl;
    output << "AnimationValueHolder.values " << min << " " << normal << " " << max << std::endl;
    if (passOnMessage) output << "AnimationValueHolder.passOnMessage " << passOnMessage << std::endl;
    if (stopOnMessage) output << "AnimationValueHolder.stopOnMessage " << stopOnMessage << std::endl;
    const std::string text = output.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:3292 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }

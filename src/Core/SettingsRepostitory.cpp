#line 1 "Core/SettingsRepostitory.cpp"
 
 
 
 

#include "SettingsRepostitory.h"

#include "ClassManager.h"        
#include "EventManager.h"        
#include "Ids.h"                 

namespace dice {
namespace hfe {

 
extern ClassManager* classManager;

 
 
class ISettingsRepostitory { public: static void createSingleton(); };

 
 
 
void ISettingsRepostitory::createSingleton()
{
    settings = new SettingsRepostitory();                   

    std::string name("SettingsRepostitory");

     
     
     
     
    SingletonRegInfo info = { name, reinterpret_cast<IBase**>(&settings), 0, 0, 4 };

    classManager->registerSingleton(info);                  
}

 
 
void initSettingsRepostitory()
{
    eventManager->registerEvent(static_cast<EventCategory>(5),    
                                                                  
                               1,                                 
                               "ECCoreCEChangedSetting");
}


 
 
void shutdownSettingsRepostitory()
{
    eventManager->unregisterEvent(static_cast<EventCategory>(5), 1);
}

 
 
SettingsRepostitory::SettingsRepostitory()
    : m_refCount(1)
{
}

 
 
SettingsRepostitory::~SettingsRepostitory()
{
}

 
void SettingsRepostitory::addRef()
{
    ++m_refCount;
}

int SettingsRepostitory::getRef()
{
    return m_refCount;
}

 
 
 
 
int SettingsRepostitory::release()
{
     
     
    const int refCount = --m_refCount;
    if (refCount == 0 && this)
        delete this;                         
    return refCount;
}

 
 
void* SettingsRepostitory::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<SettingsRepostitory*>(this);
    if (iid == IID_ISettingsRepostitory)
        return const_cast<SettingsRepostitory*>(this);
    return 0;
}

 
 
const int& SettingsRepostitory::intGet(const std::string& k, const int& d) { return m_int.get(k, d); }
 
void       SettingsRepostitory::intSet(const std::string& k, const int& v) { m_int.set(k, v); }
 
bool       SettingsRepostitory::intExists(const std::string& k)            { return m_int.exists(k); }
 
void       SettingsRepostitory::intErase(const std::string& k)             { m_int.erase(k); }

 
 
const float& SettingsRepostitory::floatGet(const std::string& k, const float& d) { return m_float.get(k, d); }
 
void         SettingsRepostitory::floatSet(const std::string& k, const float& v) { m_float.set(k, v); }
 
bool         SettingsRepostitory::floatExists(const std::string& k)              { return m_float.exists(k); }
 
void         SettingsRepostitory::floatErase(const std::string& k)               { m_float.erase(k); }

 
 
const unsigned int& SettingsRepostitory::U32Get(const std::string& k, const unsigned int& d) { return m_U32.get(k, d); }
 
void                SettingsRepostitory::U32Set(const std::string& k, const unsigned int& v) { m_U32.set(k, v); }
 
bool                SettingsRepostitory::U32Exists(const std::string& k)                     { return m_U32.exists(k); }
 
void                SettingsRepostitory::U32Erase(const std::string& k)                      { m_U32.erase(k); }

 
 
const std::string& SettingsRepostitory::stringGet(const std::string& k, const std::string& d) { return m_string.get(k, d); }
 
void               SettingsRepostitory::stringSet(const std::string& k, const std::string& v) { m_string.set(k, v); }
 
bool               SettingsRepostitory::stringExists(const std::string& k)                    { return m_string.exists(k); }
 
void               SettingsRepostitory::stringErase(const std::string& k)                     { m_string.erase(k); }

 
 
const bool& SettingsRepostitory::boolGet(const std::string& k, const bool& d) { return m_bool.get(k, d); }
 
void        SettingsRepostitory::boolSet(const std::string& k, const bool& v) { m_bool.set(k, v); }
 
bool        SettingsRepostitory::boolExists(const std::string& k)             { return m_bool.exists(k); }
 
void        SettingsRepostitory::boolErase(const std::string& k)              { m_bool.erase(k); }

 
 
const Vec3& SettingsRepostitory::Vec3Get(const std::string& k, const Vec3& d) { return m_Vec3.get(k, d); }
 
void        SettingsRepostitory::Vec3Set(const std::string& k, const Vec3& v) { m_Vec3.set(k, v); }
 
bool        SettingsRepostitory::Vec3Exists(const std::string& k)             { return m_Vec3.exists(k); }
 
void        SettingsRepostitory::Vec3Erase(const std::string& k)              { m_Vec3.erase(k); }

 
 
const Vec4& SettingsRepostitory::Vec4Get(const std::string& k, const Vec4& d) { return m_Vec4.get(k, d); }
 
void        SettingsRepostitory::Vec4Set(const std::string& k, const Vec4& v) { m_Vec4.set(k, v); }
 
bool        SettingsRepostitory::Vec4Exists(const std::string& k)             { return m_Vec4.exists(k); }
 
void        SettingsRepostitory::Vec4Erase(const std::string& k)              { m_Vec4.erase(k); }

}  
}  

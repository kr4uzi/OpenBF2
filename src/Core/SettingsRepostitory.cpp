/* RECON: partial 33:3921 */ #line 1 "Core/SettingsRepostitory.cpp"
 
 
 
 
#include <iostream>
#include "SettingsRepostitory.h"

#include "ClassManager.h"        
#include "EventManager.h"        
#include "Ids.h"                 

namespace dice {
namespace hfe {

 
extern ClassManager* classManager;

 
 
class ISettingsRepostitory { public: static void createSingleton(); };

 
 
 
SettingsRepostitory::~SettingsRepostitory()
{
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

 
 
void ISettingsRepostitory::createSingleton()
/* RECON: unverified */ {
    settings = new SettingsRepostitory();                   

    std::string name("SettingsRepostitory");

     
     
     
     
    SingletonRegInfo info = { name, reinterpret_cast<IBase**>(&settings), 0, 0, 4 };

    classManager->registerSingleton(info);                  
}

 
 
SettingsRepostitory::SettingsRepostitory()
    : m_refCount(1)
/* RECON: unverified */ {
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
     
     
    int refCount = m_refCount; --refCount; m_refCount = refCount;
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

 
 
const int& SettingsRepostitory::intGet(const std::string& k, const int& d) /* RECON: different 33:41330 */ { return m_int.get(k, d); }
 
void       SettingsRepostitory::intSet(const std::string& k, const int& v) /* RECON: different 33:21408 */ { m_int.set(k, v); }
 
bool       SettingsRepostitory::intExists(const std::string& k)            /* RECON: different 33:68044 */ { return m_int.exists(k); }
 
void       SettingsRepostitory::intErase(const std::string& k)             { m_int.erase(k); }

template <>
void VariableStorage<std::string, int>::erase(const std::string& key)
{
    m_map.erase(key);
}

 
 
const float& SettingsRepostitory::floatGet(const std::string& k, const float& d) /* RECON: different 33:45059 */ { return m_float.get(k, d); }
 
void         SettingsRepostitory::floatSet(const std::string& k, const float& v) /* RECON: different 33:15866 */ { m_float.set(k, v); }
 
bool         SettingsRepostitory::floatExists(const std::string& k)              /* RECON: different 33:29479 */ { return m_float.exists(k); }
 
void         SettingsRepostitory::floatErase(const std::string& k)               { m_float.erase(k); }

template <>
void VariableStorage<std::string, float>::erase(const std::string& key)
{
    m_map.erase(key);
}

 
 
const unsigned int& SettingsRepostitory::U32Get(const std::string& k, const unsigned int& d) /* RECON: different 33:43336 */ { return m_U32.get(k, d); }
 
void                SettingsRepostitory::U32Set(const std::string& k, const unsigned int& v) /* RECON: different 33:53818 */ { m_U32.set(k, v); }
 
bool                SettingsRepostitory::U32Exists(const std::string& k)                     /* RECON: different 33:63357 */ { return m_U32.exists(k); }
 
void                SettingsRepostitory::U32Erase(const std::string& k)                      { m_U32.erase(k); }

template <>
void VariableStorage<std::string, unsigned int>::erase(const std::string& key)
{
    m_map.erase(key);
}

 
 
const std::string& SettingsRepostitory::stringGet(const std::string& k, const std::string& d) /* RECON: different 33:37630 */ { return m_string.get(k, d); }
 
void               SettingsRepostitory::stringSet(const std::string& k, const std::string& v) /* RECON: different 33:61494 */ { m_string.set(k, v); }
 
bool               SettingsRepostitory::stringExists(const std::string& k)                    /* RECON: different 33:58609 */ { return m_string.exists(k); }
 
void               SettingsRepostitory::stringErase(const std::string& k)                     { m_string.erase(k); }

template <>
void VariableStorage<std::string, std::string>::erase(const std::string& key)
{
    m_map.erase(key);
}

 
 
const bool& SettingsRepostitory::boolGet(const std::string& k, const bool& d) /* RECON: different 33:21255 */ { return m_bool.get(k, d); }
 
void        SettingsRepostitory::boolSet(const std::string& k, const bool& v) /* RECON: different 33:32805 */ { m_bool.set(k, v); }
 
bool        SettingsRepostitory::boolExists(const std::string& k)             /* RECON: different 33:58226 */ { return m_bool.exists(k); }
 
void        SettingsRepostitory::boolErase(const std::string& k)              { m_bool.erase(k); }

template <>
void VariableStorage<std::string, bool>::erase(const std::string& key)
{
    m_map.erase(key);
}

 
 
const Vec3& SettingsRepostitory::Vec3Get(const std::string& k, const Vec3& d) /* RECON: different 33:11362 */ { return m_Vec3.get(k, d); }
 
void        SettingsRepostitory::Vec3Set(const std::string& k, const Vec3& v) /* RECON: different 33:25551 */ { m_Vec3.set(k, v); }
 
bool        SettingsRepostitory::Vec3Exists(const std::string& k)             /* RECON: different 33:25893 */ { return m_Vec3.exists(k); }
 
void        SettingsRepostitory::Vec3Erase(const std::string& k)              /* RECON: different 33:33855 */ { m_Vec3.erase(k); }

 
 
const Vec4& SettingsRepostitory::Vec4Get(const std::string& k, const Vec4& d) /* RECON: different 33:45758 */ { return m_Vec4.get(k, d); }
 
void        SettingsRepostitory::Vec4Set(const std::string& k, const Vec4& v) /* RECON: different 33:30355 */ { m_Vec4.set(k, v); }
 
bool        SettingsRepostitory::Vec4Exists(const std::string& k)             /* RECON: different 33:40187 */ { return m_Vec4.exists(k); }
 
void        SettingsRepostitory::Vec4Erase(const std::string& k)              /* RECON: different 33:63765 */ { m_Vec4.erase(k); }

}  
}  
static int stub_end(int*) /* RECON: stub 33:3926 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:11267 dice::hfe::VariableStorage::get */
/* RECON: missing 33:14531 dice::hfe::VariableStorage::get */
/* RECON: missing 33:15743 dice::hfe::VariableStorage::get */
/* RECON: missing 33:17429 dice::hfe::VariableStorage::set */
/* RECON: missing 33:17511 dice::hfe::VariableStorage::set */
/* RECON: missing 33:22042 dice::hfe::VariableStorage::get */
/* RECON: missing 33:22919 dice::hfe::VariableStorage::exists */
/* RECON: missing 33:31416 dice::hfe::VariableStorage::set */
/* RECON: missing 33:32535 dice::hfe::VariableStorage::erase */
/* RECON: missing 33:33231 dice::hfe::VariableStorage::get */
/* RECON: missing 33:40352 dice::hfe::VariableStorage::erase */
/* RECON: missing 33:43151 dice::hfe::VariableStorage::set */
/* RECON: missing 33:45878 dice::hfe::VariableStorage::get */
/* RECON: missing 33:46444 dice::hfe::VariableStorage::exists */
/* RECON: missing 33:47274 dice::hfe::VariableStorage::set */
/* RECON: missing 33:50249 dice::hfe::VariableStorage::exists */
/* RECON: missing 33:50415 dice::hfe::VariableStorage::get */
/* RECON: missing 33:54242 dice::hfe::VariableStorage::exists */
/* RECON: missing 33:56105 dice::hfe::VariableStorage::exists */
/* RECON: missing 33:57621 dice::hfe::VariableStorage::exists */
/* RECON: missing 33:59366 dice::hfe::VariableStorage::set */
/* RECON: missing 33:61321 dice::hfe::VariableStorage::exists */
/* RECON: missing 33:68303 dice::hfe::VariableStorage::set */

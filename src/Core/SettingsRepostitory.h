/* RECON: partial */ #line 1 "Core/SettingsRepostitory.h"
 
 
 

 
 
 
 

#ifndef CORE_SETTINGSREPOSTITORY_H      
#define CORE_SETTINGSREPOSTITORY_H

#include <map>
#include <string>
#include "../Math/Vec3.h"       
                                
                                

namespace dice {
namespace hfe {

 
 
template <class K, class V>
class VariableStorage
{
public:
    typedef std::map<K, V>              Map;
    typedef typename Map::iterator      iterator;

    VariableStorage() : m_map(), m_last() /* RECON: unverified */ {}

     
     
    const V& get(const K& key, const V& defaultValue)
    /* RECON: unverified */ {
        m_last = m_map.find(key);
        if (m_last == m_map.end())
            return defaultValue;
        return m_last->second;
    }

 
 
 
 
 
 
    void set(const K& key, const V& value)
    /* RECON: unverified */ {
        m_last = m_map.find(key);
        if (m_last == m_map.end())
            m_map.insert(std::pair<K, V>(key, value));     
        else
            m_last->second = value;                        
    }

    bool exists(const K& key)
    /* RECON: unverified */ {
        m_last = m_map.find(key);
        return m_last != m_map.end();
    }

     
     
     
    void erase(const K& key) /* RECON: unverified */ { m_map.erase(key); }

private:
    Map      m_map;       
    iterator m_last;      
};

 
 
class SettingsRepostitory       
{
public:
    SettingsRepostitory();
     
      virtual void addRef();
      virtual int  getRef();
      virtual int  release();
      virtual void* queryInterface(unsigned int) const;


     
     
      virtual const int& intGet(const std::string&, const int&);
 
      virtual void intSet(const std::string&, const int&);
 
      virtual bool intExists(const std::string&);
 
      virtual void intErase(const std::string&);

     
      virtual const float& floatGet(const std::string&, const float&);
 
      virtual void floatSet(const std::string&, const float&);
 
      virtual bool floatExists(const std::string&);
 
      virtual void floatErase(const std::string&);

     
      virtual const unsigned int& U32Get(const std::string&, const unsigned int&);
 
      virtual void U32Set(const std::string&, const unsigned int&);
 
      virtual bool U32Exists(const std::string&);
 
      virtual void U32Erase(const std::string&);

     
      virtual const std::string& stringGet(const std::string&, const std::string&);
 
      virtual void stringSet(const std::string&, const std::string&);
 
      virtual bool stringExists(const std::string&);
 
      virtual void stringErase(const std::string&);

     
      virtual const bool& boolGet(const std::string&, const bool&);
 
      virtual void boolSet(const std::string&, const bool&);
 
      virtual bool boolExists(const std::string&);
 
      virtual void boolErase(const std::string&);

     
      virtual const Vec3& Vec3Get(const std::string&, const Vec3&);
 
      virtual void Vec3Set(const std::string&, const Vec3&);
 
      virtual bool Vec3Exists(const std::string&);
 
      virtual void Vec3Erase(const std::string&);

     
      virtual const Vec4& Vec4Get(const std::string&, const Vec4&);
 
      virtual void Vec4Set(const std::string&, const Vec4&);
 
      virtual bool Vec4Exists(const std::string&);
 
      virtual void Vec4Erase(const std::string&);

     
      virtual ~SettingsRepostitory();

     

private:
     
    volatile int m_refCount;                                           

    VariableStorage<std::string, int>          m_int;         
    VariableStorage<std::string, float>        m_float;       
    VariableStorage<std::string, unsigned int> m_U32;         
    VariableStorage<std::string, std::string>  m_string;      
    VariableStorage<std::string, bool>         m_bool;        
    VariableStorage<std::string, Vec3>         m_Vec3;        
    VariableStorage<std::string, Vec4>         m_Vec4;        
};

 
template <>
void VariableStorage<std::string, int>::erase(const std::string& key);

template <>
void VariableStorage<std::string, float>::erase(const std::string& key);

template <>
void VariableStorage<std::string, unsigned int>::erase(const std::string& key);

template <>
void VariableStorage<std::string, std::string>::erase(const std::string& key);

template <>
void VariableStorage<std::string, bool>::erase(const std::string& key);

void initSettingsRepostitory();
void shutdownSettingsRepostitory();

 
extern SettingsRepostitory* settings;

 
 

}  
}  

#endif

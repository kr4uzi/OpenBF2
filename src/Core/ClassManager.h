/* RECON: partial */ #line 1 "Core/ClassManager.h"
 
 
 
 

#ifndef CORE_CLASSMANAGER_H          
#define CORE_CLASSMANAGER_H

#include <map>
#include <string>
#include <vector>

#include "IBase.h"

namespace dice {
namespace hfe {

 
 
 

class IClassServer;

 
struct ClassRegInfo
{
      unsigned int  classId;
      std::string   name;         
     
     
     
      IBase*      (*create)(unsigned int iid, IBase* outer);
};

 
 
 
struct SingletonRegInfo
{
      std::string   name;
      IBase**       instance;     
      unsigned int  iid;
      unsigned int  classId;
      int           flags;
};

 
class IClassServer
{
public:
    virtual void addRef() = 0;                                           
    virtual int  getRef() = 0;                                           
    virtual int  release() = 0;                                          
    virtual void* queryInterface(unsigned int iid) const = 0;            
    virtual void getClassList(std::vector<ClassRegInfo>&) = 0;           
    virtual void getSingletonList(std::vector<SingletonRegInfo>&) = 0;   
};

 
 
class IClassManager
{
public:
    virtual void  addRef() = 0;
    virtual int   getRef() = 0;
    virtual int   release() = 0;
    virtual void* queryInterface(unsigned int iid) const = 0;
    virtual ~IClassManager() {}
    virtual void registerServer(IClassServer*) = 0;
    virtual void unregisterServer(IClassServer*) = 0;
    virtual void setDefaultClass(unsigned int, unsigned int) = 0;
    virtual bool getDefaultClass(unsigned int, unsigned int&) = 0;
    virtual bool getClassName(unsigned int, std::string&) = 0;
    virtual bool getClassID(const std::string&, unsigned int&) = 0;
     
    bool getClassID(const std::string& name, unsigned int* out) /* RECON: unverified */ { return getClassID(name, *out); }
    virtual IBase* createInstance(unsigned int, IBase*) = 0;
    virtual IBase* createInstance(unsigned int, unsigned int, IBase*) = 0;
    virtual IBase* createInstance(std::string, unsigned int, IBase*) = 0;
    virtual bool setSingletonClass(const std::string&, unsigned int) = 0;
    virtual bool getSingletonClass(const std::string&, unsigned int&) = 0;
    virtual void registerSingleton(const SingletonRegInfo&) = 0;
    virtual void unregisterSingleton(const std::string&) = 0;
    virtual IBase* getSingleton(const std::string&) = 0;
    virtual void* getSingletonAs(const std::string&, unsigned int) = 0;
    virtual void registerSimpleSingleton(const std::string&, void*) = 0;
    virtual void unregisterSimpleSingleton(const std::string&) = 0;
    virtual void* getSimpleSingleton(const std::string&) const = 0;
    virtual std::string getPrintableSingletonList() const = 0;
    virtual void getAllClassIncludingSubstring(const std::string&, std::vector<std::string>&) const = 0;
    virtual void initSingletons() = 0;
};

class ClassManager : public IClassManager
{
public:
    ClassManager();

     
    virtual void  addRef();                                              
 
    virtual int   getRef();                                              
    virtual int   release();                                             
    virtual void* queryInterface(unsigned int iid) const;                

     
    virtual ~ClassManager();                                             

     
    virtual void registerServer(IClassServer* server);                   
    virtual void unregisterServer(IClassServer* server);                 

     
    virtual void setDefaultClass(unsigned int iid, unsigned int classId);        
    virtual bool getDefaultClass(unsigned int iid, unsigned int& classId);       
    virtual bool getClassName(unsigned int classId, std::string& name);          
    virtual bool getClassID(const std::string& name, unsigned int& classId);     

     
     
    virtual IBase* createInstance(unsigned int classId, IBase* outer);                       
    virtual IBase* createInstance(unsigned int classId, unsigned int iid, IBase* outer);      
    virtual IBase* createInstance(std::string name, unsigned int iid, IBase* outer);          

     
    virtual bool  setSingletonClass(const std::string& name, unsigned int classId);    
    virtual bool  getSingletonClass(const std::string& name, unsigned int& classId);   
    virtual void  registerSingleton(const SingletonRegInfo& info);                     
    virtual void  unregisterSingleton(const std::string& name);                        
    virtual IBase* getSingleton(const std::string& name);                              
    virtual void*  getSingletonAs(const std::string& name, unsigned int iid);           

     
    virtual void  registerSimpleSingleton(const std::string& name, void* p);           
    virtual void  unregisterSimpleSingleton(const std::string& name);                  
    virtual void* getSimpleSingleton(const std::string& name) const;                   

     
    virtual std::string getPrintableSingletonList() const;                             
     
    virtual void getAllClassIncludingSubstring(const std::string& sub,
                                               std::vector<std::string>& out) const;    

     
    virtual void initSingletons();                                                      

     
     
     
     
     
    struct ClassInfo;
    struct SingletonInfo;

    void addServer(IClassServer* server);
    bool findServer(IClassServer* server);
    void removeServer(IClassServer* server);
    bool getClassInfo(unsigned int classId, ClassInfo& out);
    bool getClassInfo(const std::string& name, ClassInfo& out);
    void createSingleton(const std::string& name, SingletonInfo& info);

     
     
     
    struct ClassInfo
    {
         
         
          IBase*      (*create)(unsigned int iid, IBase* outer);
          unsigned int  classId;
          std::string   name;
          IClassServer* server;

         
         
        bool operator==(const std::string& n) const /* RECON: unverified */ { return name == n; }
    };

     
     
    struct SingletonInfo
    {
        SingletonInfo() /* RECON: unverified */ {}

          IBase**       instance;    
          unsigned int  iid;
          unsigned int  classId;
          int           flags;
    };

private:
     
     
      int           m_refCount;
     
     
     
     
     
     
     
      std::map<IClassServer*, std::string> m_classServerTree;     
     
      std::map<unsigned int, unsigned int> m_defaultClasses;    
     
      std::vector<ClassInfo> m_classInfos;                
      std::map<std::string, SingletonInfo> m_normalSingletons;   
      bool          m_singletonsInit;      
     
      std::map<std::string, void*> m_simpleSingletons;    
};

}  
}  

#endif  

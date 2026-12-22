/* RECON: partial */ #line 1 "IO/Network/NetworkableInfo.h"
 
 
 

#ifndef IO_NETWORK_NETWORKABLEINFO_H      
#define IO_NETWORK_NETWORKABLEINFO_H

#include <string>
#include <list>
#include <map>
#include <vector>
#include <iosfwd>        

#include "../../Core/IBase.h"
#include "../../Core/Hash.h"

namespace dice {
namespace hfe {
namespace io {

 

#ifndef ENUMDEF_PredictionMode
#define ENUMDEF_PredictionMode
enum PredictionMode
{
    PMNone       = 0,
    PMLinear     = 1,
    PMCubic      = 2,
    PMUsePhysics = 3
};
#endif

std::istream& operator>>(std::istream& in, PredictionMode& mode);
std::ostream& operator<<(std::ostream& out, PredictionMode mode);

 
class INetworkableInfo : public IBase
{
public:
    virtual void           setName(const std::string& name)   = 0;    
    virtual const std::string& getName() const                = 0;    
    virtual int            getID() const                      = 0;    
    virtual void           setID(int id)                      = 0;    
    virtual void           setPredictionMode(PredictionMode)  = 0;    
    virtual PredictionMode getPredictionMode() const          = 0;    
    virtual void           setBasePriority(float priority)    = 0;    
    virtual float          getBasePriority() const            = 0;    
    virtual void           setIsUnique(bool unique)           = 0;    
    virtual bool           getIsUnique() const                = 0;    
    virtual void           setForceNetworkableId(bool force)  = 0;    
    virtual bool           getForceNetworkableId() const      = 0;    

    virtual ~INetworkableInfo() /* RECON: unverified */ {}                                    

    virtual int  getIsControlledBy() const                    = 0;    
    virtual void setIsControlledBy(int who)                   = 0;    
    virtual bool getHasOrientation() const                    = 0;    
    virtual void setHasOrientation(bool has)                  = 0;    
    virtual bool getHasYaw() const                            = 0;    
    virtual bool getHasPitch() const                          = 0;    
    virtual bool getHasRoll() const                           = 0;    
    virtual void setHasYaw(bool has)                          = 0;    
    virtual void setHasPitch(bool has)                        = 0;    
    virtual void setHasRoll(bool has)                         = 0;    

     
     
    bool m_isUsed;
};

 
 
class NetworkableInfo : public INetworkableInfo
{
public:
    NetworkableInfo();

    virtual void  addRef();                                    
    virtual int   getRef();                                    
    virtual int   release();                                   
    virtual void* queryInterface(unsigned int iid) const;      

    virtual void  setName(const std::string& name);            
    virtual const std::string& getName() const;                
    virtual int   getID() const;                               
    virtual void  setID(int id);                               
    virtual void  setPredictionMode(PredictionMode mode);      
    virtual PredictionMode getPredictionMode() const;          
    virtual void  setBasePriority(float priority);             
    virtual float getBasePriority() const;                     
    virtual void  setIsUnique(bool unique);                    
    virtual bool  getIsUnique() const;                         
    virtual void  setForceNetworkableId(bool force);           
    virtual bool  getForceNetworkableId() const;               

    virtual ~NetworkableInfo();                                
                                                               

    virtual int   getIsControlledBy() const;                   
    virtual void  setIsControlledBy(int who);                  
    virtual bool  getHasOrientation() const;                   
    virtual void  setHasOrientation(bool has);                 
    virtual bool  getHasYaw() const;                           
    virtual bool  getHasPitch() const;                         
    virtual bool  getHasRoll() const;                          
    virtual void  setHasYaw(bool has);                         
    virtual void  setHasPitch(bool has);                       
    virtual void  setHasRoll(bool has);                        

private:
      int         m_refCount;              
      int         m_isControlledBy;        
      bool        m_hasOrientation;
      bool        m_hasYaw;
      bool        m_hasPitch;
      bool        m_hasRoll;
      bool        m_isUnique;
      float       m_basePriority;          
      bool        m_forceNetworkableId;
      int         m_id;                    
      int         m_predictionMode;
      std::string m_name;
};

 
class INetworkableInfoManager : public IBase
{
public:
    virtual INetworkableInfo* getInfo(const std::string& name) const = 0;           
    virtual INetworkableInfo* getInfo(int id) const                  = 0;           
    virtual void deleteInfo(const std::string& name)                 = 0;           
    virtual void deleteInfo(int id)                                  = 0;           
    virtual void deleteInfo(const INetworkableInfo* info)            = 0;           
    virtual void deleteAllInfos()                                    = 0;           
    virtual const INetworkableInfo* getActiveNetworkableInfo() const = 0;           
    virtual void setActiveNetworkableInfo(const INetworkableInfo* i) = 0;           
    virtual INetworkableInfo* createNewInfo(const std::string& name) = 0;           
    virtual std::list<std::string>& getNetworkableInfoList()         = 0;           
    virtual const std::string& getWorkingFolderAndFile(const std::string& n) const = 0;   
    virtual std::vector<INetworkableInfo*>& getAllUsedTemplates() const = 0;        

    virtual ~INetworkableInfoManager() /* RECON: unverified */ {}                                           
};

 
class NetworkableInfoManager : public INetworkableInfoManager
{
public:
    NetworkableInfoManager();

    virtual void  addRef();                                    
    virtual int   getRef();                                    
    virtual int   release();                                   
    virtual void* queryInterface(unsigned int iid) const;      

    virtual INetworkableInfo* getInfo(const std::string& name) const;    
    virtual INetworkableInfo* getInfo(int id) const;                     
    virtual void deleteInfo(const std::string& name);                    
    virtual void deleteInfo(int id);                                     
    virtual void deleteInfo(const INetworkableInfo* info);               
    virtual void deleteAllInfos();                                       
    virtual const INetworkableInfo* getActiveNetworkableInfo() const;    
    virtual void setActiveNetworkableInfo(const INetworkableInfo* i);    
    virtual INetworkableInfo* createNewInfo(const std::string& name);    
    virtual std::list<std::string>& getNetworkableInfoList();            
    virtual const std::string& getWorkingFolderAndFile(const std::string& name) const;
                                                                         
    virtual std::vector<INetworkableInfo*>& getAllUsedTemplates() const;  

    virtual ~NetworkableInfoManager();                         
                                                               
    static IBase* create(unsigned int iid, IBase* outer);

private:
      int                                   m_refCount;               
      std::list<std::string>                m_networkableInfoList;
      std::map<int, INetworkableInfo*>      m_infoById;
      int                                   m_networkInfoIdCounter;   
      Hash<std::string,
                     const INetworkableInfo*,
                     StringHashFunc>                  m_infoByName;             
      const INetworkableInfo*               m_activeNetworkableInfo;  
      std::map<int, std::string>            m_workingFoldersAndFiles;
};

}  
}  
}  

#endif  

/* RECON: partial 33:4595 */ #line 1 "IO/Network/NetworkableInfo.cpp"
 

#include "NetworkableInfo.h"

#include <iostream>

#include "../Console/Console.h"      
#include "../../Core/Ids.h"          

namespace dice {
namespace hfe {
namespace io {

 

 
NetworkableInfo::NetworkableInfo()
/* RECON: different 33:40015 33:63531 */ {
    m_basePriority   = 1.0f;     
    m_refCount       = 1;        
    m_isControlledBy = -1;       

     
    m_hasOrientation     = false;    
    m_hasYaw             = false;    
    m_hasPitch           = false;    
    m_hasRoll            = false;    
    m_isUnique           = false;    
    m_forceNetworkableId = false;    

    m_predictionMode = 0;        
     
     
}

 
 
NetworkableInfo::~NetworkableInfo()
/* RECON: different 33:18862 33:20419 33:37703 */ {
}

 
void NetworkableInfo::addRef()
/* RECON: different 33:15472 */ {
    ++m_refCount;                
}

int NetworkableInfo::getRef()
{
    return m_refCount;
}

int NetworkableInfo::release()
{
     
     
    const int remaining = --m_refCount;
    if (remaining == 0 && this != 0)    
        delete this;                     
    return remaining;
}

 
void* NetworkableInfo::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<NetworkableInfo*>(this);
    if (iid == IID_INetworkableInfo)
        return const_cast<NetworkableInfo*>(this);
    return 0;
}

 
void NetworkableInfo::setName(const std::string& name)
{
    m_name = name;               
}

 
 
const std::string& NetworkableInfo::getName() const
{
    return m_name;
}

 
int NetworkableInfo::getID() const
{
    return m_id;                 
}

void NetworkableInfo::setID(int id)
{
    m_id = id;
}

 
void NetworkableInfo::setPredictionMode(PredictionMode mode)
{
    m_predictionMode = static_cast<int>(mode);       
}

PredictionMode NetworkableInfo::getPredictionMode() const
{
    return static_cast<PredictionMode>(m_predictionMode);
}

 
void NetworkableInfo::setBasePriority(float priority)
{
    m_basePriority = (priority > 255.0f) ? 255.0f : priority;
}

 
float NetworkableInfo::getBasePriority() const
{
    return m_basePriority;
}

 
void NetworkableInfo::setIsUnique(bool unique)
{
    m_isUnique = unique;         
}

bool NetworkableInfo::getIsUnique() const
{
    return m_isUnique;
}

 
 
void NetworkableInfo::setForceNetworkableId(bool force)
{
    m_forceNetworkableId = force;    
}

bool NetworkableInfo::getForceNetworkableId() const
{
    return m_forceNetworkableId;
}

 
 
int NetworkableInfo::getIsControlledBy() const
{
    return m_isControlledBy;     
}

void NetworkableInfo::setIsControlledBy(int who)
{
    m_isControlledBy = who;
}

 
bool NetworkableInfo::getHasOrientation() const
{
    return m_hasOrientation;     
}

void NetworkableInfo::setHasOrientation(bool has)
{
    m_hasOrientation = has;
}

 
bool NetworkableInfo::getHasYaw() const
{
    return m_hasYaw;             
}

bool NetworkableInfo::getHasPitch() const
{
    return m_hasPitch;           
}

bool NetworkableInfo::getHasRoll() const
{
    return m_hasRoll;            
}

 
void NetworkableInfo::setHasYaw(bool has)
{
    m_hasYaw = has;
}

void NetworkableInfo::setHasPitch(bool has)
{
    m_hasPitch = has;
}

void NetworkableInfo::setHasRoll(bool has)
{
    m_hasRoll = has;
}

 

 
 
NetworkableInfoManager::NetworkableInfoManager()
/* RECON: different 33:26048 33:31605 */ {
    m_refCount             = 1;      
    m_networkInfoIdCounter = 0;      
    m_activeNetworkableInfo = 0;     

     
    m_infoById.clear();
    m_infoByName.clear();
}

 
NetworkableInfoManager::~NetworkableInfoManager()
/* RECON: different 33:25492 33:40646 33:49542 */ {
}

 
void NetworkableInfoManager::addRef()
/* RECON: different 33:39410 */ {
    ++m_refCount;
}

int NetworkableInfoManager::getRef()
{
    return m_refCount;
}

int NetworkableInfoManager::release()
{
     
    const int remaining = --m_refCount;
    if (remaining == 0 && this != 0)    
        delete this;                     
    return remaining;
}

 
 
void* NetworkableInfoManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<NetworkableInfoManager*>(this);
    if (iid == IID_INetworkableInfoManager)
        return const_cast<NetworkableInfoManager*>(this);
    return 0;
}

 
INetworkableInfo* NetworkableInfoManager::getInfo(const std::string& name) const
/* RECON: different 33:49713 */ {
    if (name.length() == 0)
        return 0;

    const INetworkableInfo* info = 0;
    m_infoByName.get(name, info);

    INetworkableInfo* result = const_cast<INetworkableInfo*>(info);
    if (result != 0)
        result->m_isUsed = true;

    return result;
}

 
INetworkableInfo* NetworkableInfoManager::getInfo(int id) const
{
    std::map<int, INetworkableInfo*>::const_iterator i = m_infoById.find(id);
    if (i == m_infoById.end())
        return 0;

    INetworkableInfo* info = i->second;
    if (info != 0)
        info->m_isUsed = true;

    return info;
}

 
void NetworkableInfoManager::deleteInfo(const std::string& name)
{
    deleteInfo(getInfo(name));
}

void NetworkableInfoManager::deleteInfo(int id)
{
    deleteInfo(getInfo(id));
}

 
void NetworkableInfoManager::deleteInfo(const INetworkableInfo* info)
/* RECON: different 33:67823 */ {
    if (info == 0)
        return;

    const std::string& name = info->getName();
    m_infoByName.remove(name);

    m_infoById.erase(info->getID());
    m_workingFoldersAndFiles.erase(info->getID());
}

 
 
void NetworkableInfoManager::deleteAllInfos()
/* RECON: different 33:38971 */ {
    for (std::map<int, INetworkableInfo*>::iterator i = m_infoById.begin(); i != m_infoById.end(); ++i)
    {
         
         
        ::operator delete(i->second);
    }

    m_infoById.clear();
    m_infoByName.clear();
    m_workingFoldersAndFiles.clear();
}

 
const INetworkableInfo* NetworkableInfoManager::getActiveNetworkableInfo() const
{
    return m_activeNetworkableInfo;
}

void NetworkableInfoManager::setActiveNetworkableInfo(const INetworkableInfo* info)
{
    m_activeNetworkableInfo = info;
}

 
 
INetworkableInfo* NetworkableInfoManager::createNewInfo(const std::string& name)
/* RECON: different 33:16013 */ {
     
     
     
    const unsigned int bucket = m_infoByName.bucketOf(name);

    if (m_infoByName.exists(name, bucket))               
    {
        setActiveNetworkableInfo(0);
        return 0;
    }

    NetworkableInfo* info = new NetworkableInfo();       
    if (info == 0)                                       
    {
        setActiveNetworkableInfo(0);
        return 0;
    }

    info->setName(name);                                 

    if (!m_infoByName.exists(name, bucket))              
        m_infoByName.insert(name, info, bucket);

    info->setID(m_networkInfoIdCounter++);               
    info->m_isUsed = false;                              
    m_infoById.insert(std::make_pair(info->getID(), static_cast<INetworkableInfo*>(info)));   
    setActiveNetworkableInfo(info);                      

     
    const std::string& workingFile = mainConsole->getWorkingFile();
    if (workingFile.length() != 0)
        m_workingFoldersAndFiles.insert(std::make_pair(info->getID(), workingFile));

    return info;
}

 
 
std::list<std::string>& NetworkableInfoManager::getNetworkableInfoList()
/* RECON: different 33:35324 */ {
    m_networkableInfoList.clear();
    m_networkableInfoList.push_back("");

    for (std::map<int, INetworkableInfo*>::iterator i = m_infoById.begin(); i != m_infoById.end(); ++i)
        m_networkableInfoList.push_back(i->second->getName());

    return m_networkableInfoList;
}

 
const std::string& NetworkableInfoManager::getWorkingFolderAndFile(const std::string& name) const
/* RECON: different 33:17608 */ {
    static const std::string emptyString;

    const INetworkableInfo* info = getInfo(name);
    if (info == 0)
        return emptyString;

    std::map<int, std::string>::const_iterator i = m_workingFoldersAndFiles.find(info->getID());
    if (i == m_workingFoldersAndFiles.end())
        return emptyString;

    return i->second;
}

 
std::vector<INetworkableInfo*>& NetworkableInfoManager::getAllUsedTemplates() const
/* RECON: different 33:34185 */ {
    static std::vector<INetworkableInfo*> mUsedTemplates;    

    mUsedTemplates.clear();

    for (std::map<int, INetworkableInfo*>::const_iterator i = m_infoById.begin();
         i != m_infoById.end(); ++i)
    {
        INetworkableInfo* info = i->second;
        if (info->m_isUsed)
            mUsedTemplates.push_back(info);
    }

    return mUsedTemplates;
}

 
IBase* NetworkableInfoManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    NetworkableInfoManager* self = new NetworkableInfoManager();     
    void* itf = self->queryInterface(iid);               
    if (itf == 0)
        self->release();                                 
    return static_cast<IBase*>(itf);
}

}  
}  
}  

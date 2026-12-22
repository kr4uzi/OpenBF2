/* RECON: partial 33:3176 */ #line 1 "Animation/BoneAnimation/BoneManager.cpp"
 

#include "BoneManager.h"

#include "../../Core/StringUtil.h"       

namespace dice {
namespace anim {


 

BoneManager::BoneManager()
    : m_invalidName("Invalid bone name index")
/* RECON: unverified */ {
}

BoneManager& BoneManager::getInstance()
/* RECON: unverified */ {
    static BoneManager instance;
    return instance;
}


 

int BoneManager::addBoneName(const std::string& name)
/* RECON: different 33:59604 */ {
    for (size_t i = 0; i < m_names.size(); ++i)
    {
        if (hfe::compareIgnoreCase(name.c_str(), m_names[i].c_str()) == 0)
            return static_cast<int>(i);
    }

    m_names.push_back(name);
    return static_cast<int>(m_names.size()) - 1;
}

 
 
int BoneManager::getBoneNameIndex(const std::string& name) const
/* RECON: unverified */ {
    for (size_t i = 0; i < m_names.size(); ++i)
    {
        if (hfe::compareIgnoreCase(name.c_str(), m_names[i].c_str()) == 0)
            return static_cast<int>(i);
    }
    return -1;
}


 

const std::string& BoneManager::getBoneName(short index) const
/* RECON: unverified */ {
    if (index >= static_cast<short>(m_names.size()))
        return m_invalidName;
    return m_names[static_cast<size_t>(index)];       
}


 

void BoneManager::debugInfo() const
/* RECON: unverified */ {
    for (size_t i = 0; i < m_names.size(); ++i)
    {
         
    }
}

}  
}  

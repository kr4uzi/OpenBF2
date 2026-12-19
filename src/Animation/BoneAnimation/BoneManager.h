#ifndef ANIMATION_BONEANIMATION_BONEMANAGER_H
#define ANIMATION_BONEANIMATION_BONEMANAGER_H

#include <string>
#include <vector>

namespace dice {
namespace anim {

class BoneManager
{
public:

    static BoneManager& getInstance();

    int addBoneName(const std::string& name);

    int getBoneNameIndex(const std::string& name);

    const std::string& getBoneName(short index);

    void debugInfo();

private:
    BoneManager() : m_invalidName("Invalid bone name index") {}

      std::vector<std::string> m_names;
      std::string m_invalidName;
};

}
}

#endif

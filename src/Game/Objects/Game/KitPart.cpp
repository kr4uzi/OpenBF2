/* RECON: partial 33:1340 */ #line 1 "Game/Objects/Game/KitPart.cpp"
 
#include <iostream>
#include "KitPart.h"
#include "../../../Animation/BoneAnimation/BoneManager.h"
#include "../../../Core/Ids.h"
#include <utility>

namespace dice { namespace hfe { namespace world {

KitPart::KitPart(const KitPartTemplate* objectTemplate) : Bundle(objectTemplate), m_refCount(1) {}
void KitPart::setTeam(int team)
/* RECON: different 33:25709 */ {
    const KitPartTemplate* objectTemplate = static_cast<const KitPartTemplate*>(m_template);
    m_team = team;
    const __typeof__(objectTemplate->m_teamGeometry.find(team)) geometry = objectTemplate->m_teamGeometry.find(team);
     
    if (geometry == objectTemplate->m_teamGeometry.end())
    {
        char message[320];
        (void)objectTemplate->m_teamGeometry.find(0);
    }
    if (geometry != objectTemplate->m_teamGeometry.end())
        setGeometry(this, geometry->second);
}
static int stub_2(int*) /* RECON: stub 33:25709 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; } int KitPart::getRank() const { return m_kitPartTemplate->m_rank; }
int KitPart::getKitPartIndex() { return m_kitPartTemplate->m_kitPartIndex; }
KitPartTemplate::KitPartTemplate() : m_kitPartIndex(-1), m_rank(1) {}
void KitPartTemplate::setBoneName(std::string name)
{
    m_boneNameIndex = static_cast<short>(anim::BoneManager::getInstance().addBoneName(name));
}
const std::string& KitPartTemplate::getBoneName()
{
    return anim::BoneManager::getInstance().getBoneName(m_boneNameIndex);
}
KitPart::~KitPart() /* RECON: unverified */ {}
 
void KitPart::addRef() { ++m_refCount; }
int KitPart::getRef() { return m_refCount; }

 
 
 
void KitPartTemplate::setTeamGeometry(int team, std::string geometry)
/* RECON: unverified */ {
    m_teamGeometry.insert(std::make_pair(team, geometry));
}

int KitPart::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (!count) delete this;
    return count;
}
void* KitPart::queryInterface(unsigned int iid) const
/* RECON: different 33:24027 */ {
    KitPart* self = const_cast<KitPart*>(this);
    if (iid == IID_IBase) return static_cast<IObject*>(self);
    if (iid == IID_IKitPart) return static_cast<IKitPart*>(self);
    if (iid == IID_IObject) return static_cast<IObject*>(self);
    return iid == io::IID_IConsoleSaveable ? static_cast<io::IConsoleSaveable*>(self) : 0;
}
KitPartTemplate::~KitPartTemplate() /* RECON: different 33:57631 */ {}
unsigned int KitPartTemplate::getClassID() const { return CID_KitPartTemplate; }
IObject* KitPartTemplate::createObject() const { return new KitPart(this); }
void* KitPartTemplate::queryImplementation(unsigned int cid)
{
    if (cid == CID_KitPartTemplate) return this;
    return BundleTemplate::queryImplementation(cid);
}
short KitPartTemplate::getBoneNameIndex() { return m_boneNameIndex; }
void KitPartTemplate::setCopyLinksCount(int count) { m_copyLinksCount = count; }
int KitPartTemplate::getCopyLinksCount() { return m_copyLinksCount; }

} } }
static int stub_end(int*) /* RECON: stub 33:1346 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }

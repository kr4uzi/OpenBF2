#line 1 "Game/Objects/Game/DestroyableWindowsBundle.h"
 
#ifndef GAME_OBJECTS_GAME_DESTROYABLEWINDOWSBUNDLE_H
#define GAME_OBJECTS_GAME_DESTROYABLEWINDOWSBUNDLE_H

#include "../Base/Bundle.h"

namespace dice { namespace hfe {
class DestroyableWindowsBundleNetworkable;
namespace world {
class DestroyableWindowTemplate;
class DestroyableWindowsBundleTemplate;

 
class DestroyableWindow : public SimpleObject
{
public:
    explicit DestroyableWindow(const DestroyableWindowTemplate*);
    virtual ~DestroyableWindow();
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual void initNetworkableComp();
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    void setIsBroken(bool);
    bool getIsBroken() const;
private:
    volatile int m_refCount;   
    bool m_isBroken;  
};

 
class DestroyableWindowsBundle : public Bundle
{
public:
    explicit DestroyableWindowsBundle(const DestroyableWindowsBundleTemplate*);
    virtual ~DestroyableWindowsBundle();
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual void init();
    virtual void initNetworkableComp();
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    void updateStates(unsigned int);
    unsigned int getNumStates() const;  
    void handleChildCollision(DestroyableWindow*);
private:
    friend class ::dice::hfe::DestroyableWindowsBundleNetworkable;
    volatile int m_refCount;                 
    unsigned int m_states;          
    unsigned int m_previousStates;  
};
} } }
#endif

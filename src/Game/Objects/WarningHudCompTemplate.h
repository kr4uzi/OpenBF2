/* RECON: partial */ #line 1 "Game/Objects/WarningHudCompTemplate.h"
 
 
 
 

#ifndef GAME_OBJECTS_WARNINGHUDCOMPTEMPLATE_H
#define GAME_OBJECTS_WARNINGHUDCOMPTEMPLATE_H

#include <string>

#include "CompTemplateInterfaces.h"
#include "IObjectComponent.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {


#ifndef ENUMFWD_WarningState
#define ENUMFWD_WarningState
enum WarningState {};
#endif


 
struct WarningHudInfo
{
    std::string firstWarningSound;
    std::string secondWarningSound;
    int warningType;
};

class IWarningHudComp : public IObjectComponent
{
public:
    virtual void setWarningState(WarningState state) = 0;
    virtual WarningState getWarningState() = 0;
    virtual WarningHudInfo* getHudInfo() = 0;
     
     
    virtual std::string* getHudIcons() = 0;

protected:
    ~IWarningHudComp() /* RECON: unverified */ {}
};

class WarningHudCompTemplate;

class WarningHudComp : public IWarningHudComp
{
public:
    explicit WarningHudComp(WarningHudCompTemplate* componentTemplate);

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int id) const;
    virtual unsigned int getInterfaceID() const;
    virtual void init(IObject* object);
    virtual void setObject(IObject* object);
    virtual IObject* getObject() const;
    virtual bool hasUpdate() const;
    virtual void handleUpdate(float deltaTime);
    virtual void setWarningState(WarningState state);
    virtual WarningState getWarningState();
    virtual WarningHudInfo* getHudInfo();
    virtual std::string* getHudIcons();
    virtual ~WarningHudComp();

private:
    volatile int m_refCount;
    WarningHudCompTemplate* m_componentTemplate;
    IObject* m_object;
    WarningState m_warningState;
};

 
 
 
class WarningHudCompTemplate : public IWarningHudCompTemplate, public io::IConsoleSaveable
{
public:
    WarningHudCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int id) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void objectCreated(IObject* object);
    virtual void objectDestroyed(IObject* object);
    virtual void setTemplate(IObjectTemplate* objectTemplate);
    virtual void* queryImplementation(unsigned int id);
    virtual void setWarningType(int warningType);
    virtual int getWarningType();
    virtual void setFirstWarningSound(std::string sound);
    virtual std::string getFirstWarningSound();
    virtual void setSecondWarningSound(std::string sound);
    virtual std::string getSecondWarningSound();
    virtual void setWarningIcon(std::string icon);
    virtual std::string getWarningIcon();
    virtual ~WarningHudCompTemplate();
    virtual bool makeScript(io::IStream* stream);

private:
    friend class WarningHudComp;

    volatile int m_refCount;
    bool m_firstComponentPending;

     
     
    std::string m_unresolvedString10;
    std::string m_unresolvedString14;
    WarningHudInfo m_hudInfo;
    std::string m_warningIcon;

     
     
    int m_unresolvedTail;
};

}  
}  
}  

#endif  

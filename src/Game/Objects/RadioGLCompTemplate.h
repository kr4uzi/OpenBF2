#ifndef GAME_OBJECTS_RADIOGLCOMPTEMPLATE_H
#define GAME_OBJECTS_RADIOGLCOMPTEMPLATE_H

#include "../../Core/Ids.h"
#include <string>

#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;
class RadioGLComp;

class RadioGLCompTemplate : public IRadioGLCompTemplate, public io::IConsoleSaveable
{
public:
    RadioGLCompTemplate();

    virtual void  addRef() { ++m_refCount; }
    virtual int   getRef() { return m_refCount; }
    virtual int   release() {
        int remaining = m_refCount;
        --remaining;
        m_refCount = remaining;
        if (!remaining)
            delete this;
        return remaining;
    }
    virtual void* queryInterface(unsigned int iid) const {
        if (iid == IID_IBase)
            return const_cast<RadioGLCompTemplate*>(this);
        if (iid == IID_IObjectTemplateComponent)
            return const_cast<RadioGLCompTemplate*>(this);
        if (iid == IID_IRadioGLCompTemplate)
            return const_cast<RadioGLCompTemplate*>(this);
        if (iid == io::IID_IConsoleSaveable)
            return static_cast<io::IConsoleSaveable*>(const_cast<RadioGLCompTemplate*>(this));
        return 0;
    }
    virtual unsigned int getClassID() const { return CID_RadioGLCompTemplate; }
    virtual unsigned int getInterfaceID() { return IID_IRadioGLCompTemplate; }
    virtual IObjectComponent* createComponent();
    virtual void  objectCreated(IObject*) {}
    virtual void  objectDestroyed(IObject*) {}
    virtual void  setTemplate(IObjectTemplate*) {}
    virtual void* queryImplementation(unsigned int classId) {
        if (classId == getClassID())
            return this;
        return 0;
    }
    virtual void setFailMessage(std::string v) { m_failMessage = v; }      virtual std::string getFailMessage() { return m_failMessage; }
    virtual void setUseMessage(std::string v) { m_useMessage = v; }       virtual std::string getUseMessage() { return m_useMessage; }
    virtual void setDestroyedMessage(std::string v) { m_destroyedMessage = v; } virtual std::string getDestroyedMessage() { return m_destroyedMessage; }
    virtual void setRepairedMessage(std::string v) { m_repairedMessage = v; }  virtual std::string getRepairedMessage() { return m_repairedMessage; }
    virtual void setSpottedMessage(std::string v) { m_spottedMessage = v; }   virtual std::string getSpottedMessage() { return m_spottedMessage; }
    virtual ~RadioGLCompTemplate();
    virtual bool makeScript(io::IStream*);

    friend class RadioGLComp;

protected:
      volatile int   m_refCount;

      bool  m_needsBuild;

      bool  _byteD;
      bool  _byteE;
      bool  _byteF;

      std::string m_failMessage;
      std::string m_useMessage;
      std::string m_destroyedMessage;
      std::string m_repairedMessage;
      std::string m_spottedMessage;

      std::string _string24;
      std::string _string28;
};

}
}
}

#endif

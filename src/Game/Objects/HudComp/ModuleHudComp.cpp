/* RECON: partial 33:8628 */ #line 1 "Game/Objects/HudComp/ModuleHudComp.cpp"
#include <string>
#include <utility>
#include <sstream>
#include <iostream>
#include <list>
#include <vector>
namespace dice { namespace hfe {
class ConsoleObject
{
public:
    static const char* mDefaultStaticObjectName;
    static const char* mDefaultDynamicObjectName;
    static unsigned int mDefaultAccess;
    static unsigned char mDefaultCategory;
    virtual ~ConsoleObject() {}
    virtual void*         getObject() const = 0;
    virtual const char*   getObjectName() const = 0;
    virtual const char*   getFunctionName() const = 0;
    virtual int           getType() const = 0;
    virtual int           getAccess() const = 0;
    virtual unsigned char getCategory() const = 0;
    virtual const char*   getReturnType() const = 0;
    virtual const char*   getArgType(int index) const = 0;
    virtual int           getMinNoArgs() const = 0;
    virtual int           getMaxNoArgs() const = 0;
    virtual bool          isActive() const = 0;
    virtual bool          hasRange() const = 0;
    virtual std::pair<const void*, const void*> getRange() const = 0;
    virtual std::pair<std::string, std::string> getRangeAsString() const = 0;
    virtual std::string   getDeltaAsString() const = 0;
    virtual bool          hasReturnValue() const = 0;
    virtual bool          isDynamic() const = 0;
    virtual bool          isSetGet() const = 0;
    virtual bool          hasBundledType() const = 0;
    virtual std::string   getTypeDescription() const = 0;
    virtual std::string   execute(std::string* args, int argCount) = 0;
};

class ConsoleObjectBaseImpl : public ConsoleObject
{
public:
    virtual ~ConsoleObjectBaseImpl() /* RECON: unverified */ {}
    virtual void*         getObject() const;
    virtual const char*   getObjectName() const;
    virtual const char*   getFunctionName() const;
    virtual int           getType() const;
    virtual int           getAccess() const;
    virtual unsigned char getCategory() const;
    virtual const char*   getReturnType() const;
    virtual const char*   getArgType(int index) const;
    virtual int           getMinNoArgs() const;
    virtual int           getMaxNoArgs() const;
    virtual bool          isActive() const;
    virtual bool          hasRange() const;
    virtual std::pair<const void*, const void*> getRange() const;
    virtual std::pair<std::string, std::string> getRangeAsString() const;
    virtual std::string   getDeltaAsString() const;
    virtual bool          hasReturnValue() const;
    virtual bool          isDynamic() const;
    virtual bool          isSetGet() const;
    virtual bool          hasBundledType() const;
    virtual std::string   getTypeDescription() const;
    virtual std::string   execute(std::string* args, int argCount);
    virtual bool        isObjectActive() const;
    virtual void* executeObjectMethod();
    virtual std::string getReturnValueAsString() const;
    virtual void        setArgFromString(int index,
                                         const std::string&);
    virtual bool        objectHasRange() const;
    virtual std::pair<const void*, const void*> getObjectRange() const;
    virtual std::string getObjectDeltaAsString() const;
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const;
    virtual bool checkObjectRange(bool);
    virtual bool        objectHasBundledType() const;
    virtual std::string getObjectTypeDescription() const;
protected:
     int           m_type;
     const char*   m_objectName;
     const char*   m_functionName;
     int           m_access;
     unsigned char m_category;
     int           m_minNoArgs;
     int           m_maxNoArgs;
     int           m_argCount;
     std::string*  m_args[10];
     const char*   m_returnType;
     const char*   m_argTypes[10];
     int           m_argNeedsConversion[10];
     bool          m_hasReturnValue;
     bool          m_isDynamic;
};
class SetConsoleClassDefaults
{
public:
    SetConsoleClassDefaults(const char* objectName, unsigned int access, unsigned char category);
};
struct ClassRegInfo;
struct SingletonRegInfo;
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
class IModule : public IClassServer
{
public:
    virtual bool  init() = 0;
    virtual bool  close() = 0;
protected:
    ~IModule() /* RECON: unverified */ {}
};
class ConsoleObjects
{
public:
    bool registerConsoleObjects(std::list<ConsoleObject*>&);
    bool unregisterConsoleObjects(std::list<ConsoleObject*>&);
};
extern ConsoleObjects* mainConsoleObjects;
namespace world {
class IObjectTemplateComponent;
IObjectTemplateComponent* getActiveTemplateComponent(unsigned int);
extern const unsigned int IID_IHelpHudCompTemplate;
extern const unsigned int IID_IPostProcessCompTemplate;
extern const unsigned int IID_IStrategicObjectCompTemplate;
extern const unsigned int IID_IVehicleHudCompTemplate;
extern const unsigned int IID_IWarningHudCompTemplate;
extern const unsigned int IID_IWeaponHudCompTemplate;
class IHelpHudCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void unresolvedSlot11();
    virtual void unresolvedSlot12();
    virtual void unresolvedSlot13();
    virtual void unresolvedSlot14();
    virtual void unresolvedSlot15();
    virtual void unresolvedSlot16();
    virtual void unresolvedSlot17();
    virtual void unresolvedSlot18();
    virtual void unresolvedSlot19();
    virtual void unresolvedSlot20();
    virtual void unresolvedSlot21();
    virtual void unresolvedSlot22();
    virtual void unresolvedSlot23();
    virtual void unresolvedSlot24();
    virtual void unresolvedSlot25();
    virtual void unresolvedSlot26();
    virtual void unresolvedSlot27();
    virtual void unresolvedSlot28();
    virtual void unresolvedSlot29();
    virtual void unresolvedSlot30();
    virtual void unresolvedSlot31();
    virtual void unresolvedSlot32();
    virtual void unresolvedSlot33();
    virtual void unresolvedSlot34();
    virtual void unresolvedSlot35();
    virtual void unresolvedSlot36();
    virtual void unresolvedSlot37();
    virtual void unresolvedSlot38();
    virtual void setCloseToDistance(int);
    virtual int getCloseToDistance();
};
class IPostProcessCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void setTvInterference(float);
    virtual float getTvInterference();
    virtual void setTvDistortionRoll(float);
    virtual float getTvDistortionRoll();
    virtual void setTvDistortionFreq(float);
    virtual float getTvDistortionFreq();
    virtual void setTvDistortionScale(float);
    virtual float getTvDistortionScale();
};
class IStrategicObjectCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void unresolvedSlot11();
    virtual void unresolvedSlot12();
    virtual void unresolvedSlot13();
    virtual void unresolvedSlot14();
    virtual void unresolvedSlot15();
    virtual void unresolvedSlot16();
    virtual void unresolvedSlot17();
    virtual void unresolvedSlot18();
    virtual void setPart(int);
    virtual int getPart();
    virtual void set3dMapIcon(int);
    virtual int get3dMapIcon() const;
};
class IVehicleHudCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void setGuiIndex(int);
    virtual int getGuiIndex();
    virtual void unresolvedSlot13();
    virtual void unresolvedSlot14();
    virtual void unresolvedSlot15();
    virtual void unresolvedSlot16();
    virtual void unresolvedSlot17();
    virtual void unresolvedSlot18();
    virtual void unresolvedSlot19();
    virtual void unresolvedSlot20();
    virtual void unresolvedSlot21();
    virtual void unresolvedSlot22();
    virtual void unresolvedSlot23();
    virtual void unresolvedSlot24();
    virtual void setShowCrossHair(bool);
    virtual bool getShowCrossHair();
    virtual void setUsePlayerIcon(bool);
    virtual bool getUsePlayerIcon();
    virtual void setDisableOnSprint(bool);
    virtual bool getDisableOnSprint();
    virtual void setUseChildHud(bool);
    virtual bool getUseChildHud();
    virtual void setStandardHelpEnabled(bool);
    virtual bool getStandardHelpEnabled();
    virtual void unresolvedSlot35();
    virtual void unresolvedSlot36();
    virtual void setHasTurretIcon(bool);
    virtual bool getHasTurretIcon();
    virtual void setShowInfo(bool);
    virtual bool getShowInfo();
    virtual void setIsCoDriver(bool);
    virtual bool getIsCoDriver();
    virtual void unresolvedSlot43();
    virtual void unresolvedSlot44();
    virtual void unresolvedSlot45();
    virtual void unresolvedSlot46();
    virtual void unresolvedSlot47();
    virtual void unresolvedSlot48();
    virtual void unresolvedSlot49();
    virtual void setMiniMapIconSize(int);
    virtual int getMiniMapIconSize();
    virtual void unresolvedSlot52();
    virtual void unresolvedSlot53();
    virtual void unresolvedSlot54();
    virtual void unresolvedSlot55();
    virtual void setSpottedIconSize(int);
    virtual int getSpottedIconSize();
    virtual void setMaxClimbSpeed(int);
    virtual int getMaxClimbSpeed();
    virtual void unresolvedSlot60();
    virtual void unresolvedSlot61();
    virtual void setVehicleType(int);
    virtual int getVehicleType();
    virtual void setUseSelectionIcons(bool);
    virtual bool getUseSelectionIcons();
    virtual void setDisplaySelectionOnEnter(bool);
    virtual bool getDisplaySelectionOnEnter();
    virtual void setUseVehicleCommRose(bool);
    virtual bool getUseVehicleCommRose();
};
class IWarningHudCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void setWarningType(int);
    virtual int getWarningType();
};
class IWeaponHudCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void setGuiIndex(int);
    virtual int getGuiIndex();
    virtual void setAltGuiIndex(int);
    virtual int getAltGuiIndex();
    virtual void unresolvedSlot15();
    virtual void unresolvedSlot16();
    virtual void unresolvedSlot17();
    virtual void unresolvedSlot18();
    virtual void setEnableMouse(bool);
    virtual bool getEnableMouse();
    virtual void unresolvedSlot21();
    virtual void unresolvedSlot22();
    virtual void unresolvedSlot23();
    virtual void unresolvedSlot24();
    virtual void unresolvedSlot25();
    virtual void unresolvedSlot26();
    virtual void unresolvedSlot27();
    virtual void unresolvedSlot28();
    virtual void unresolvedSlot29();
    virtual void unresolvedSlot30();
    virtual void setCrosshairIconSize(int);
    virtual int getCrosshairIconSize();
    virtual void unresolvedSlot33();
    virtual void unresolvedSlot34();
    virtual void unresolvedSlot35();
    virtual void unresolvedSlot36();
    virtual void unresolvedSlot37();
    virtual void unresolvedSlot38();
    virtual void unresolvedSlot39();
    virtual void unresolvedSlot40();
    virtual void unresolvedSlot41();
    virtual void unresolvedSlot42();
    virtual void setHasFireRate(bool);
    virtual bool getHasFireRate();
    virtual void setHasMag(bool);
    virtual bool getHasMag();
    virtual void setHasRangeFinder(bool);
    virtual bool getHasRangeFinder();
    virtual void setSwitchGuiOnCamera(bool);
    virtual bool getSwitchGuiOnCamera();
    virtual void unresolvedSlot51();
    virtual void unresolvedSlot52();
    virtual void unresolvedSlot53();
    virtual void setShowAmmo(bool);
    virtual bool getShowAmmo();
    virtual void setShowClips(bool);
    virtual bool getShowClips();
    virtual void setDeviationFactor(int);
    virtual int getDeviationFactor();
    virtual void setMaxVisualDeviation(int);
    virtual int getMaxVisualDeviation();
    virtual void setMinVisualDeviation(int);
    virtual int getMinVisualDeviation();
    virtual void setEnablePostProcessingOnGuiIndex(int);
    virtual int getEnablePostProcessingOnGuiIndex();
    virtual void unresolvedSlot66();
    virtual void unresolvedSlot67();
    virtual void unresolvedSlot68();
    virtual void unresolvedSlot69();
    virtual void unresolvedSlot70();
    virtual void unresolvedSlot71();
    virtual void setShowInfo(bool);
    virtual bool getShowInfo();
    virtual void setDisableOnSprint(bool);
    virtual bool getDisableOnSprint();
    virtual void setDisplaySelectOnActivation(bool);
    virtual bool getDisplaySelectOnActivation();
};


namespace {
static std::list<ConsoleObject*> hudCompTemplList;
static SetConsoleClassDefaults ObjectTemplatefullAccessSetConsoleClassDefaults("ObjectTemplate", 2, 0);
class ConsoleClass60 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass60()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "postProcess.tvInterference";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IPostProcessCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->getTvInterference();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->setTvInterference(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:63754 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:10740 */ {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass60 consoleObject60;
class ConsoleClass61 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass61()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "postProcess.tvDistortionRoll";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IPostProcessCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->getTvDistortionRoll();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->setTvDistortionRoll(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:46899 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass61 consoleObject61;
class ConsoleClass62 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass62()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "postProcess.tvDistortionFreq";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IPostProcessCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->getTvDistortionFreq();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->setTvDistortionFreq(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass62 consoleObject62;
class ConsoleClass63 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass63()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "postProcess.tvDistortionScale";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IPostProcessCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->getTvDistortionScale();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IPostProcessCompTemplate*>(getActiveTemplateComponent(IID_IPostProcessCompTemplate))->setTvDistortionScale(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass63 consoleObject63;
class ConsoleClass66 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass66()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.guiIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getGuiIndex();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setGuiIndex(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass66 consoleObject66;
class ConsoleClass73 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass73()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.usePlayerIcon";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getUsePlayerIcon();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setUsePlayerIcon(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:12795 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass73 consoleObject73;
class ConsoleClass74 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass74()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.useChildHud";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getUseChildHud();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setUseChildHud(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass74 consoleObject74;
class ConsoleClass75 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass75()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.standardHelpEnabled";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getStandardHelpEnabled();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setStandardHelpEnabled(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass75 consoleObject75;
class ConsoleClass76 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass76()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.hasTurretIcon";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getHasTurretIcon();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setHasTurretIcon(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass76 consoleObject76;
class ConsoleClass77 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass77()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.showCrossHair";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getShowCrossHair();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setShowCrossHair(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass77 consoleObject77;
class ConsoleClass78 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass78()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.isCoDriver";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getIsCoDriver();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setIsCoDriver(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass78 consoleObject78;
class ConsoleClass79 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass79()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.showInfo";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getShowInfo();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setShowInfo(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass79 consoleObject79;
class ConsoleClass80 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass80()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.disableOnSprint";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getDisableOnSprint();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setDisableOnSprint(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass80 consoleObject80;
class ConsoleClass81 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass81()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.enablePostProcessingOnGuiIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass81 consoleObject81;
class ConsoleClass83 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass83()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.miniMapIconSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getMiniMapIconSize();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setMiniMapIconSize(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:14465 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:41960 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass83 consoleObject83;
class ConsoleClass86 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass86()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.spottedIconSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getSpottedIconSize();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setSpottedIconSize(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:66408 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass86 consoleObject86;
class ConsoleClass87 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass87()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.maxClimbSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getMaxClimbSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setMaxClimbSpeed(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass87 consoleObject87;
class ConsoleClass91 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass91()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.vehicleType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getVehicleType();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setVehicleType(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:41519 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:27325 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass91 consoleObject91;
class ConsoleClass93 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass93()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.useSelectionIcons";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getUseSelectionIcons();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setUseSelectionIcons(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:23975 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass93 consoleObject93;
class ConsoleClass94 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass94()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.displaySelectionOnEnter";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getDisplaySelectionOnEnter();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setDisplaySelectionOnEnter(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass94 consoleObject94;
class ConsoleClass95 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass95()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleHud.useVehicleCommRose";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IVehicleHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->getUseVehicleCommRose();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IVehicleHudCompTemplate*>(getActiveTemplateComponent(IID_IVehicleHudCompTemplate))->setUseVehicleCommRose(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass95 consoleObject95;
class ConsoleClass100 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass100()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.guiIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getGuiIndex();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setGuiIndex(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:48951 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:10646 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass100 consoleObject100;
class ConsoleClass101 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass101()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.altGuiIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getAltGuiIndex();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setAltGuiIndex(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:22593 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:61539 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass101 consoleObject101;
class ConsoleClass103 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass103()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.enableMouse";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getEnableMouse();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setEnableMouse(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:18371 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:54587 */ {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass103 consoleObject103;
class ConsoleClass105 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass105()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.crosshairIconSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getCrosshairIconSize();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setCrosshairIconSize(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:14421 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:26768 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass105 consoleObject105;
class ConsoleClass115 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass115()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.hasMag";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getHasMag();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setHasMag(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:43686 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass115 consoleObject115;
class ConsoleClass116 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass116()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.showAmmo";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getShowAmmo();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setShowAmmo(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass116 consoleObject116;
class ConsoleClass117 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass117()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.ShowClips";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getShowClips();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setShowClips(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass117 consoleObject117;
class ConsoleClass118 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass118()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.hasFireRate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getHasFireRate();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setHasFireRate(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass118 consoleObject118;
class ConsoleClass119 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass119()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.hasRangeFinder";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getHasRangeFinder();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setHasRangeFinder(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass119 consoleObject119;
class ConsoleClass120 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass120()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.switchGuiOnCamera";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getSwitchGuiOnCamera();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setSwitchGuiOnCamera(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass120 consoleObject120;
class ConsoleClass121 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass121()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.showInfo";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getShowInfo();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setShowInfo(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass121 consoleObject121;
class ConsoleClass122 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass122()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.disableOnSprint";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getDisableOnSprint();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setDisableOnSprint(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass122 consoleObject122;
class ConsoleClass123 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass123()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.displaySelectOnActivation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getDisplaySelectOnActivation();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setDisplaySelectOnActivation(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass123 consoleObject123;
class ConsoleClass124 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass124()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.deviationFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getDeviationFactor();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setDeviationFactor(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass124 consoleObject124;
class ConsoleClass125 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass125()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.maxVisualDeviation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getMaxVisualDeviation();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setMaxVisualDeviation(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass125 consoleObject125;
class ConsoleClass126 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass126()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.minVisualDeviation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getMinVisualDeviation();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setMinVisualDeviation(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass126 consoleObject126;
class ConsoleClass127 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass127()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponHud.enablePostProcessingOnGuiIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->getEnablePostProcessingOnGuiIndex();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWeaponHudCompTemplate*>(getActiveTemplateComponent(IID_IWeaponHudCompTemplate))->setEnablePostProcessingOnGuiIndex(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass127 consoleObject127;
class ConsoleClass141 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass141()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "warningHud.warningType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWarningHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IWarningHudCompTemplate*>(getActiveTemplateComponent(IID_IWarningHudCompTemplate))->getWarningType();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IWarningHudCompTemplate*>(getActiveTemplateComponent(IID_IWarningHudCompTemplate))->setWarningType(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:12532 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass141 consoleObject141;
class ConsoleClass157 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass157()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "helpHud.closeToDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IHelpHudCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IHelpHudCompTemplate*>(getActiveTemplateComponent(IID_IHelpHudCompTemplate))->getCloseToDistance();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IHelpHudCompTemplate*>(getActiveTemplateComponent(IID_IHelpHudCompTemplate))->setCloseToDistance(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:43132 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:31655 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass157 consoleObject157;
class ConsoleClass168 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass168()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "strategicObject.part";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IStrategicObjectCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IStrategicObjectCompTemplate*>(getActiveTemplateComponent(IID_IStrategicObjectCompTemplate))->getPart();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IStrategicObjectCompTemplate*>(getActiveTemplateComponent(IID_IStrategicObjectCompTemplate))->setPart(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:19428 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:41216 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass168 consoleObject168;
class ConsoleClass169 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass169()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "strategicObject.3dMapIcon";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        hudCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IStrategicObjectCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IStrategicObjectCompTemplate*>(getActiveTemplateComponent(IID_IStrategicObjectCompTemplate))->get3dMapIcon();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IStrategicObjectCompTemplate*>(getActiveTemplateComponent(IID_IStrategicObjectCompTemplate))->set3dMapIcon(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:50540 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:36617 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass169 consoleObject169;
}
class HudCompModule : public IModule
{
public:
    virtual void addRef();
    virtual int  getRef();
    virtual int  release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void getClassList(std::vector<ClassRegInfo>&);
    virtual void getSingletonList(std::vector<SingletonRegInfo>&);
    virtual bool  init();
    virtual bool  close();
private:
    int m_refCount;
};

bool HudCompModule::init()
/* RECON: unverified 33:29673 */ {
    mainConsoleObjects->registerConsoleObjects(hudCompTemplList);
    return true;
}
}
} }
/* RECON: missing 33:10384 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:10421 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::getObjectRange */
/* RECON: missing 33:10443 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::~ConsoleClass114 */
/* RECON: missing 33:10457 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::getObjectRange */
/* RECON: missing 33:10462 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::setArgFromString */
/* RECON: missing 33:10622 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:10737 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::objectHasRange */
/* RECON: missing 33:11048 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:11197 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::checkObjectRange */
/* RECON: missing 33:11199 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::executeObjectMethod */
/* RECON: missing 33:11246 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::executeObjectMethod */
/* RECON: missing 33:11498 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::checkObjectRange */
/* RECON: missing 33:11664 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::objectHasRange */
/* RECON: missing 33:11833 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::getObjectRange */
/* RECON: missing 33:12113 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::executeObjectMethod */
/* RECON: missing 33:12122 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::getObjectRangeAsString */
/* RECON: missing 33:12205 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:12246 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::getObjectRangeAsString */
/* RECON: missing 33:12421 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::getObjectRangeAsString */
/* RECON: missing 33:12884 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::executeObjectMethod */
/* RECON: missing 33:12978 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::getObjectRangeAsString */
/* RECON: missing 33:13156 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::getObjectRangeAsString */
/* RECON: missing 33:13320 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::getObjectRange */
/* RECON: missing 33:13412 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::setArgFromString */
/* RECON: missing 33:13471 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::executeObjectMethod */
/* RECON: missing 33:13575 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::isObjectActive */
/* RECON: missing 33:13928 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::executeObjectMethod */
/* RECON: missing 33:14498 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::objectHasRange */
/* RECON: missing 33:14519 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::isObjectActive */
/* RECON: missing 33:14564 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::setArgFromString */
/* RECON: missing 33:14577 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::isObjectActive */
/* RECON: missing 33:14887 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::~ConsoleClass136 */
/* RECON: missing 33:15025 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::getObjectRange */
/* RECON: missing 33:15122 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::setArgFromString */
/* RECON: missing 33:15225 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::~ConsoleClass109 */
/* RECON: missing 33:15232 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::checkObjectRange */
/* RECON: missing 33:15239 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::isObjectActive */
/* RECON: missing 33:15247 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::~ConsoleClass144 */
/* RECON: missing 33:15266 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::setArgFromString */
/* RECON: missing 33:15272 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::isObjectActive */
/* RECON: missing 33:15302 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::executeObjectMethod */
/* RECON: missing 33:15314 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:15329 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::~ConsoleClass97 */
/* RECON: missing 33:15359 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::getObjectRangeAsString */
/* RECON: missing 33:15379 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::setArgFromString */
/* RECON: missing 33:15582 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::getObjectRangeAsString */
/* RECON: missing 33:15701 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:15768 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::getObjectRange */
/* RECON: missing 33:15899 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::getObjectRangeAsString */
/* RECON: missing 33:16192 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::~ConsoleClass158 */
/* RECON: missing 33:16258 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::checkObjectRange */
/* RECON: missing 33:16277 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::checkObjectRange */
/* RECON: missing 33:16398 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::executeObjectMethod */
/* RECON: missing 33:16562 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::objectHasRange */
/* RECON: missing 33:16679 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::getReturnValueAsString */
/* RECON: missing 33:16681 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::getReturnValueAsString */
/* RECON: missing 33:16684 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::executeObjectMethod */
/* RECON: missing 33:16764 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::~ConsoleClass70 */
/* RECON: missing 33:16824 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::objectHasRange */
/* RECON: missing 33:16886 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::checkObjectRange */
/* RECON: missing 33:16962 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::getObjectRange */
/* RECON: missing 33:17030 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:17090 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::getObjectRangeAsString */
/* RECON: missing 33:17176 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::getObjectRange */
/* RECON: missing 33:17392 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::setArgFromString */
/* RECON: missing 33:17611 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::getReturnValueAsString */
/* RECON: missing 33:17646 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::checkObjectRange */
/* RECON: missing 33:17747 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::setArgFromString */
/* RECON: missing 33:17958 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::getReturnValueAsString */
/* RECON: missing 33:18189 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::objectHasRange */
/* RECON: missing 33:18218 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::getObjectRange */
/* RECON: missing 33:18263 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::checkObjectRange */
/* RECON: missing 33:18266 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::isObjectActive */
/* RECON: missing 33:18288 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::objectHasRange */
/* RECON: missing 33:18576 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::checkObjectRange */
/* RECON: missing 33:18676 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:18679 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::objectHasRange */
/* RECON: missing 33:18781 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::executeObjectMethod */
/* RECON: missing 33:18823 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::getReturnValueAsString */
/* RECON: missing 33:18937 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::isObjectActive */
/* RECON: missing 33:19049 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::~ConsoleClass107 */
/* RECON: missing 33:19141 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::getObjectRangeAsString */
/* RECON: missing 33:19149 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::getReturnValueAsString */
/* RECON: missing 33:19204 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::objectHasRange */
/* RECON: missing 33:19277 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::~ConsoleClass142 */
/* RECON: missing 33:19378 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::objectHasRange */
/* RECON: missing 33:19386 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::getObjectRangeAsString */
/* RECON: missing 33:19392 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::isObjectActive */
/* RECON: missing 33:19431 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::checkObjectRange */
/* RECON: missing 33:19490 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::getObjectRange */
/* RECON: missing 33:19548 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::executeObjectMethod */
/* RECON: missing 33:19731 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::isObjectActive */
/* RECON: missing 33:19876 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::checkObjectRange */
/* RECON: missing 33:20017 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::~ConsoleClass170 */
/* RECON: missing 33:20021 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:20060 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::getReturnValueAsString */
/* RECON: missing 33:20082 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::getReturnValueAsString */
/* RECON: missing 33:20112 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::getObjectRangeAsString */
/* RECON: missing 33:20312 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::setArgFromString */
/* RECON: missing 33:20411 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::executeObjectMethod */
/* RECON: missing 33:20427 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::~ConsoleClass97 */
/* RECON: missing 33:20443 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::objectHasRange */
/* RECON: missing 33:20467 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::objectHasRange */
/* RECON: missing 33:20585 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::isObjectActive */
/* RECON: missing 33:20736 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::executeObjectMethod */
/* RECON: missing 33:20871 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::checkObjectRange */
/* RECON: missing 33:20894 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:20971 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::isObjectActive */
/* RECON: missing 33:21106 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::checkObjectRange */
/* RECON: missing 33:21132 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::getObjectRangeAsString */
/* RECON: missing 33:21214 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::getReturnValueAsString */
/* RECON: missing 33:21344 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::executeObjectMethod */
/* RECON: missing 33:21364 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::objectHasRange */
/* RECON: missing 33:21503 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::setArgFromString */
/* RECON: missing 33:21686 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::getObjectRange */
/* RECON: missing 33:21710 dice::hfe::world::HudCompModule::release */
/* RECON: missing 33:21967 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::executeObjectMethod */
/* RECON: missing 33:22229 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:22486 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::setArgFromString */
/* RECON: missing 33:22665 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::isObjectActive */
/* RECON: missing 33:22959 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::getObjectRange */
/* RECON: missing 33:22972 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:23093 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::executeObjectMethod */
/* RECON: missing 33:23337 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::getObjectRange */
/* RECON: missing 33:23593 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::~ConsoleClass136 */
/* RECON: missing 33:23801 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::~ConsoleClass68 */
/* RECON: missing 33:23996 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::setArgFromString */
/* RECON: missing 33:24020 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::checkObjectRange */
/* RECON: missing 33:24036 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:24050 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::isObjectActive */
/* RECON: missing 33:24328 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:24459 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::checkObjectRange */
/* RECON: missing 33:24857 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::getReturnValueAsString */
/* RECON: missing 33:25079 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::~ConsoleClass70 */
/* RECON: missing 33:25107 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::objectHasRange */
/* RECON: missing 33:25132 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::getReturnValueAsString */
/* RECON: missing 33:25181 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::getObjectRangeAsString */
/* RECON: missing 33:25312 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::checkObjectRange */
/* RECON: missing 33:25348 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::getObjectRangeAsString */
/* RECON: missing 33:25350 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::executeObjectMethod */
/* RECON: missing 33:25659 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::getObjectRange */
/* RECON: missing 33:25869 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::getObjectRange */
/* RECON: missing 33:25935 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::getObjectRange */
/* RECON: missing 33:25977 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::getObjectRangeAsString */
/* RECON: missing 33:26016 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::executeObjectMethod */
/* RECON: missing 33:26030 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::executeObjectMethod */
/* RECON: missing 33:26144 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:26344 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::~ConsoleClass71 */
/* RECON: missing 33:26444 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::~ConsoleClass112 */
/* RECON: missing 33:26562 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::getObjectRange */
/* RECON: missing 33:26791 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::getReturnValueAsString */
/* RECON: missing 33:26894 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::executeObjectMethod */
/* RECON: missing 33:26975 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::objectHasRange */
/* RECON: missing 33:27057 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::setArgFromString */
/* RECON: missing 33:27107 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::~ConsoleClass84 */
/* RECON: missing 33:27335 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::objectHasRange */
/* RECON: missing 33:27475 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:27658 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::getObjectRange */
/* RECON: missing 33:27710 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::getObjectRange */
/* RECON: missing 33:27757 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::isObjectActive */
/* RECON: missing 33:27829 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::checkObjectRange */
/* RECON: missing 33:27918 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::setArgFromString */
/* RECON: missing 33:27948 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::objectHasRange */
/* RECON: missing 33:28126 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::getObjectRangeAsString */
/* RECON: missing 33:28242 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::objectHasRange */
/* RECON: missing 33:28552 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::objectHasRange */
/* RECON: missing 33:28580 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass81::executeObjectMethod */
/* RECON: missing 33:28709 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::getReturnValueAsString */
/* RECON: missing 33:28899 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::executeObjectMethod */
/* RECON: missing 33:28955 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::getObjectRangeAsString */
/* RECON: missing 33:28991 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::getReturnValueAsString */
/* RECON: missing 33:29019 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:29036 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::getObjectRangeAsString */
/* RECON: missing 33:29501 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::getReturnValueAsString */
/* RECON: missing 33:29900 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::checkObjectRange */
/* RECON: missing 33:29909 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::~ConsoleClass112 */
/* RECON: missing 33:30098 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::~ConsoleClass111 */
/* RECON: missing 33:30142 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:30240 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:30268 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::~ConsoleClass108 */
/* RECON: missing 33:30348 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:30447 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:30607 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::getObjectRange */
/* RECON: missing 33:30639 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::isObjectActive */
/* RECON: missing 33:30714 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::objectHasRange */
/* RECON: missing 33:30725 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::executeObjectMethod */
/* RECON: missing 33:30759 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:30782 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::~ConsoleClass170 */
/* RECON: missing 33:30920 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::isObjectActive */
/* RECON: missing 33:31071 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:31288 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::executeObjectMethod */
/* RECON: missing 33:31346 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::checkObjectRange */
/* RECON: missing 33:31368 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:31400 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::getReturnValueAsString */
/* RECON: missing 33:31439 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::checkObjectRange */
/* RECON: missing 33:31616 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::getReturnValueAsString */
/* RECON: missing 33:31767 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::getObjectRange */
/* RECON: missing 33:32086 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::checkObjectRange */
/* RECON: missing 33:32131 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::isObjectActive */
/* RECON: missing 33:32167 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::executeObjectMethod */
/* RECON: missing 33:32169 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::setArgFromString */
/* RECON: missing 33:32173 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::isObjectActive */
/* RECON: missing 33:32311 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::~ConsoleClass106 */
/* RECON: missing 33:32331 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::setArgFromString */
/* RECON: missing 33:32349 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::getObjectRangeAsString */
/* RECON: missing 33:32709 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::isObjectActive */
/* RECON: missing 33:32735 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::setArgFromString */
/* RECON: missing 33:32910 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::executeObjectMethod */
/* RECON: missing 33:33035 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::setArgFromString */
/* RECON: missing 33:33422 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:33496 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::~ConsoleClass161 */
/* RECON: missing 33:33537 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::setArgFromString */
/* RECON: missing 33:33664 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::setArgFromString */
/* RECON: missing 33:33743 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::objectHasRange */
/* RECON: missing 33:33903 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::~ConsoleClass156 */
/* RECON: missing 33:33986 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::executeObjectMethod */
/* RECON: missing 33:34029 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::checkObjectRange */
/* RECON: missing 33:34048 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::getObjectRangeAsString */
/* RECON: missing 33:34075 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:34095 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::setArgFromString */
/* RECON: missing 33:34153 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::~ConsoleClass114 */
/* RECON: missing 33:34180 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::checkObjectRange */
/* RECON: missing 33:34305 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:34545 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::objectHasRange */
/* RECON: missing 33:34631 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::objectHasRange */
/* RECON: missing 33:34750 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::checkObjectRange */
/* RECON: missing 33:34759 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:34966 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:35006 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::setArgFromString */
/* RECON: missing 33:35016 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::executeObjectMethod */
/* RECON: missing 33:35165 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::isObjectActive */
/* RECON: missing 33:35449 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::~ConsoleClass110 */
/* RECON: missing 33:35473 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::isObjectActive */
/* RECON: missing 33:35518 dice::hfe::world::HudCompModule::getRef */
/* RECON: missing 33:35539 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::getObjectRange */
/* RECON: missing 33:35617 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::getReturnValueAsString */
/* RECON: missing 33:35632 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::objectHasRange */
/* RECON: missing 33:35695 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::objectHasRange */
/* RECON: missing 33:35827 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::getObjectRange */
/* RECON: missing 33:35871 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::getObjectRange */
/* RECON: missing 33:35892 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::getObjectRangeAsString */
/* RECON: missing 33:35909 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::~ConsoleClass142 */
/* RECON: missing 33:35988 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::getObjectRange */
/* RECON: missing 33:36058 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::objectHasRange */
/* RECON: missing 33:36106 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::~ConsoleClass107 */
/* RECON: missing 33:36182 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::getObjectRange */
/* RECON: missing 33:36223 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::getObjectRange */
/* RECON: missing 33:36639 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::getReturnValueAsString */
/* RECON: missing 33:36649 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::~ConsoleClass88 */
/* RECON: missing 33:36684 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::executeObjectMethod */
/* RECON: missing 33:36797 dice::hfe::world::HudCompModule::addRef */
/* RECON: missing 33:36965 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::getObjectRange */
/* RECON: missing 33:37031 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::setArgFromString */
/* RECON: missing 33:37307 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:37319 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:37356 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::getObjectRangeAsString */
/* RECON: missing 33:37358 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:37672 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::checkObjectRange */
/* RECON: missing 33:37735 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::~ConsoleClass113 */
/* RECON: missing 33:37870 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:37924 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::~ConsoleClass106 */
/* RECON: missing 33:37974 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::objectHasRange */
/* RECON: missing 33:38057 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::getReturnValueAsString */
/* RECON: missing 33:38140 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::getReturnValueAsString */
/* RECON: missing 33:38142 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::objectHasRange */
/* RECON: missing 33:38223 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::setArgFromString */
/* RECON: missing 33:38269 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::getReturnValueAsString */
/* RECON: missing 33:38316 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::checkObjectRange */
/* RECON: missing 33:38371 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::objectHasRange */
/* RECON: missing 33:38389 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::isObjectActive */
/* RECON: missing 33:38562 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::getReturnValueAsString */
/* RECON: missing 33:38694 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::executeObjectMethod */
/* RECON: missing 33:38936 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::checkObjectRange */
/* RECON: missing 33:39186 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::getReturnValueAsString */
/* RECON: missing 33:39208 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::isObjectActive */
/* RECON: missing 33:39448 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::getObjectRangeAsString */
/* RECON: missing 33:39459 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::isObjectActive */
/* RECON: missing 33:39567 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:39676 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::getObjectRange */
/* RECON: missing 33:39923 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::~ConsoleClass113 */
/* RECON: missing 33:39999 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::objectHasRange */
/* RECON: missing 33:40026 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::getObjectRange */
/* RECON: missing 33:40144 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::getObjectRangeAsString */
/* RECON: missing 33:40157 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::setArgFromString */
/* RECON: missing 33:40158 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::~ConsoleClass82 */
/* RECON: missing 33:40180 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::getObjectRangeAsString */
/* RECON: missing 33:40291 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::getObjectRangeAsString */
/* RECON: missing 33:40301 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::objectHasRange */
/* RECON: missing 33:40575 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::checkObjectRange */
/* RECON: missing 33:40729 dice::hfe::world::HudCompModule::queryInterface */
/* RECON: missing 33:40769 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::~ConsoleClass85 */
/* RECON: missing 33:40846 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::getObjectRange */
/* RECON: missing 33:40876 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::getReturnValueAsString */
/* RECON: missing 33:40883 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::executeObjectMethod */
/* RECON: missing 33:41040 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::setArgFromString */
/* RECON: missing 33:41434 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::getObjectRange */
/* RECON: missing 33:41461 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::getObjectRange */
/* RECON: missing 33:41600 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::executeObjectMethod */
/* RECON: missing 33:41651 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::checkObjectRange */
/* RECON: missing 33:41752 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::getObjectRangeAsString */
/* RECON: missing 33:41848 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::getObjectRangeAsString */
/* RECON: missing 33:41890 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::checkObjectRange */
/* RECON: missing 33:42286 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::getObjectRangeAsString */
/* RECON: missing 33:42291 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::getReturnValueAsString */
/* RECON: missing 33:42311 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::objectHasRange */
/* RECON: missing 33:42475 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:42551 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::isObjectActive */
/* RECON: missing 33:42611 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::getObjectRangeAsString */
/* RECON: missing 33:42917 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::~ConsoleClass156 */
/* RECON: missing 33:42931 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::~ConsoleClass161 */
/* RECON: missing 33:43267 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::setArgFromString */
/* RECON: missing 33:43342 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::isObjectActive */
/* RECON: missing 33:43372 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::executeObjectMethod */
/* RECON: missing 33:43517 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::isObjectActive */
/* RECON: missing 33:43519 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::getReturnValueAsString */
/* RECON: missing 33:43691 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::setArgFromString */
/* RECON: missing 33:43790 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::setArgFromString */
/* RECON: missing 33:44015 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::getReturnValueAsString */
/* RECON: missing 33:44160 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::objectHasRange */
/* RECON: missing 33:44423 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::objectHasRange */
/* RECON: missing 33:44710 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::getObjectRangeAsString */
/* RECON: missing 33:44716 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::executeObjectMethod */
/* RECON: missing 33:44776 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::setArgFromString */
/* RECON: missing 33:44805 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::getObjectRange */
/* RECON: missing 33:44837 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::getObjectRange */
/* RECON: missing 33:44913 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::~ConsoleClass159 */
/* RECON: missing 33:45047 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::getReturnValueAsString */
/* RECON: missing 33:45120 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::checkObjectRange */
/* RECON: missing 33:45271 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::checkObjectRange */
/* RECON: missing 33:45384 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::getObjectRangeAsString */
/* RECON: missing 33:45496 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::executeObjectMethod */
/* RECON: missing 33:45526 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:45771 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::getObjectRange */
/* RECON: missing 33:45791 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::checkObjectRange */
/* RECON: missing 33:45811 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::checkObjectRange */
/* RECON: missing 33:45847 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::setArgFromString */
/* RECON: missing 33:45863 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::~ConsoleClass154 */
/* RECON: missing 33:45891 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::getReturnValueAsString */
/* RECON: missing 33:45975 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::objectHasRange */
/* RECON: missing 33:46056 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::isObjectActive */
/* RECON: missing 33:46105 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::~ConsoleClass88 */
/* RECON: missing 33:46254 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::~ConsoleClass110 */
/* RECON: missing 33:46391 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::getReturnValueAsString */
/* RECON: missing 33:46504 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::executeObjectMethod */
/* RECON: missing 33:46512 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::~ConsoleClass128 */
/* RECON: missing 33:46623 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::setArgFromString */
/* RECON: missing 33:46755 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::isObjectActive */
/* RECON: missing 33:46758 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::getObjectRange */
/* RECON: missing 33:46838 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::setArgFromString */
/* RECON: missing 33:46855 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::setArgFromString */
/* RECON: missing 33:46906 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::isObjectActive */
/* RECON: missing 33:46920 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::~ConsoleClass159 */
/* RECON: missing 33:47148 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::objectHasRange */
/* RECON: missing 33:47394 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::~ConsoleClass155 */
/* RECON: missing 33:47398 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::executeObjectMethod */
/* RECON: missing 33:47424 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:47470 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::getReturnValueAsString */
/* RECON: missing 33:47476 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::getReturnValueAsString */
/* RECON: missing 33:47796 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::checkObjectRange */
/* RECON: missing 33:47934 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::checkObjectRange */
/* RECON: missing 33:47958 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::getObjectRangeAsString */
/* RECON: missing 33:48033 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::checkObjectRange */
/* RECON: missing 33:48101 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::isObjectActive */
/* RECON: missing 33:48218 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass170::isObjectActive */
/* RECON: missing 33:48239 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::executeObjectMethod */
/* RECON: missing 33:48245 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::isObjectActive */
/* RECON: missing 33:48286 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::checkObjectRange */
/* RECON: missing 33:48456 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::isObjectActive */
/* RECON: missing 33:48486 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::getObjectRange */
/* RECON: missing 33:48492 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::setArgFromString */
/* RECON: missing 33:48506 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass161::executeObjectMethod */
/* RECON: missing 33:48594 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::checkObjectRange */
/* RECON: missing 33:48795 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::objectHasRange */
/* RECON: missing 33:48849 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::objectHasRange */
/* RECON: missing 33:48905 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::getObjectRangeAsString */
/* RECON: missing 33:49025 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::checkObjectRange */
/* RECON: missing 33:49145 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::~ConsoleClass154 */
/* RECON: missing 33:49161 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::isObjectActive */
/* RECON: missing 33:49562 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::isObjectActive */
/* RECON: missing 33:49668 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:49878 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass97::executeObjectMethod */
/* RECON: missing 33:50376 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::getObjectRangeAsString */
/* RECON: missing 33:50422 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:50521 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass153::setArgFromString */
/* RECON: missing 33:50550 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::isObjectActive */
/* RECON: missing 33:50556 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::~ConsoleClass158 */
/* RECON: missing 33:50589 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::getReturnValueAsString */
/* RECON: missing 33:50601 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::getObjectRangeAsString */
/* RECON: missing 33:50622 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass159::getReturnValueAsString */
/* RECON: missing 33:50724 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::~ConsoleClass67 */
/* RECON: missing 33:50771 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::objectHasRange */
/* RECON: missing 33:50806 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::objectHasRange */
/* RECON: missing 33:50928 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::~ConsoleClass85 */
/* RECON: missing 33:50937 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::executeObjectMethod */
/* RECON: missing 33:51247 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::objectHasRange */
/* RECON: missing 33:51271 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::getObjectRangeAsString */
/* RECON: missing 33:51298 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::checkObjectRange */
/* RECON: missing 33:51409 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::getReturnValueAsString */
/* RECON: missing 33:51456 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:51484 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::objectHasRange */
/* RECON: missing 33:51599 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::objectHasRange */
/* RECON: missing 33:51612 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::getReturnValueAsString */
/* RECON: missing 33:52067 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::getObjectRange */
/* RECON: missing 33:52099 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:52147 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::setArgFromString */
/* RECON: missing 33:52369 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::getReturnValueAsString */
/* RECON: missing 33:52446 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::checkObjectRange */
/* RECON: missing 33:52593 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::~ConsoleClass67 */
/* RECON: missing 33:52651 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::executeObjectMethod */
/* RECON: missing 33:52792 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::checkObjectRange */
/* RECON: missing 33:52874 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::getObjectRange */
/* RECON: missing 33:52934 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::getObjectRangeAsString */
/* RECON: missing 33:52989 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::executeObjectMethod */
/* RECON: missing 33:52990 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::setArgFromString */
/* RECON: missing 33:52998 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::getReturnValueAsString */
/* RECON: missing 33:53003 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:53060 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::getReturnValueAsString */
/* RECON: missing 33:53099 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::getReturnValueAsString */
/* RECON: missing 33:53293 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::executeObjectMethod */
/* RECON: missing 33:53387 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::getObjectRangeAsString */
/* RECON: missing 33:53467 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::getObjectRangeAsString */
/* RECON: missing 33:53555 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::isObjectActive */
/* RECON: missing 33:53689 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::executeObjectMethod */
/* RECON: missing 33:53727 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:53874 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::objectHasRange */
/* RECON: missing 33:53895 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:53949 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::isObjectActive */
/* RECON: missing 33:54193 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::checkObjectRange */
/* RECON: missing 33:54304 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::checkObjectRange */
/* RECON: missing 33:54377 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::checkObjectRange */
/* RECON: missing 33:54573 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::setArgFromString */
/* RECON: missing 33:54737 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::getReturnValueAsString */
/* RECON: missing 33:54796 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::getObjectRange */
/* RECON: missing 33:54820 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::executeObjectMethod */
/* RECON: missing 33:54842 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::isObjectActive */
/* RECON: missing 33:55053 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:55098 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::getObjectRangeAsString */
/* RECON: missing 33:55103 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::getObjectRangeAsString */
/* RECON: missing 33:55151 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::objectHasRange */
/* RECON: missing 33:55211 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::getObjectRangeAsString */
/* RECON: missing 33:55486 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::objectHasRange */
/* RECON: missing 33:55585 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::checkObjectRange */
/* RECON: missing 33:55634 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass96::setArgFromString */
/* RECON: missing 33:55663 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::objectHasRange */
/* RECON: missing 33:55694 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::getReturnValueAsString */
/* RECON: missing 33:55741 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::checkObjectRange */
/* RECON: missing 33:55781 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::getReturnValueAsString */
/* RECON: missing 33:55813 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::setArgFromString */
/* RECON: missing 33:55865 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::getObjectRange */
/* RECON: missing 33:56000 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::getObjectRange */
/* RECON: missing 33:56233 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::getObjectRangeAsString */
/* RECON: missing 33:56280 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::setArgFromString */
/* RECON: missing 33:56639 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::getObjectRange */
/* RECON: missing 33:56673 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::objectHasRange */
/* RECON: missing 33:56713 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::checkObjectRange */
/* RECON: missing 33:56719 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::isObjectActive */
/* RECON: missing 33:56958 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass150::executeObjectMethod */
/* RECON: missing 33:57045 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::objectHasRange */
/* RECON: missing 33:57234 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::~ConsoleClass128 */
/* RECON: missing 33:57353 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:57755 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:57768 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:57769 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::setArgFromString */
/* RECON: missing 33:57799 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::setArgFromString */
/* RECON: missing 33:57833 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::~ConsoleClass167 */
/* RECON: missing 33:57940 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass143::isObjectActive */
/* RECON: missing 33:58115 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::~ConsoleClass155 */
/* RECON: missing 33:58157 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::executeObjectMethod */
/* RECON: missing 33:58168 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::getObjectRangeAsString */
/* RECON: missing 33:58200 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::isObjectActive */
/* RECON: missing 33:58245 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::getObjectRangeAsString */
/* RECON: missing 33:58345 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::executeObjectMethod */
/* RECON: missing 33:58400 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::isObjectActive */
/* RECON: missing 33:58431 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::isObjectActive */
/* RECON: missing 33:58560 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::getReturnValueAsString */
/* RECON: missing 33:58632 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::executeObjectMethod */
/* RECON: missing 33:58645 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:58745 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::getObjectRange */
/* RECON: missing 33:58780 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::~ConsoleClass68 */
/* RECON: missing 33:58822 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:59256 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::getReturnValueAsString */
/* RECON: missing 33:59448 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::getObjectRange */
/* RECON: missing 33:59498 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::checkObjectRange */
/* RECON: missing 33:59562 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::checkObjectRange */
/* RECON: missing 33:59716 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::setArgFromString */
/* RECON: missing 33:59779 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::getReturnValueAsString */
/* RECON: missing 33:59827 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::getReturnValueAsString */
/* RECON: missing 33:59852 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::setArgFromString */
/* RECON: missing 33:59871 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::getObjectRange */
/* RECON: missing 33:60421 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::getObjectRangeAsString */
/* RECON: missing 33:60438 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::objectHasRange */
/* RECON: missing 33:60531 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::getObjectRangeAsString */
/* RECON: missing 33:60640 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::getObjectRangeAsString */
/* RECON: missing 33:60667 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::executeObjectMethod */
/* RECON: missing 33:60816 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:60834 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::executeObjectMethod */
/* RECON: missing 33:60852 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass154::checkObjectRange */
/* RECON: missing 33:60942 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::~ConsoleClass147 */
/* RECON: missing 33:60953 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::~ConsoleClass109 */
/* RECON: missing 33:61014 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:61049 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::~ConsoleClass144 */
/* RECON: missing 33:61174 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::getReturnValueAsString */
/* RECON: missing 33:61181 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::getReturnValueAsString */
/* RECON: missing 33:61223 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass113::getReturnValueAsString */
/* RECON: missing 33:61277 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass136::setArgFromString */
/* RECON: missing 33:61382 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::getObjectRange */
/* RECON: missing 33:61440 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::getReturnValueAsString */
/* RECON: missing 33:61527 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:61612 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::objectHasRange */
/* RECON: missing 33:61718 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::isObjectActive */
/* RECON: missing 33:61721 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::objectHasRange */
/* RECON: missing 33:61882 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::getObjectRangeAsString */
/* RECON: missing 33:61956 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::setArgFromString */
/* RECON: missing 33:62011 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::executeObjectMethod */
/* RECON: missing 33:62043 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::setArgFromString */
/* RECON: missing 33:62163 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::isObjectActive */
/* RECON: missing 33:62275 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass165::isObjectActive */
/* RECON: missing 33:62303 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::isObjectActive */
/* RECON: missing 33:62357 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:62384 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass133::getReturnValueAsString */
/* RECON: missing 33:62480 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:62810 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass92::setArgFromString */
/* RECON: missing 33:62815 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::isObjectActive */
/* RECON: missing 33:63020 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass167::~ConsoleClass167 */
/* RECON: missing 33:63055 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass89::getObjectRangeAsString */
/* RECON: missing 33:63118 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::objectHasRange */
/* RECON: missing 33:63198 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::checkObjectRange */
/* RECON: missing 33:63218 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::getObjectRangeAsString */
/* RECON: missing 33:63326 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::objectHasRange */
/* RECON: missing 33:63415 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass82::~ConsoleClass82 */
/* RECON: missing 33:63534 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass155::checkObjectRange */
/* RECON: missing 33:63708 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::getReturnValueAsString */
/* RECON: missing 33:63931 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass72::getObjectRange */
/* RECON: missing 33:63944 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass70::isObjectActive */
/* RECON: missing 33:63957 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass69::isObjectActive */
/* RECON: missing 33:64007 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass114::getObjectRangeAsString */
/* RECON: missing 33:64344 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::executeObjectMethod */
/* RECON: missing 33:64346 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass128::isObjectActive */
/* RECON: missing 33:64443 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass142::setArgFromString */
/* RECON: missing 33:64525 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass71::~ConsoleClass71 */
/* RECON: missing 33:64565 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass67::setArgFromString */
/* RECON: missing 33:64614 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass151::isObjectActive */
/* RECON: missing 33:64742 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass156::setArgFromString */
/* RECON: missing 33:64804 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass88::getObjectRange */
/* RECON: missing 33:64811 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::objectHasRange */
/* RECON: missing 33:64815 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass108::~ConsoleClass108 */
/* RECON: missing 33:64860 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass106::executeObjectMethod */
/* RECON: missing 33:64870 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass85::isObjectActive */
/* RECON: missing 33:64953 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:64985 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass111::~ConsoleClass111 */
/* RECON: missing 33:65097 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:65200 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass84::~ConsoleClass84 */
/* RECON: missing 33:65455 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass137::getObjectRange */
/* RECON: missing 33:65520 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass112::checkObjectRange */
/* RECON: missing 33:65767 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::getObjectRange */
/* RECON: missing 33:65885 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass144::executeObjectMethod */
/* RECON: missing 33:66056 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::setArgFromString */
/* RECON: missing 33:66058 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::~ConsoleClass147 */
/* RECON: missing 33:66406 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass68::getObjectRange */
/* RECON: missing 33:66539 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass109::getObjectRange */
/* RECON: missing 33:66705 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass152::getObjectRange */
/* RECON: missing 33:66848 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass110::objectHasRange */
/* RECON: missing 33:66917 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass129::getObjectRangeAsString */
/* RECON: missing 33:66929 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass166::getObjectRangeAsString */
/* RECON: missing 33:67006 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::getReturnValueAsString */
/* RECON: missing 33:67189 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass160::executeObjectMethod */
/* RECON: missing 33:67256 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass147::checkObjectRange */
/* RECON: missing 33:67372 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass130::setArgFromString */
/* RECON: missing 33:67567 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::getReturnValueAsString */
/* RECON: missing 33:67800 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass158::getObjectRange */
/* RECON: missing 33:68219 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass104::setArgFromString */
/* RECON: missing 33:68361 dice::hfe::world::_GLOBAL__N_Game_Objects_HudComp_ModuleHudComp.cpp3Q93ab::ConsoleClass107::isObjectActive */

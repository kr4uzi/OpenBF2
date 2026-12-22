#line 1 "AI/AIInterface/BFKnowledge/KitTemplate.h"
 
 
#ifndef AI_AIINTERFACE_BFKNOWLEDGE_KITTEMPLATE_H
#define AI_AIINTERFACE_BFKNOWLEDGE_KITTEMPLATE_H

#include "AIAdapterTypes.h"

namespace dice { namespace hfe { namespace ai {

class IKitTemplate
{
public:
    IKitTemplate();

     
     
    virtual void setStrategicStrength(int index, int strength) = 0;
    virtual const int* getStrategicStrengths() const = 0;
    virtual int getStrategicStrength(int index) const = 0;
    virtual void setBattleStrength(int index, int strength) = 0;
    virtual const int* getBattleStrengths() const = 0;
    virtual int getBattleStrength(int index) const = 0;
    virtual KitType getType() const = 0;
    virtual ~IKitTemplate();

     
     
};

class KitTemplate : public IKitTemplate
{
public:
    explicit KitTemplate(KitType type);
    virtual ~KitTemplate();

    virtual void setStrategicStrength(int index, int strength);
    virtual const int* getStrategicStrengths() const;
    virtual int getStrategicStrength(int index) const;
    virtual void setBattleStrength(int index, int strength);
    virtual const int* getBattleStrengths() const;
    virtual int getBattleStrength(int index) const;
    virtual KitType getType() const;

     
     
    void initFromObject(IAIObject* object);

private:
     
      int* m_strategicStrengths;  
      int* m_battleStrengths;     
      KitType m_type;
      bool m_initialized;
};






} } }
#endif

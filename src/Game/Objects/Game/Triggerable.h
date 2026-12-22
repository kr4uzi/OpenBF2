#line 1 "Game/Objects/Game/Triggerable.h"
 
 
 
 
#ifndef GAME_OBJECTS_GAME_TRIGGERABLE_H
#define GAME_OBJECTS_GAME_TRIGGERABLE_H

#include "../Base/Bundle.h"
#include "../../../Sound/ISoundNode.h"
#include <string>
#include <vector>

namespace dice { namespace hfe {
class ISound;
class TriggerableTargetNetworkable;
namespace ai { class BAPConTriggerableActive; class BBPTriggerable; }
namespace world {
class TriggerableTemplate;
class TriggerableTargetTemplate;
class TriggerableManager;

class Triggerable : public Bundle, public ISoundNode
{
public:
    explicit Triggerable(const TriggerableTemplate*);
    virtual ~Triggerable();
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual void init();
    virtual void destroy(bool);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual const Mat4& getTransform();              
    virtual const Vec3* getVelocity();          
    virtual int getTargetMovementType();             

    int getTriggerId() const;
    int getTypes() const;
    float getRadius() const;
    bool checkTriggerableArea();                     
    bool isOccupied();                               
    bool isInArea(const Vec3&);                       
    void updateOnTime(float);
    bool handleTrigger(float);                       
    void resetTriggerTargets();                      
    void refresh();                                  
    bool allTargetsStopped();
    void playActivateSound();
    void playDeActivateSound();

private:
    friend class TriggerableManager;  
    friend class TriggerableTarget;
     
    friend class ai::BAPConTriggerableActive;
     
    friend class ai::BBPTriggerable;
    volatile int m_refCount;                                  
    const TriggerableTemplate* m_template;            
    int m_id;                                        
    float m_float14C;                                
    unsigned int m_unresolved150[2];                  
     
     
    std::vector<IObject*> m_objectsInArea;             
    ISound* m_startupSound;                           
    ISound* m_finishedSound;                          
    bool m_bool16C;                                  
};

class TriggerableTarget : public Bundle, public ISoundNode
{
public:
    explicit TriggerableTarget(const TriggerableTargetTemplate*);
    virtual ~TriggerableTarget();
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual void init();
    virtual void destroy(bool);
    virtual void setName(const std::string&);
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual void initNetworkableComp();
    virtual const Mat4& getTransform();              
    virtual const Vec3* getVelocity();          
    std::string getName();  
    void refresh();
    void handleUpdate(IObject*, Triggerable*, float);  
    void activate();
    void deactivate();
    Vec3 getFinishPoint();                            
    void setPos(Vec3);
    void setRot(Vec3);

private:
    friend class Triggerable;
    friend class dice::hfe::TriggerableTargetNetworkable;
    int m_refCount;                                  
    const TriggerableTargetTemplate* m_template;      
    std::string m_name;                              
    int m_state;                                     
    int m_reverse;                                   
    int m_cyclesRemaining;                           
    float m_delay;                                   
    Vec3 m_vector15C;                                
    float m_float168;                                
    Vec3 m_current;                                  
    Vec3 m_finish;                                   
    Vec3 m_startPoint;                               
    Vec3 m_endPoint;                                 
    Vec3 m_direction;                                
    Vec3 m_savedPosition;                            
    Vec3 m_savedSecondaryPosition;                   
    Vec3 m_savedRotation;                            
    Vec3 m_savedSecondaryRotation;                   
    ISound* m_startupSound;                           
    ISound* m_movingSound;                            
    ISound* m_finishedSound;                          
    bool m_initialized;                              
};
} } }
#endif

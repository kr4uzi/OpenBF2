#line 1 "IO/Input/ControlMap.h"
 
 
 
 

#ifndef IO_INPUT_CONTROLMAP_H            
#define IO_INPUT_CONTROLMAP_H

#include <map>
#include <string>
#include <vector>
#include <iosfwd>

#include "Input.h"
#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
class ControlSettings;    
namespace io {

 
 
struct AxisMapping {
    AxisMapping();                                   
    void reset();                                    
    AxisMapping& operator=(const AxisMapping&);      
     
    int           device;          
    int           type;            
                                   
    int           axisOptions;     
    int           axis;            
    int           positiveButton;  
    int           negativeButton;  
    int           positiveKey;     
    int           negativeKey;     
                                   
    int           pov;             
    unsigned char flag24;          
    int           field28;         
    int           field2C;         
    int           field30;         
    int           field34;         
    int           field38;         
    int           field3C;         
    float         value;           
                                   
    double        value48;         
    unsigned char invert;          
};
struct TriggerMapping {
    TriggerMapping();                                
    void reset();                                    
    TriggerMapping& operator=(const TriggerMapping&);  
    int           device;          
    int           type;            
    int           button;          
    int           key;             
    int           axisOptions;     
                                   
    int           axis;            
                                   
    unsigned char doubleTapLatched;  
                                   
    double        timer;           
                                   
                                   
    float         threshold;       
                                   
                                   
                                   
};
struct AxisRemap {                 
    AxisRemap& operator=(const AxisRemap&);           
    AxisMapping primary;           
    AxisMapping alternate;         
    unsigned char isAnalogue;      
    float       value;             
};
struct TriggerRemap {              
    TriggerRemap& operator=(const TriggerRemap&);     
    TriggerMapping primary;        
    TriggerMapping alternate;      
    unsigned char  state;          
    unsigned char  selector;       
};

 
 
 
 
class ControlMap : public IControlMap
{
public:
    ControlMap();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;        

     
    virtual void  setName(const std::string& name);              
    virtual const std::string& getName() const;                  
    virtual int   getID() const;                                 
    virtual void  setID(int id);                                 
    virtual bool  axisExists(int axisId) const;                  
    virtual bool  triggerExists(int triggerId) const;            

     
     
    virtual bool  addAxisMapping(int axisId, int secondaryId, InputDeviceFlags device,
                                 InputDeviceAxes axis, bool invert, bool alternate);  
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceAxes axis, bool invert, bool alternate);  
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceButtons positive,
                                 InputDeviceButtons negative, bool alternate);        
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceKeys positive,
                                 InputDeviceKeys negative, bool alternate);           
    virtual bool  addAxisMapping(int axisId, int secondaryId, InputDeviceFlags device,
                                 InputDevicePOVs pov, bool a, bool b, bool c);        
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceButtons button, InputDeviceFlags device2,
                                 InputDeviceKeys key, bool alternate);                
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceKeys key, InputDeviceFlags device2,
                                 InputDeviceButtons button, bool alternate);          

    virtual bool  addTriggerMapping(int triggerId, InputDeviceFlags device,
                                    InputDeviceButtons button, float threshold,
                                    bool alternate);                                  
    virtual bool  addTriggerMapping(int triggerId, InputDeviceFlags device,
                                    InputDeviceKeys key, float threshold,
                                    bool alternate);                                  
    virtual bool  addTriggerMapping(int triggerId, int secondaryId, InputDeviceFlags device,
                                    InputDeviceAxes axis, bool alternate,
                                    float f, float g);                                

    virtual void  removeMapping(unsigned int id);
    virtual void  reset();
    virtual void  reset(int id, bool positive, bool negative, bool alternate);  

    virtual void  setButtonRiseTime(float t);                    
    virtual void  setButtonFallTime(float t);                    
    virtual void  setDoubleTapTime(float t);                     

    virtual float getAxisValue(int axisId) const;                
    virtual bool  isAxisValueAnalogue(int axisId) const;         
    virtual int   getTriggerState(int triggerId) const;          
    virtual float getTriggerSampleLatency(int triggerId) const;

    virtual bool  validate();                                    
    virtual void  update(float deltaTime);

    virtual void  setInvertMouse(bool invert);                   
    virtual bool  getInvertMouse();                              
    virtual void  setMouseSensitivity(float s);                  
    virtual float getMouseSensitivity();                         
    virtual void  setKeyboardSensitivity(float s);               
    virtual float getKeyboardSensitivity();                      
    virtual void  setAxisScale(InputDeviceAxes axis, float scale);    
    virtual float getAxisScale(InputDeviceAxes axis) const;           
    virtual void  setYawFactor(float f);                         
    virtual void  setPitchFactor(float f);                       
    virtual float getYawFactor();                                
    virtual float getPitchFactor();                              

    virtual void  save(std::ostream& out, bool b);
    virtual void  dump(bool b);
    virtual bool  findDuplicate(InputDeviceFlags& device, InputDeviceAxes& axis,
                                InputDeviceButtons& button, InputDeviceKeys& key,
                                DuplicateKeyVector& out);
    virtual bool  getInputMappedToMouseButton(bool b, PlayerInputMap& out);

     
    virtual ~ControlMap();

     
    ControlMap& operator=(const ControlMap& other);

     
     
    static IBase* create(unsigned int iid, IBase* outer);

private:
    friend struct ControlMapFixture;
     
    friend class ::dice::hfe::ControlSettings;

     
    bool  addAxisMapping(AxisToAxisOptions options, int axisId, InputDeviceFlags device,
                         InputDeviceAxes axis, bool invert, bool alternate);
    bool  addAxisMapping(int axisId, InputDeviceFlags device, InputDevicePOVs pov,
                         bool a, bool b, bool alternate);
     
    bool  _addAxisMapping(int axisId, InputDeviceFlags device, InputDeviceButtons button,
                          InputDeviceFlags device2, InputDeviceKeys key,
                          bool alternate, bool swapped);
    bool  addTriggerMapping(AxisToAxisOptions options, int triggerId, InputDeviceFlags device,
                            InputDeviceAxes axis, bool alternate, float f);

    float resolveAxisMapping(AxisMapping& mapping, float deltaTime);
    bool  resolveTriggerMapping(TriggerMapping& mapping, float deltaTime);
    float axisToAxis(IAdvancedInputDevice* device, AxisMapping& mapping);
    float buttonsToAxis(IInputDevice* device, AxisMapping& mapping, float deltaTime);
    float povToAxis(IPOVInputDevice* device, AxisMapping& mapping, float deltaTime);
    bool  axisToTrigger(IAdvancedInputDevice* device, TriggerMapping& mapping);
    bool  buttonsToTrigger(IInputDevice* device, TriggerMapping& mapping, float deltaTime);

      volatile int         m_refCount;
      std::string m_name;
      int         m_id;                     
      std::map<int, AxisRemap*>    m_axisMappings;
      std::map<int, TriggerRemap*> m_triggerMappings;
      float       m_buttonRiseTime;
      float       m_buttonFallTime;
      float       m_doubleTapTime;
      bool        m_invertMouse;
      float       m_mouseSensitivity;
      float       m_keyboardSensitivity;
      float       m_axisScale[IDA_COUNT];   
      float       m_yawFactor;
      float       m_pitchFactor;
      std::vector<TriggerMapping*> m_unassignedTriggerMappings;    
};

}  
}  
}  

#endif  

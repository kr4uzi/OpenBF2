/* RECON: partial */ #line 1 "IO/Input/Input.h"
 
 
 
 

#ifndef IO_INPUT_H               
#define IO_INPUT_H

#include <string>
#include <vector>
#include <iosfwd>

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

class IInputDevice;
class IControlMap;
class IInputFilter;                  
                                     
class GameInput;
class PlayerInput;

 

 

#ifndef ENUMDEF_InputDeviceFlags
#define ENUMDEF_InputDeviceFlags
enum InputDeviceFlags
{
    IDFNone             = 0,
    IDFMouse            = 1,
    IDFKeyboard         = 2,
    IDFGameController_0 = 4,         
    IDFGameController_1 = 8,         
    IDFGameController_2 = 16,
    IDFGameController_3 = 32,
    IDFGameController_4 = 64,
    IDFGameController_5 = 128,
    IDFGameController_6 = 256,
    IDFGameController_7 = 512,
    IDFFalcon           = 1024,
    IDFAll              = -1         
};
#endif


 

#ifndef ENUMDEF_InputDeviceTypes
#define ENUMDEF_InputDeviceTypes
enum InputDeviceTypes { IDTUndefined = 0, IDTMouse = 1, IDTGameController = 2,
                        IDTKeyboard = 3, IDTFalcon = 4 };
#endif
  

 

#ifndef ENUMDEF_AxisToAxisOptions
#define ENUMDEF_AxisToAxisOptions
enum AxisToAxisOptions { ATAWholeAxis = 0, ATAPositiveHalf = 1, ATANegativeHalf = 2 };
#endif

 

#ifndef ENUMDEF_InputDeviceMode
#define ENUMDEF_InputDeviceMode
enum InputDeviceMode { IDM_EXCLUSIVE = 0, IDM_NONEXCLUSIVE = 1 };
#endif


 

#ifndef ENUMDEF_InputDeviceAxes
#define ENUMDEF_InputDeviceAxes
enum InputDeviceAxes
{
    IDAxis_0 = 0,  IDAxis_1 = 1,  IDAxis_2 = 2,  IDAxis_3 = 3,
    IDAxis_4 = 4,  IDAxis_5 = 5,  IDAxis_6 = 6,  IDAxis_7 = 7,
    IDAxis_8 = 8,  IDAxis_9 = 9,  IDAxis_10 = 10, IDAxis_11 = 11,
    IDAxis_12 = 12, IDAxis_13 = 13, IDAxis_14 = 14,
    IDAxis_None = 15
};
#endif


 
const int IDA_COUNT = 4;

 

#ifndef ENUMDEF_InputDeviceButtons
#define ENUMDEF_InputDeviceButtons
enum InputDeviceButtons
{
    IDButton_0  = 1u <<  0, IDButton_1  = 1u <<  1, IDButton_2  = 1u <<  2, IDButton_3  = 1u <<  3,
    IDButton_4  = 1u <<  4, IDButton_5  = 1u <<  5, IDButton_6  = 1u <<  6, IDButton_7  = 1u <<  7,
    IDButton_8  = 1u <<  8, IDButton_9  = 1u <<  9, IDButton_10 = 1u << 10, IDButton_11 = 1u << 11,
    IDButton_12 = 1u << 12, IDButton_13 = 1u << 13, IDButton_14 = 1u << 14, IDButton_15 = 1u << 15,
    IDButton_16 = 1u << 16, IDButton_17 = 1u << 17, IDButton_18 = 1u << 18, IDButton_19 = 1u << 19,
    IDButton_20 = 1u << 20, IDButton_21 = 1u << 21, IDButton_22 = 1u << 22, IDButton_23 = 1u << 23,
    IDButton_24 = 1u << 24, IDButton_25 = 1u << 25, IDButton_26 = 1u << 26, IDButton_27 = 1u << 27,
    IDButton_28 = 1u << 28, IDButton_29 = 1u << 29, IDButton_30 = 1u << 30,
    IDButton_31 = static_cast<int>(1u << 31)
};
#endif


 

#ifndef ENUMDEF_InputDeviceKeys
#define ENUMDEF_InputDeviceKeys
enum InputDeviceKeys
{
    IDKey_Escape = 1, IDKey_1 = 2, IDKey_2 = 3, IDKey_3 = 4,
    IDKey_4 = 5, IDKey_5 = 6, IDKey_6 = 7, IDKey_7 = 8,
    IDKey_8 = 9, IDKey_9 = 10, IDKey_0 = 11, IDKey_Minus = 12,
    IDKey_Equals = 13, IDKey_Backspace = 14, IDKey_Tab = 15, IDKey_Q = 16,
    IDKey_W = 17, IDKey_E = 18, IDKey_R = 19, IDKey_T = 20,
    IDKey_Y = 21, IDKey_U = 22, IDKey_I = 23, IDKey_O = 24,
    IDKey_P = 25, IDKey_LeftBracket = 26, IDKey_RightBracket = 27, IDKey_Enter = 28,
    IDKey_LeftCtrl = 29, IDKey_A = 30, IDKey_S = 31, IDKey_D = 32,
    IDKey_F = 33, IDKey_G = 34, IDKey_H = 35, IDKey_J = 36,
    IDKey_K = 37, IDKey_L = 38, IDKey_Semicolon = 39, IDKey_Apostrophe = 40,
    IDKey_Grave = 41, IDKey_LeftShift = 42, IDKey_Backslash = 43, IDKey_Z = 44,
    IDKey_X = 45, IDKey_C = 46, IDKey_V = 47, IDKey_B = 48,
    IDKey_N = 49, IDKey_M = 50, IDKey_Comma = 51, IDKey_Period = 52,
    IDKey_Slash = 53, IDKey_RightShift = 54, IDKey_Multiply = 55, IDKey_LeftAlt = 56,
    IDKey_Space = 57, IDKey_Capital = 58, IDKey_F1 = 59, IDKey_F2 = 60,
    IDKey_F3 = 61, IDKey_F4 = 62, IDKey_F5 = 63, IDKey_F6 = 64,
    IDKey_F7 = 65, IDKey_F8 = 66, IDKey_F9 = 67, IDKey_F10 = 68,
    IDKey_Numlock = 69, IDKey_ScrollLock = 70, IDKey_Numpad7 = 71, IDKey_Numpad8 = 72,
    IDKey_Numpad9 = 73, IDKey_Subtract = 74, IDKey_Numpad4 = 75, IDKey_Numpad5 = 76,
    IDKey_Numpad6 = 77, IDKey_Add = 78, IDKey_Numpad1 = 79, IDKey_Numpad2 = 80,
    IDKey_Numpad3 = 81, IDKey_Numpad0 = 82, IDKey_Decimal = 83, IDKey_OEM_102 = 86,
    IDKey_F11 = 87, IDKey_F12 = 88, IDKey_F13 = 100, IDKey_F14 = 101,
    IDKey_F15 = 102, IDKey_Kana = 112, IDKey_Convert = 121, IDKey_NoConvert = 123,
    IDKey_Yen = 125, IDKey_NumpadEquals = 141, IDKey_PrevTrack = 144, IDKey_At = 145,
    IDKey_Colon = 146, IDKey_Underline = 147, IDKey_Kanji = 148, IDKey_Stop = 149,
    IDKey_Ax = 150, IDKey_Unlabeled = 151, IDKey_NextTrack = 153, IDKey_NumpadEnter = 156,
    IDKey_RightCtrl = 157, IDKey_Mute = 160, IDKey_Calculator = 161, IDKey_PlayPause = 162,
    IDKey_MediaStop = 164, IDKey_VolumeDown = 174, IDKey_VolumeUp = 176, IDKey_WebHome = 178,
    IDKey_NumpadComma = 179, IDKey_Divide = 181, IDKey_PrintScreen = 183, IDKey_RightAlt = 184,
    IDKey_Pause = 197, IDKey_Home = 199, IDKey_ArrowUp = 200, IDKey_PageUp = 201,
    IDKey_ArrowLeft = 203, IDKey_ArrowRight = 205, IDKey_End = 207, IDKey_ArrowDown = 208,
    IDKey_PageDown = 209, IDKey_Insert = 210, IDKey_Delete = 211, IDKey_LeftWin = 219,
    IDKey_RightWin = 220, IDKey_AppMenu = 221, IDKey_Power = 222, IDKey_Sleep = 223,
    IDKey_Wake = 227, IDKey_WebSearch = 229, IDKey_WebFavorites = 230, IDKey_WebRefresh = 231,
    IDKey_WebStop = 232, IDKey_WebForward = 233, IDKey_WebBack = 234, IDKey_MyComputer = 235,
    IDKey_Mail = 236, IDKey_MediaSelect = 237,
     
    IDKey_None = 255
};
#endif


 

#ifndef ENUMDEF_InputDevicePOVs
#define ENUMDEF_InputDevicePOVs
enum InputDevicePOVs
{
    IDPOV_0 = 0,
    IDPOV_1 = 1,
    IDPOV_2 = 2
};
#endif


 
 
std::ostream& operator<<(std::ostream& stream, InputDeviceTypes value);
std::istream& operator>>(std::istream& stream, InputDeviceTypes& value);
std::ostream& operator<<(std::ostream& stream, InputDeviceFlags value);
std::istream& operator>>(std::istream& stream, InputDeviceFlags& value);
std::ostream& operator<<(std::ostream& stream, InputDeviceAxes value);
std::istream& operator>>(std::istream& stream, InputDeviceAxes& value);
std::ostream& operator<<(std::ostream& stream, InputDeviceButtons value);
std::istream& operator>>(std::istream& stream, InputDeviceButtons& value);
std::ostream& operator<<(std::ostream& stream, InputDeviceKeys value);
std::istream& operator>>(std::istream& stream, InputDeviceKeys& value);
std::ostream& operator<<(std::ostream& stream, InputDevicePOVs value);
std::istream& operator>>(std::istream& stream, InputDevicePOVs& value);

 
class IInputDevice : public IBase
{
public:
    virtual InputDeviceTypes getType() const = 0;                          
    virtual bool setCooperativeMode(InputDeviceMode mode) = 0;             
    virtual InputDeviceMode getCooperativeMode() const = 0;                
    virtual bool activate() = 0;                                          
    virtual bool deActivate() = 0;                                        
    virtual void update(float dt) = 0;                                    
    virtual bool isActive() const = 0;                                    
    virtual bool getNextInput(InputDeviceAxes&, InputDeviceButtons&,
                              InputDeviceKeys&, bool&) = 0;              
};

class IKeyboardDevice : public IInputDevice
{
public:
    virtual bool keyDown(InputDeviceKeys key) const = 0;                   
    virtual bool keyPressed(InputDeviceKeys key) const = 0;                
    virtual bool keyReleased(InputDeviceKeys key) const = 0;               
    virtual std::wstring getKeyName(InputDeviceKeys key) const = 0;         
};

class IAdvancedInputDevice : public IInputDevice
{
public:
    virtual int getNumAxes() const = 0;                                   
    virtual float readAxis(InputDeviceAxes axis, bool scaled) const = 0;   
     
    virtual void peakXYAxis(float& x, float& y) /* RECON: unverified */ { y = 0.0f; x = 0.0f; }     
    virtual void setInvertAxis(InputDeviceAxes axis, bool invert) = 0;     
    virtual bool getInvertAxis(InputDeviceAxes axis) const = 0;            
    virtual void setAxisScale(InputDeviceAxes axis, float scale) = 0;      
    virtual float getAxisScale(InputDeviceAxes axis) const = 0;            
    virtual void setAxisAdd(InputDeviceAxes axis, float add) = 0;          
    virtual float getAxisAdd(InputDeviceAxes axis) const = 0;              
    virtual int getNumButtons() const = 0;                                
    virtual bool buttonDown(InputDeviceButtons button) const = 0;         
    virtual bool buttonPressed(InputDeviceButtons button) const = 0;      
    virtual bool buttonReleased(InputDeviceButtons button) const = 0;     
    virtual float buttonPressedSampleLatency(InputDeviceButtons button) const = 0;  
};

 
 
 
 
class IPOVInputDevice : public IAdvancedInputDevice
{
public:
    virtual int getNumPOVs() const = 0;
    virtual int readPOV(InputDevicePOVs pov) const = 0;
};

 
 
 
 
struct DuplicateKeyVector
{
    void push_back(int id, bool isNegative, bool isAlternate)  // [CHOSEN, not recovered] invented helper for findDuplicate
    /* RECON: unverified */ {
        ids.push_back(id);
        negative.push_back(isNegative);
        alternate.push_back(isAlternate);
    }

    std::vector<int>  ids;           
    std::vector<bool> negative;      
    std::vector<bool> alternate;     
};

 

#ifndef ENUMDEF_PlayerInputMap
#define ENUMDEF_PlayerInputMap
enum PlayerInputMap
{
    PIYaw = 0,                PIPitch = 1,              PIRoll = 2,               PIThrottle = 3,
    PIMouseLookX = 4,         PIMouseLookY = 5,         PICameraX = 6,            PICameraY = 7,
    PIFire = 8,               PIAction = 9,             PIUse = 10,               PIMouseLook = 11,
    PIAltSprint = 12,         PISprint = 13,            PIWeaponSelect1 = 14,     PIWeaponSelect2 = 15,
    PIWeaponSelect3 = 16,     PIWeaponSelect4 = 17,     PIWeaponSelect5 = 18,     PIWeaponSelect6 = 19,
    PIWeaponSelect7 = 20,     PIWeaponSelect8 = 21,     PIWeaponSelect9 = 22,     PIPositionSelect1 = 23,
    PIPositionSelect2 = 24,   PIPositionSelect3 = 25,   PIPositionSelect4 = 26,   PIPositionSelect5 = 27,
    PIPositionSelect6 = 28,   PIPositionSelect7 = 29,   PIPositionSelect8 = 30,   PIAltFire = 31,
    PIReload = 32,            PISelectFunc = 33,        PIDrop = 34,              PIToggleCameraMode = 35,
    PIToggleCamera = 36,      PILie = 37,               PICrouch = 38,            PICameraMode1 = 39,
    PICameraMode2 = 40,       PICameraMode3 = 41,       PICameraMode4 = 42,       PISelectPrimWeapon = 43,
    PISelectSecWeapon = 44,   PIToggleWeapon = 45,      PIToggleFireRate = 46,    PIFlareFire = 47,
    PIRadio1 = 48,            PIRadio2 = 49,            PIRadio3 = 50,            PIRadio4 = 51,
    PIRadio5 = 52,            PIRadio6 = 53,            PIRadio7 = 54,            PIRadio8 = 55,
    PIScreenShot = 56,        PIToolTip = 57,           PISayAll = 58,            PISayTeam = 59,
    PINextItem = 60,          PIPrevItem = 61,          PICommunication = 62,     PIShowScoreBoard = 63,
    PINone = 64,
};
#endif


 
std::ostream& operator<<(std::ostream& stream, PlayerInputMap value);
std::istream& operator>>(std::istream& stream, PlayerInputMap& value);
std::wistream& operator>>(std::wistream& stream, PlayerInputMap& value);


#ifndef ENUMDEF_GameInputMap
#define ENUMDEF_GameInputMap
enum GameInputMap
{
    GIMenu = 0,               GIToggleConsole = 1,      GIEscape = 2,             GIUp = 3,
    GIDown = 4,               GILeft = 5,               GIRight = 6,              GIPageUp = 7,
    GIPageDown = 8,           GIRightShift = 9,         GILeftShift = 10,         GILeftCtrl = 11,
    GIRightCtrl = 12,         GILeftAlt = 13,           GIRightAlt = 14,          GIOk = 15,
    GIAltOk = 16,             GICancel = 17,            GIScreenShot = 18,        GITogglePause = 19,
    GIMouseLookX = 20,        GIMouseLookY = 21,        GISayAll = 22,            GISayTeam = 23,
    GISaySquad = 24,          GIMouseWheelUp = 25,      GIMouseWheelDown = 26,    GIQuit = 27,
    GITab = 28,               GIEnter = 29,             GIDelete = 30,            GIBack = 31,
    GIAltEnter = 32,          GITacticalComm = 33,      GIRadioComm = 34,         GIMapSize = 35,
    GIMapZoom = 36,           GIMenuSelect0 = 37,       GIMenuSelect1 = 38,       GIMenuSelect2 = 39,
    GIMenuSelect3 = 40,       GIMenuSelect4 = 41,       GIMenuSelect5 = 42,       GIMenuSelect6 = 43,
    GIMenuSelect7 = 44,       GIMenuSelect8 = 45,       GIMenuSelect9 = 46,       GIYes = 47,
    GINo = 48,                GIAutoAccept = 49,        GICreateSquad = 50,       GIJoinSquad = 51,
    GISelectSquad = 52,       GIToggleFreeCamera = 53,  GIHotRankUp = 54,         GIShowScoreboard = 55,
    GIVoipUseLeaderChannel = 56,GI3dMap = 57,             GISelectAll = 58,         GIDeselectAll = 59,
    GILeader = 60,            GIVoipPushToTalk = 61,    GIScript1 = 62,           GIScript2 = 63,
    GIScript3 = 64,           GIScript4 = 65,           GIScript5 = 66,           GIScript6 = 67,
    GIScript7 = 68,           GIScript8 = 69,           GIScript9 = 70,           GIScript10 = 71,
    GIScript11 = 72,          GIScript12 = 73,          GINone = 74,
};
#endif


std::ostream& operator<<(std::ostream& stream, GameInputMap value);
std::istream& operator>>(std::istream& stream, GameInputMap& value);
std::wistream& operator>>(std::wistream& stream, GameInputMap& value);

 
class IInputDevice;

 
class IInputDeviceManager : public IBase
{
public:
    virtual bool          initDevices(unsigned int* deviceMask)            = 0;    
    virtual IInputDevice* getInputDevice(InputDeviceFlags flags) const     = 0;    
    virtual unsigned int  getInputDevices() const                          = 0;    
    virtual bool          activateDevices(unsigned int deviceMask)         = 0;    
    virtual bool          deActivateDevices(unsigned int deviceMask)       = 0;    
    virtual void          update(float deltaTime)                          = 0;    
    virtual unsigned int  getActiveInputDevices() const                    = 0;    

     
    virtual void*         getAllDevices()                                  = 0;    
};

 
class IControlMap : public IBase
{
public:
    virtual void  setName(const std::string& name)                          = 0;   
    virtual const std::string& getName() const                              = 0;   
    virtual int   getID() const                                             = 0;   
    virtual void  setID(int id)                                             = 0;   
    virtual bool  axisExists(int axisId) const                              = 0;   
    virtual bool  triggerExists(int triggerId) const                        = 0;   

     
    virtual bool  addAxisMapping(int axisId, int secondaryId, InputDeviceFlags device,
                                 InputDeviceAxes axis, bool invert, bool alternate) = 0;   
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceAxes axis, bool invert, bool alternate) = 0;   
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceButtons positive,
                                 InputDeviceButtons negative, bool alternate) = 0;   
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceKeys positive,
                                 InputDeviceKeys negative, bool alternate)   = 0;   
    virtual bool  addAxisMapping(int axisId, int secondaryId, InputDeviceFlags device,
                                 InputDevicePOVs pov, bool a, bool b, bool c) = 0;  
     
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceButtons button, InputDeviceFlags device2,
                                 InputDeviceKeys key, bool alternate)        = 0;   
    virtual bool  addAxisMapping(int axisId, InputDeviceFlags device,
                                 InputDeviceKeys key, InputDeviceFlags device2,
                                 InputDeviceButtons button, bool alternate)  = 0;   

    virtual bool  addTriggerMapping(int triggerId, InputDeviceFlags device,
                                    InputDeviceButtons button, float threshold,
                                    bool alternate)                          = 0;   
    virtual bool  addTriggerMapping(int triggerId, InputDeviceFlags device,
                                    InputDeviceKeys key, float threshold,
                                    bool alternate)                          = 0;   
    virtual bool  addTriggerMapping(int triggerId, int secondaryId, InputDeviceFlags device,
                                    InputDeviceAxes axis, bool alternate,
                                    float f, float g)                        = 0;   

    virtual void  removeMapping(unsigned int id)                            = 0;   
    virtual void  reset()                                                   = 0;   
    virtual void  reset(int id, bool a, bool b, bool c)                     = 0;   

    virtual void  setButtonRiseTime(float t)                                = 0;   
    virtual void  setButtonFallTime(float t)                                = 0;   
    virtual void  setDoubleTapTime(float t)                                 = 0;   

    virtual float getAxisValue(int axisId) const                            = 0;   
    virtual bool  isAxisValueAnalogue(int axisId) const                     = 0;   
    virtual int   getTriggerState(int triggerId) const                      = 0;   
    virtual float getTriggerSampleLatency(int triggerId) const              = 0;   

    virtual bool  validate()                                                = 0;   
    virtual void  update(float deltaTime)                                   = 0;   

    virtual void  setInvertMouse(bool invert)                               = 0;   
    virtual bool  getInvertMouse()                                          = 0;   
    virtual void  setMouseSensitivity(float s)                              = 0;   
    virtual float getMouseSensitivity()                                     = 0;   
    virtual void  setKeyboardSensitivity(float s)                           = 0;   
    virtual float getKeyboardSensitivity()                                  = 0;   
    virtual void  setAxisScale(InputDeviceAxes axis, float scale)           = 0;   
    virtual float getAxisScale(InputDeviceAxes axis) const                  = 0;   
    virtual void  setYawFactor(float f)                                     = 0;   
    virtual void  setPitchFactor(float f)                                   = 0;   
    virtual float getYawFactor()                                            = 0;   
    virtual float getPitchFactor()                                          = 0;   

    virtual void  save(std::ostream& out, bool b)                           = 0;   
    virtual void  dump(bool b)                                              = 0;   
    virtual bool  findDuplicate(InputDeviceFlags& device, InputDeviceAxes& axis,
                                InputDeviceButtons& button, InputDeviceKeys& key,
                                DuplicateKeyVector& out)                    = 0;   
    virtual bool  getInputMappedToMouseButton(bool b, PlayerInputMap& out)  = 0;   
};

 
class IControlMapManager : public IBase
{
public:
    virtual void         update(float deltaTime)                            = 0;   
    virtual IControlMap* create(const std::string& name)                    = 0;   
    virtual IControlMap* getControlMap(const std::string& name) const       = 0;   
    virtual IControlMap* getControlMap(int id) const                        = 0;   
    virtual void         deleteControlMap(const std::string& name)          = 0;   
    virtual void         deleteControlMap(int id)                           = 0;   
    virtual void         deleteControlMap(const IControlMap* map)           = 0;   
    virtual void         setActive(const std::string& name)                 = 0;   
    virtual void         setActive(const IControlMap* map)                  = 0;   
    virtual IControlMap* getActive() const                                  = 0;   

     
     
     
     
    virtual int          mapNextInput(IControlMap* map, int id, bool a, bool b, bool c, bool d,
                                      std::string& out)                     = 0;   
    virtual float        getRepeatRate(int id, bool b)                      = 0;   
    virtual void         applyActive()                                      = 0;   
};

 
class IInputManager : public IBase
{
public:
    virtual bool  init(unsigned int deviceMask)                             = 0;   
    virtual bool  shutdown()                                                = 0;   
    virtual bool  setHasFocus(bool hasFocus, unsigned int deviceMask)       = 0;   
    virtual void  update(int tick, float deltaTime)                         = 0;   
    virtual bool  registerInputFilter(IInputFilter* filter)                 = 0;   
    virtual bool  unregisterInputFilter(IInputFilter* filter)               = 0;   
    virtual bool  setGameControlMap(std::string name)                       = 0;   
    virtual bool  setPlayerControlMap(std::string name)                     = 0;   
    virtual std::string getPlayerControlMap()                               = 0;   
    virtual PlayerInput* getNewPlayerInputSample()                          = 0;   
    virtual GameInput*   getNewGameInputSample()                            = 0;   
    virtual bool  advanceNextUnread()                                       = 0;   
    virtual void  catchUp()                                                 = 0;   
    virtual void  setPlayerInputDelay(int delay)                            = 0;   
    virtual int   getNumEntries()                                           = 0;   
};

 
 
bool getPlayerInput(PlayerInput& input, IControlMap* controlMap);
bool getGameInput(GameInput& input, IControlMap* controlMap);


 
 
template <class T, unsigned int N>
class Input
{
public:
      float              inputs[N];
      unsigned long long mappingFlags;    
      unsigned int       dword0;          
                 unsigned int       dword1;          
                 unsigned char      flag;            
                  
                  
                 unsigned char      byte1;
                 unsigned char      byte2;
                 unsigned char      byte3;

    void setInputIsMapped(T index, bool mapped)
    /* RECON: different 33:33799 33:38333 */ {
         
         
        const unsigned int shift = static_cast<unsigned int>(index) & 0x3Fu;
        if (mapped)
            mappingFlags |= (1ULL << shift);
        else
            mappingFlags &= ~(1ULL << shift);
    }

    void setInput(T index, float value);             
    void setInput(T index, bool value);              
};

}  
}  
}  

#endif  

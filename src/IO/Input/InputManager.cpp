/* RECON: partial 33:4721 */ #line 1 "IO/Input/InputManager.cpp"
 

#include "InputManager.h" // [CHOSEN, not recovered] retained class declaration include
#include "../../IO/IInputFilter.h"
#include "../../Core/Ids.h"                 
#include "../../Core/Debug.h" // [CHOSEN, not recovered] retained diagnostic declaration include

#include <cstring>                          
#include <new> // [CHOSEN, not recovered] retained allocation header from original file

namespace dice {
namespace hfe {
namespace io {

 
 
extern IBase* inputDeviceManager;        
extern IBase* controlMapManager;         

namespace {

 
inline IInputDeviceManager* deviceManager()
/* RECON: unverified */ {
    return static_cast<IInputDeviceManager*>(static_cast<void*>(inputDeviceManager));
}

inline IControlMapManager* mapManager()
/* RECON: unverified */ {
    return static_cast<IControlMapManager*>(static_cast<void*>(controlMapManager));
}

 
 
const unsigned int GAME_INPUT_LOGICAL_SIZE = 316;
const unsigned int PLAYER_INPUT_LOGICAL_SIZE = 276;

inline void clearGameInput(GameInput& input)
/* RECON: unverified */ {
    std::memset(&input, 0, GAME_INPUT_LOGICAL_SIZE);
}

inline void clearPlayerInput(PlayerInput& input)
/* RECON: unverified */ {
    std::memset(&input, 0, PLAYER_INPUT_LOGICAL_SIZE);
}

template <class T, unsigned int N> // [CHOSEN, not recovered] local helper uses existing input dimensions
inline void initializeSample(Input<T, N>& sample) // [CHOSEN, not recovered] local helper for observed sample stores
/* RECON: unverified */ { // [CHOSEN, not recovered] local sample initializer body
    sample.mappingFlags = 0; // [CHOSEN, not recovered] inferred grouping of zeroed words
    sample.dword0 = 0; // [CHOSEN, not recovered] inferred order of analogue words
    sample.dword1 = 0; // [CHOSEN, not recovered] inferred order of analogue words
    sample.flag = 0; // [CHOSEN, not recovered] inferred source order of flag store
    for (unsigned int i = 0; i < N; ++i) // [CHOSEN, not recovered] loop form inferred from unsigned compare
        sample.inputs[i] = 0.0f; // [CHOSEN, not recovered] typed zero inferred from input layout
} // [CHOSEN, not recovered] local sample initializer body

template <class InputType>
inline void setAnalogueBit(InputType& input, unsigned int index, bool analogue)
/* RECON: unverified */ {
     
     
    const unsigned int shift = index & 0x3Fu;
    unsigned int& word = (shift & 0x20u) ? input.dword1 : input.dword0;
    const unsigned int bit = 1u << (shift & 0x1Fu);
    if (analogue)
        word |= bit;
    else
        word &= ~bit;
}

}  

 
float inputSampleLatency = 0.0f;

#if defined(_M_IX86)



#endif

 

 
 
 
InputManager::~InputManager()
{
     
     
     
     
    ::operator delete(m_gameSamples);
    ::operator delete(m_playerSamples);
    delete m_spareGameSample;
    delete m_sparePlayerSample;
}

 

 
bool InputManager::init(unsigned int deviceMask)
/* RECON: different 33:41989 */ {
    deviceManager()->initDevices(&deviceMask);       
    if (deviceMask != 0)
        return true;
    return false;
}


bool InputManager::shutdown()
{
    if (inputDeviceManager != 0)
        deviceManager()->release();                  

    return true;
}

 
 
bool InputManager::setHasFocus(bool hasFocus, unsigned int deviceMask)
/* RECON: different 33:24242 */ {
    if (hasFocus)
        return deviceManager()->activateDevices(deviceMask);
    return deviceManager()->deActivateDevices(deviceMask);
}

 
void InputManager::update(int tick, float deltaTime)
/* RECON: different 33:51236 */ {
    if (m_playerInputDelay > 0)
        --m_playerInputDelay;

    if (m_defaultPlayerControlMap == 0)
        m_defaultPlayerControlMap = mapManager()->getControlMap("defaultPlayerInputControlMap");

    if (m_defaultGameControlMap == 0)
        m_defaultGameControlMap = mapManager()->getControlMap("defaultGameControlMap");
    deviceManager()->update(-1.0f);

    int writeIndex = m_writeIndex;
    for (int pass = 0; pass < tick; ++pass)
    {
        deviceManager()->update(pass + 1 == tick ? 10.0f : deltaTime);
        mapManager()->update(deltaTime);

        const int ringIndex = writeIndex % m_maxEntries;
        PlayerInput& playerInput = m_playerSamples[ringIndex];
        clearPlayerInput(playerInput);

        if (m_defaultPlayerControlMap != 0)
            getPlayerInput(playerInput, m_defaultPlayerControlMap);
        if (m_playerControlMap != 0)
            getPlayerInput(playerInput, m_playerControlMap);

        IControlMap* gameControlMap = m_gameControlMap;
        if (gameControlMap == 0)
            gameControlMap = m_defaultGameControlMap;
        getGameInput(m_gameSamples[ringIndex], gameControlMap);

        ++writeIndex;
    }

    m_writeIndex = writeIndex;
}

 
 
bool InputManager::setGameControlMap(std::string name)
{
    IControlMap* map = mapManager()->getControlMap(name);    
    m_gameControlMap = map;
    return map != 0;
}

 
 
bool InputManager::setPlayerControlMap(std::string name)
{
    IControlMap* map = mapManager()->getControlMap(name);    
    m_playerControlMap = map;
    mapManager()->setActive(map);                            
    return m_playerControlMap != 0;                          
}

 
std::string InputManager::getPlayerControlMap()
{
    if (m_playerControlMap != 0)
        return m_playerControlMap->getName();                

    return std::string("");                                  
}

 
 
PlayerInput* InputManager::getNewPlayerInputSample()
{
    if (m_playerSamples == 0)
        Debug(DebugTypeError, "IO/Input/InputManager.cpp", 225, "").getStream() << "no buffer";

    PlayerInput* sample = &m_playerSamples[m_nextUnread % m_maxEntries];
    InputFilterNode* node = m_filterHead;
    while (node != 0 && node->filter->filterPlayerInput(*sample))
        node = node->next;

    if (m_playerInputDelay > 0)
    {
        for (unsigned int i = 0; i < 64; ++i)
            sample->inputs[i] = 0.0f;
    }

    return sample;
}

InputManager::InputManager() // [CHOSEN, not recovered] placement chosen to preserve getter registers
    : m_refCount(1) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_defaultGameControlMap(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_defaultPlayerControlMap(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_gameControlMap(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_playerControlMap(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_filterHead(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_writeIndex(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_nextUnread(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_maxEntries(16) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_gameSamples(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_playerSamples(0) // [CHOSEN, not recovered] initializer form inferred from member stores
    , m_playerInputDelay(0) // [CHOSEN, not recovered] initializer form inferred from member stores
/* RECON: different 33:28385 33:59211 */ {
    int gameCount = m_maxEntries; // [CHOSEN, not recovered] count source inferred from initialized capacity
    GameInput* gameSamples = new GameInput[gameCount]; // [CHOSEN, not recovered] local base pointer for array allocation
    GameInput* gameSample = gameSamples; // [CHOSEN, not recovered] inferred separate moving pointer
    for (int i = gameCount - 1; i != -1; --i) // [CHOSEN, not recovered] explicit countdown matches minus one comparison
    {
        initializeSample(*gameSample); // [CHOSEN, not recovered] local helper initializes each game sample
        ++gameSample; // [CHOSEN, not recovered] advance after input zeroing loop
    }
    m_gameSamples = gameSamples; // [CHOSEN, not recovered] local assignment follows initialization loop
    if (m_gameSamples == 0) // [CHOSEN, not recovered] null check spelling inferred from test
        Debug(DebugTypeError, "IO/Input/InputManager.cpp", 38, "").getStream() // [CHOSEN, not recovered] stream form follows player sample getter
            << "Unable to allocate memory to Input";

    int playerCount = m_maxEntries; // [CHOSEN, not recovered] count source inferred from initialized capacity
    PlayerInput* playerSamples = new PlayerInput[playerCount]; // [CHOSEN, not recovered] local base pointer for array allocation
    PlayerInput* playerSample = playerSamples; // [CHOSEN, not recovered] inferred separate moving pointer
    for (int i = playerCount - 1; i != -1; --i) // [CHOSEN, not recovered] explicit countdown matches minus one comparison
    {
        initializeSample(*playerSample); // [CHOSEN, not recovered] local helper initializes each player sample
        ++playerSample; // [CHOSEN, not recovered] advance after input zeroing loop
    }
    m_playerSamples = playerSamples; // [CHOSEN, not recovered] local assignment follows initialization loop
    if (m_playerSamples == 0) // [CHOSEN, not recovered] null check spelling inferred from test
        Debug(DebugTypeError, "IO/Input/InputManager.cpp", 44, "").getStream() // [CHOSEN, not recovered] stream form follows player sample getter
            << "Unable to allocate memory to Input";

    GameInput* spareGameSample = new GameInput; // [CHOSEN, not recovered] local before publishing initialized game sample
    initializeSample(*spareGameSample); // [CHOSEN, not recovered] local helper for spare game sample
    m_spareGameSample = spareGameSample; // [CHOSEN, not recovered] local assignment follows initialization loop

    PlayerInput* sparePlayerSample = new PlayerInput; // [CHOSEN, not recovered] local before publishing initialized player sample
    initializeSample(*sparePlayerSample); // [CHOSEN, not recovered] local helper for spare player sample
    m_sparePlayerSample = sparePlayerSample; // [CHOSEN, not recovered] local assignment follows initialization loop

    if (m_spareGameSample == 0 || m_sparePlayerSample == 0) // [CHOSEN, not recovered] short circuit form inferred from tests
        Debug(DebugTypeError, "IO/Input/InputManager.cpp", 52, "").getStream() // [CHOSEN, not recovered] stream form follows player sample getter
            << "unabled to alloc memory";
}

static int stub_15(int*) /* RECON: stub 33:28258 */ { int a[40]; a[0] = 0; stub_15(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_15(a); } return x+y+z; }  
GameInput* InputManager::getNewGameInputSample()
{
    if (m_gameSamples == 0)
        Debug(DebugTypeError, "IO/Input/InputManager.cpp", 247) << "no buffer";

    GameInput* sample = &m_gameSamples[m_nextUnread % m_maxEntries];
    InputFilterNode* node = m_filterHead;
    while (node != 0 && node->filter->filterGameInput(*sample))
        node = node->next;

    return sample;
}

 
 
bool InputManager::advanceNextUnread()
{
    if (m_nextUnread >= m_writeIndex)
        return false;

    ++m_nextUnread;
    return true;
}

 

void InputManager::catchUp()
{
    m_nextUnread = m_writeIndex;
}

int InputManager::getNumEntries()
{
    return m_writeIndex - m_nextUnread;
}

 
bool InputManager::registerInputFilter(IInputFilter* filter)
{
    if (filter == 0)
        return false;

    InputFilterNode* node = new InputFilterNode;
    node->next = 0;
    node->filter = filter;

    if (m_filterHead == 0)
    {
        m_filterHead = node;
    }
    else
    {
        InputFilterNode* tail = m_filterHead;
        while (tail->next != 0)
            tail = tail->next;
        tail->next = node;
    }

    return true;
}

 
bool InputManager::unregisterInputFilter(IInputFilter* filter)
/* RECON: different 33:19630 */ {
    bool removed = false;
    if (filter != 0)
    {
        InputFilterNode* node = m_filterHead;
        if (node != 0)
        {
            InputFilterNode* previous = node;
            while (node != 0 && node->filter != filter)
            {
                previous = node;
                node = node->next;
            }

            if (node != 0)
            {
                if (node == m_filterHead)
                    m_filterHead = node->next;
                else
                    previous->next = node->next;

                delete node;
                removed = true;
            }
        }
    }
    return removed;
}

 
void InputManager::addRef()
{
    ++m_refCount;
}

 
 
int InputManager::getRef()
{
    return m_refCount;
}

 
int InputManager::release()
{
    int count = m_refCount;
    --count;
    m_refCount = count;

    if (count == 0)
        delete this;                     

    return count;
}


 
void* InputManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<InputManager*>(this);
    if (iid == IID_IInputManager)
        return const_cast<InputManager*>(this);
    return 0;
}


 
void InputManager::setPlayerInputDelay(int delay)
{
    m_playerInputDelay = delay;
}

 
bool getPlayerInput(PlayerInput& input, IControlMap* controlMap)
/* RECON: different 33:42822 */ {
    if (controlMap == 0)
        return false;

    bool allAnalogue = true;
    for (int i = 0; i < 64; ++i)
    {
        const PlayerInputMap id = static_cast<PlayerInputMap>(i);

        if (controlMap->triggerExists(i))
        {
            const bool pressed = controlMap->getTriggerState(i) != 0;
            input.setInputIsMapped(id, true);
            setAnalogueBit(input, static_cast<unsigned int>(i), false);
             
            input.setInput(id, pressed ? 1.0f : 0.0f);

            if (pressed && i == PIFire)
                inputSampleLatency = controlMap->getTriggerSampleLatency(PIFire);
        }
        else
        {
             
            input.setInputIsMapped(id, true);
            setAnalogueBit(input, static_cast<unsigned int>(i), false);
        }

        if (controlMap->axisExists(i))
        {
            input.setInputIsMapped(id, true);
            input.setInput(id, controlMap->getAxisValue(i));

            const bool analogue = controlMap->isAxisValueAnalogue(i);
            setAnalogueBit(input, static_cast<unsigned int>(i), analogue);

            if (i == PIPitch || i == PIRoll)
            {
                 
                 
                allAnalogue = controlMap->isAxisValueAnalogue(i) && allAnalogue;
            }
            else if (i == PIThrottle)
            {
                float throttle = (input.mappingFlags & (1ULL << PIThrottle))
                    ? input.inputs[PIThrottle]
                    : 0.0f;
                if (throttle < -1.0f)
                    throttle = -1.0f;
                else if (throttle > 1.0f)
                    throttle = 1.0f;
                input.setInput(PIThrottle, throttle);
            }
        }
    }

    input.flag = allAnalogue ? 1 : 0;
    return true;
}

 
bool getGameInput(GameInput& input, IControlMap* controlMap)
/* RECON: different 33:36516 */ {
    if (controlMap == 0)
        return false;

    clearGameInput(input);

    IInputDevice* device = deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(2));
    IKeyboardDevice* keyboard = static_cast<IKeyboardDevice*>(device->queryInterface(IID_IKeyboardDevice));
    if (keyboard != 0 && keyboard->keyDown(static_cast<InputDeviceKeys>(28))
                      && keyboard->keyDown(static_cast<InputDeviceKeys>(56)))
    {
        input.setInputIsMapped(GIAltEnter, true);
        input.setInput(GIAltEnter, true);
    }

    for (int i = 0; i < 74; ++i)
    {
        const GameInputMap id = static_cast<GameInputMap>(i);

        if (controlMap->triggerExists(i))
        {
            input.setInputIsMapped(id, true);
            setAnalogueBit(input, static_cast<unsigned int>(i), false);
            input.setInput(id, controlMap->getTriggerState(i) != 0);
        }

        if (controlMap->axisExists(i))
        {
            input.setInputIsMapped(id, true);
            input.setInput(id, controlMap->getAxisValue(i));
            setAnalogueBit(input, static_cast<unsigned int>(i), controlMap->isAxisValueAnalogue(i));
        }
    }

    return true;
}

 
IBase* InputManager::create(unsigned int iid, IBase* outer)
/* RECON: unverified */ {
    if (outer != 0)
        return 0;

    InputManager* self = new InputManager();
    void* itf = self->queryInterface(iid);
    if (itf == 0)
        self->release();
    return static_cast<IBase*>(itf);
}

 
 

}  
}  
}  

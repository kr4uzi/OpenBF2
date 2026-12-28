/* RECON: partial 33:4697 */ #line 1 "IO/Input/ControlMap.cpp"
 
#include <iostream>
#include "ControlMap.h"
#include "../../Platform/X87Compat.h"
#include "../../Core/Ids.h"                 
#include <cmath>                           
#include <ostream>                         
#include <sstream>                         

namespace dice {
namespace hfe {
namespace io {

 
extern IBase* inputDeviceManager;
 
 
extern IBase* controlMapManager;
namespace {
IInputDeviceManager* deviceManager()
/* RECON: unverified */ {
    return static_cast<IInputDeviceManager*>(static_cast<void*>(inputDeviceManager));
}
}

 

AxisMapping::AxisMapping()
{
    device = 0;
    type = 0;
    value = 0.0f;
    value48 = 0.0;
    invert = 0;
    reset();
}
void AxisMapping::reset()
{
    device = 0; type = 0; axisOptions = 0; axis = 0; positiveButton = 0; negativeButton = 0;
    positiveKey = 0; negativeKey = 0; pov = 0;
    flag24 = 0;
    field28 = 0; field2C = 0; field30 = 0; field34 = 0; field38 = 0; field3C = 0; value = 0.0f;
    value48 = 0.0;
    invert = 0;
}
AxisMapping& AxisMapping::operator=(const AxisMapping& o)
{
    device = o.device; type = o.type; axisOptions = o.axisOptions; axis = o.axis;
    positiveButton = o.positiveButton; negativeButton = o.negativeButton;
    positiveKey = o.positiveKey; negativeKey = o.negativeKey; pov = o.pov; flag24 = o.flag24;
    field28 = o.field28; field2C = o.field2C;
    field30 = o.field30; field34 = o.field34; field38 = o.field38; field3C = o.field3C; value = o.value;
    value48 = o.value48; invert = o.invert;
    return *this;
}
TriggerMapping::TriggerMapping()
{
    device = 0;
    type = 0;
    doubleTapLatched = 0;
    timer = 0.0;
    reset();
}
void TriggerMapping::reset()
{
    device = 0; type = 0; button = 0; key = 0; axisOptions = 0; axis = 0;
    doubleTapLatched = 0;
    timer = 0.0;
    threshold = 10000.0f;
}
TriggerMapping& TriggerMapping::operator=(const TriggerMapping& o)
{
    device = o.device; timer = o.timer; type = o.type; button = o.button; key = o.key; axisOptions = o.axisOptions;
    axis = o.axis; doubleTapLatched = o.doubleTapLatched; threshold = o.threshold;
    return *this;
}
 
AxisRemap& AxisRemap::operator=(const AxisRemap& o)
/* RECON: unverified */ {
    primary = o.primary;
    alternate = o.alternate;
    isAnalogue = o.isAnalogue;
    value = o.value;
    return *this;
}
TriggerRemap& TriggerRemap::operator=(const TriggerRemap& o)
/* RECON: unverified */ {
    primary = o.primary;
    alternate = o.alternate;
    state = o.state;
    return *this;
}

 

 
ControlMap::ControlMap()
    : m_refCount(1)
    , m_name()                           
     
    , m_axisMappings()                   
    , m_triggerMappings()                
    , m_buttonRiseTime(0.001f)
    , m_buttonFallTime(0.001f)
    , m_doubleTapTime(0.2f)
    , m_invertMouse(false)               
    , m_mouseSensitivity(1.0f)
    , m_keyboardSensitivity(0.1f)
    , m_yawFactor(1.0f)
    , m_pitchFactor(1.0f)
    , m_unassignedTriggerMappings()
{
    m_axisMappings.clear();
    m_triggerMappings.clear();

    for (unsigned int i = 0; i < IDA_COUNT; ++i)
        m_axisScale[i] = 0.03f;
}

 
static int stub_10(int*) /* RECON: stub 33:59421 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; }  
ControlMap::~ControlMap()
{
    std::map<int, AxisRemap*>::const_iterator axisIt;
    std::map<int, TriggerRemap*>::const_iterator triggerIt;
    for (axisIt = m_axisMappings.begin(); axisIt != m_axisMappings.end(); ++axisIt)
        delete axisIt->second;
    for (triggerIt = m_triggerMappings.begin(); triggerIt != m_triggerMappings.end(); ++triggerIt)
        delete triggerIt->second;
    m_axisMappings.clear();
    m_triggerMappings.clear();
    for (std::vector<TriggerMapping*>::size_type i = 0; i < m_unassignedTriggerMappings.size(); ++i)
        delete m_unassignedTriggerMappings[i];
    m_unassignedTriggerMappings.resize(0);
}

 
ControlMap& ControlMap::operator=(const ControlMap& other)
/* RECON: different 33:45566 */ {
    reset();
    for (std::map<int, AxisRemap*>::const_iterator it = other.m_axisMappings.begin(); it != other.m_axisMappings.end(); ++it) {
        AxisRemap* clone = new AxisRemap;
        *clone = *it->second;
        m_axisMappings.insert(std::make_pair(it->first, clone));
    }
    for (std::map<int, TriggerRemap*>::const_iterator it = other.m_triggerMappings.begin(); it != other.m_triggerMappings.end(); ++it) {
        TriggerRemap* clone = new TriggerRemap;
        *clone = *it->second;
        m_triggerMappings.insert(std::make_pair(it->first, clone));
    }
    m_buttonRiseTime = other.m_buttonRiseTime;
    m_buttonFallTime = other.m_buttonFallTime;
    m_doubleTapTime = other.m_doubleTapTime;
    m_invertMouse = other.m_invertMouse;
    m_mouseSensitivity = other.m_mouseSensitivity;
    m_keyboardSensitivity = other.m_keyboardSensitivity;
    m_yawFactor = other.m_yawFactor;
    m_pitchFactor = other.m_pitchFactor;
    for (int i = 0; i < IDA_COUNT; ++i)
        m_axisScale[i] = other.m_axisScale[i];
    for (std::vector<TriggerMapping*>::size_type i = 0; i < other.m_unassignedTriggerMappings.size(); ++i) {
        TriggerMapping* clone = new TriggerMapping;
        *clone = *other.m_unassignedTriggerMappings[i];
        m_unassignedTriggerMappings.push_back(clone);
    }
    return *this;
}

 

 
bool ControlMap::addAxisMapping(AxisToAxisOptions options, int axisId, InputDeviceFlags device,
                                InputDeviceAxes axis, bool invert, bool alternate)
{
    AxisRemap* remap;
    std::map<int, AxisRemap*>::iterator it;
    it = m_axisMappings.find(axisId);
    if (it != m_axisMappings.end())
    {
        remap = it->second;
    }
    else
    {
        if (alternate)
            return false;
        remap = new AxisRemap;                   
        if (!remap)                              
            return false;                        
        m_axisMappings[axisId] = remap;          
    }

    if (!alternate)
    {
        remap->primary.type        = 1;
        remap->primary.device      = device;
        remap->primary.axis        = axis;
        remap->primary.axisOptions = options;
        remap->primary.invert      = invert;
        remap->primary.positiveKey = 0;
        remap->primary.negativeKey = 0;
    }
    else
    {
        remap->alternate.type        = 1;
        remap->alternate.device      = device;
        remap->alternate.axis        = axis;
        remap->alternate.axisOptions = options;
        remap->alternate.invert      = invert;
        remap->alternate.positiveKey = 0;
        remap->alternate.negativeKey = 0;
    }
    return true;
}


bool ControlMap::addAxisMapping(int axisId, InputDeviceFlags device, InputDevicePOVs pov,
                                bool horizontal, bool invert, bool alternate)
{
    AxisRemap* remap;
    std::map<int, AxisRemap*>::iterator it;
    it = m_axisMappings.find(axisId);
    if (it != m_axisMappings.end())
        remap = it->second;
    else
    {
        if (alternate)
            return false;
        remap = new AxisRemap;
        if (!remap)
            return false;
        m_axisMappings[axisId] = remap;
    }
    if (!alternate)
    {
        remap->primary.type = 4;
        remap->primary.device = device;
        remap->primary.pov = pov;
        remap->primary.flag24 = horizontal;
        remap->primary.invert = invert;
    }
    else
    {
        remap->alternate.type = 4;
        remap->alternate.device = device;
        remap->alternate.pov = pov;
        remap->alternate.flag24 = horizontal;
        remap->alternate.invert = invert;
    }
    return true;
}

 
 
bool ControlMap::addAxisMapping(int axisId, int secondaryId, InputDeviceFlags device,
                                InputDevicePOVs pov, bool  , bool  , bool invert)
/* RECON: different 33:11475 */ {
    char buffer[320];
    const bool first  = addAxisMapping(axisId, device, pov, true, invert, false);
    const bool second = addAxisMapping(secondaryId, device, pov, false, invert, false);
    return first && second;
}

static int stub_15(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_15(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_15(a); } return x+y+z; }  
bool ControlMap::addAxisMapping(int axisId, int secondaryId, InputDeviceFlags device,
                                InputDeviceAxes axis, bool invert, bool alternate)
{
    const bool first  = addAxisMapping(ATAPositiveHalf, axisId, device, axis, invert, alternate);
    const bool second = addAxisMapping(ATANegativeHalf, secondaryId, device, axis, invert, alternate);
    return first && second;
}

 

 
bool ControlMap::addAxisMapping(int axisId, InputDeviceFlags device, InputDeviceAxes axis,
                                bool invert, bool alternate)
{
    return addAxisMapping(ATAWholeAxis, axisId, device, axis, invert, alternate);
}

 
bool ControlMap::addAxisMapping(int axisId, InputDeviceFlags device, InputDeviceButtons button,
                                InputDeviceFlags device2, InputDeviceKeys key, bool alternate)
{
    return _addAxisMapping(axisId, device, button, device2, key, alternate, false);
}

 
bool ControlMap::addAxisMapping(int axisId, InputDeviceFlags device, InputDeviceKeys key,
                                InputDeviceFlags device2, InputDeviceButtons button, bool alternate)
{
    return _addAxisMapping(axisId, device2, button, device, key, alternate, true);
}


bool ControlMap::_addAxisMapping(int axisId, InputDeviceFlags device, InputDeviceButtons button,
                                 InputDeviceFlags device2, InputDeviceKeys key,
                                 bool alternate, bool swapped)
{
    AxisRemap* remap;
    std::map<int, AxisRemap*>::iterator it;
    it = m_axisMappings.find(axisId);
    if (it != m_axisMappings.end())
    {
        remap = it->second;
    }
    else
    {
        if (alternate)
            return false;
        remap = new AxisRemap;
        if (!remap)
            return false;
        m_axisMappings[axisId] = remap;
    }

    if (!alternate)
    {
        remap->primary.type = 5;
        remap->primary.device = device;
        if (swapped)
        {
            remap->primary.field28 = device2;
            remap->primary.field2C = device;
            remap->primary.field3C = button;
            remap->primary.field38 = key;
        }
        else
        {
            remap->primary.field28 = device;
            remap->primary.field2C = device2;
            remap->primary.field30 = button;
            remap->primary.field34 = key;
        }
        remap->primary.invert = 0;
    }
    else
    {
        remap->alternate.type = 5;
        remap->alternate.device = device;
        if (swapped)
        {
            remap->alternate.field28 = device2;
            remap->alternate.field2C = device;
            remap->alternate.field3C = button;
            remap->alternate.field38 = key;
        }
        else
        {
            remap->alternate.field28 = device;
            remap->alternate.field2C = device2;
            remap->alternate.field30 = button;
            remap->alternate.field34 = key;
        }
        remap->alternate.positiveKey = 0;
        remap->alternate.negativeKey = 0;
        remap->alternate.invert = 0;
    }
    return true;
}

 


bool ControlMap::addAxisMapping(int axisId, InputDeviceFlags device,
                                InputDeviceButtons positive, InputDeviceButtons negative,
                                bool alternate)
{
    AxisRemap* remap;
    std::map<int, AxisRemap*>::iterator it;
    it = m_axisMappings.find(axisId);
    if (it != m_axisMappings.end())
    {
        remap = it->second;
    }
    else
    {
        if (alternate)
            return false;
        remap = new AxisRemap;
        if (!remap)
            return false;
        m_axisMappings[axisId] = remap;
    }

    AxisMapping& mapping = alternate ? remap->alternate : remap->primary;
    if (mapping.type != 2)
        mapping.reset();
    mapping.type   = 2;
    mapping.device = device;
    if (positive)                                
        mapping.positiveButton = positive;
    if (negative)
        mapping.negativeButton = negative;
    mapping.invert = 0;
    return true;
}


bool ControlMap::addAxisMapping(int axisId, InputDeviceFlags device,
                                InputDeviceKeys positive, InputDeviceKeys negative, bool alternate)
{
    AxisRemap* remap;
    std::map<int, AxisRemap*>::iterator it;
    it = m_axisMappings.find(axisId);
    if (it != m_axisMappings.end())
    {
        remap = it->second;
    }
    else
    {
        if (alternate)
            return false;
        remap = new AxisRemap;
        if (!remap)
            return false;
        m_axisMappings[axisId] = remap;
    }

    if (!alternate)
    {
        remap->primary.type = 3;
        remap->primary.device = device;
        if (positive)
            remap->primary.positiveKey = positive;
        if (negative)
            remap->primary.negativeKey = negative;
        remap->primary.invert = 0;
        return true;
    }

    remap->alternate.type = 3;
    remap->alternate.device = device;
    if (positive)
        remap->alternate.positiveKey = positive;
    if (negative)
        remap->alternate.negativeKey = negative;
    remap->alternate.invert = 0;
    return true;
}

 

 
bool ControlMap::addTriggerMapping(int triggerId, InputDeviceFlags device,
                                   InputDeviceButtons button, float threshold, bool alternate)
{
    TriggerRemap* remap;
    std::map<int, TriggerRemap*>::iterator it;
    it = m_triggerMappings.find(triggerId);
    if (it != m_triggerMappings.end())
    {
        remap = it->second;
    }
    else
    {
        if (alternate)
            return false;
        remap = new TriggerRemap;                
        if (!remap)
            return false;
        m_triggerMappings[triggerId] = remap;
    }

    if (!alternate)
    {
        remap->primary.type      = 2;
        remap->primary.device    = device;
        remap->primary.button    = button;
        remap->primary.threshold = threshold;
    }
    else
    {
        remap->alternate.type      = 2;
        remap->alternate.device    = device;
        remap->alternate.button    = button;
        remap->alternate.threshold = threshold;
    }
    return true;
}

 
 
 
bool ControlMap::addTriggerMapping(int triggerId, InputDeviceFlags device, InputDeviceKeys key,
                                   float threshold, bool alternate)
{
    std::map<int, TriggerRemap*>::iterator it;
    if (triggerId == PINone)
    {
        TriggerMapping* unassigned = new TriggerMapping;
        unassigned->device = device;
        unassigned->key    = key;                
        m_unassignedTriggerMappings.push_back(unassigned);
        return true;
    }

    TriggerRemap* remap;
    it = m_triggerMappings.find(triggerId);
    if (it != m_triggerMappings.end())
    {
        remap = it->second;
    }
    else
    {
        if (alternate)
            return false;
        remap = new TriggerRemap;
        if (!remap)
            return false;
        m_triggerMappings[triggerId] = remap;
    }

    if (!alternate)
    {
        remap->primary.type      = 3;
        remap->primary.device    = device;
        remap->primary.key       = key;
        remap->primary.threshold = threshold;
    }
    else
    {
        remap->alternate.type      = 3;
        remap->alternate.device    = device;
        remap->alternate.key       = key;
        remap->alternate.threshold = threshold;
    }
    return true;
}

 
 
bool ControlMap::addTriggerMapping(AxisToAxisOptions options, int triggerId,
                                   InputDeviceFlags device, InputDeviceAxes axis, bool alternate,
                                   float  )
{
    TriggerRemap* remap;
    std::map<int, TriggerRemap*>::iterator it;
    it = m_triggerMappings.find(triggerId);
    if (it != m_triggerMappings.end())
    {
        remap = it->second;
    }
    else
    {
        if (alternate)
            return false;
        remap = new TriggerRemap;
        if (!remap)
            return false;
        m_triggerMappings[triggerId] = remap;
    }

    if (!alternate)
    {
        remap->primary.type        = 1;
        remap->primary.device      = device;
        remap->primary.axis        = axis;
        remap->primary.axisOptions = options;
        remap->primary.threshold   = 0.0f;
    }
    else
    {
        remap->alternate.type        = 1;
        remap->alternate.device      = device;
        remap->alternate.axis        = axis;
        remap->alternate.axisOptions = options;
        remap->alternate.threshold   = 0.0f;
    }
    return true;
}

 
static int stub_25(int*) /* RECON: stub 33:67755 */ { int a[40]; a[0] = 0; stub_25(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_25(a); } return x+y+z; }  
bool ControlMap::addTriggerMapping(int triggerId, int secondaryId, InputDeviceFlags device,
                                   InputDeviceAxes axis, bool alternate, float f, float g)
{
    bool first = true;
    if (triggerId != -1)
        first = addTriggerMapping(ATAPositiveHalf, triggerId, device, axis, alternate, f);
    bool second = true;
    if (secondaryId != -1)
        second = addTriggerMapping(ATANegativeHalf, secondaryId, device, axis, alternate, g);
    return first && second;
}

 
 
 
bool ControlMap::axisExists(int axisId) const
{
    std::map<int, AxisRemap*>::const_iterator it = m_axisMappings.find(axisId);
    if (it != m_axisMappings.end())
        return true;
    return false;
}

 
 
bool ControlMap::triggerExists(int triggerId) const
{
    std::map<int, TriggerRemap*>::const_iterator it = m_triggerMappings.find(triggerId);
    if (it == m_triggerMappings.end())
        return false;
    return true;
}

 
 
void ControlMap::addRef()
{
    ++m_refCount;
}

 
 
int ControlMap::getRef()
{
    return m_refCount;
}

 
int ControlMap::release()
{
    int count = m_refCount;
    --count;
    m_refCount = count;

    if (count == 0)
        delete this;                     

    return count;
}

 
 
 
 
void* ControlMap::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ControlMap*>(this);
    if (iid == IID_IControlMap)
        return const_cast<ControlMap*>(this);
    return 0;
}

 
void ControlMap::setName(const std::string& name)
{
    m_name = name;
}

 
 
 
const std::string& ControlMap::getName() const
{
    return m_name;
}

 
 
 
 
void ControlMap::setID(int id)
{
    m_id = id;
}

 
int ControlMap::getID() const
{
    return m_id;
}

 
float ControlMap::povToAxis(IPOVInputDevice* device, AxisMapping& mapping, float deltaTime)
/* RECON: unverified */ {
    bool positive = false;
    bool negative = false;
    const int pov = device->readPOV(static_cast<InputDevicePOVs>(mapping.pov));
    if (pov != -1)
    {
#if DEDICATED && !defined(_MSC_VER)
         
         
        const float angle = ((float)((((((static_cast<float>(pov)))/((100.0f))))*((0.01745329238474369f)))));
#else
        const float angle = (static_cast<float>(pov) / 100.0f) * 0.01745329238474369f;
#endif
        if (mapping.flag24)
        {
#if DEDICATED && !defined(_MSC_VER)
             
             
            const float value = sinf(angle);  
            positive = ((value)>((0.001)));
            negative = (((-0.001))>(value));
#else
            const float value = std::sin(angle);
            positive = value > 0.001;
            negative = value < -0.001;
#endif
        }
        else
        {
#if DEDICATED && !defined(_MSC_VER)
             
            const float value = cosf(angle);  
            positive = (((-0.001))>(value));
            negative = ((value)>((0.001)));
#else
            const float value = std::cos(angle);
            positive = value < -0.001;
            negative = value > 0.001;
#endif
        }
    }
    if (positive)
    {
        mapping.value += deltaTime / m_buttonRiseTime;
        if (mapping.value > 1.0f)
            mapping.value = 1.0f;
    }
    else if (negative)
    {
        mapping.value -= deltaTime / m_buttonRiseTime;
        if (mapping.value < -1.0f)
            mapping.value = -1.0f;
    }
    else
    {
        float sign = 1.0f;
        if (mapping.value <= 0.0f)
            sign = mapping.value >= 0.0f ? 0.0f : -1.0f;
        float magnitude = std::fabs(mapping.value) - deltaTime / m_buttonFallTime;
        if (magnitude < 0.0f)
            magnitude = 0.0f;
        mapping.value = sign * magnitude;
    }
    return mapping.value;
}

 


void ControlMap::removeMapping(unsigned int id)
{
    std::map<int, TriggerRemap*>::iterator trigger;
    trigger = m_triggerMappings.find(id);
    if (trigger != m_triggerMappings.end())
    {
        TriggerRemap* const remap = trigger->second;
        m_triggerMappings.erase(id);
        delete remap;
        return;
    }
    std::map<int, AxisRemap*>::iterator axis;
    axis = m_axisMappings.find(id);
    if (axis != m_axisMappings.end())
    {
        AxisRemap* const remap = axis->second;
        m_axisMappings.erase(id);
        delete remap;
    }
}

 
 
void ControlMap::reset()
{
    std::map<int, TriggerRemap*>::iterator triggerIt;
    for (triggerIt = m_triggerMappings.begin(); triggerIt != m_triggerMappings.end(); triggerIt++)
        delete triggerIt->second;
    m_triggerMappings.clear();

    std::map<int, AxisRemap*>::iterator axisIt;
    for (axisIt = m_axisMappings.begin(); axisIt != m_axisMappings.end(); axisIt++)
        delete axisIt->second;
    m_axisMappings.clear();
    for (std::vector<TriggerMapping*>::size_type i = 0; i < m_unassignedTriggerMappings.size(); ++i)
        delete m_unassignedTriggerMappings[i];
    m_unassignedTriggerMappings.resize(0);
    for (int i = 0; i < IDA_COUNT; ++i)
        m_axisScale[i] = 0.03f;
    m_invertMouse = false;
    m_yawFactor = 1.0f;
    m_pitchFactor = 1.0f;
    m_mouseSensitivity = 1.0f;
    m_keyboardSensitivity = 0.1f;
}

 
 
void ControlMap::reset(int id, bool positive, bool negative, bool alternate)
{
    std::map<int, TriggerRemap*>::iterator t = m_triggerMappings.find(id);
    if (t != m_triggerMappings.end())
    {
        TriggerRemap* remap = t->second;
        TriggerMapping& mapping = alternate ? remap->alternate : remap->primary;
        mapping.reset();
        return;
    }
    std::map<int, AxisRemap*>::iterator a = m_axisMappings.find(id);
    if (a == m_axisMappings.end())
        return;
    AxisRemap* remap = a->second;
    AxisMapping& m = alternate ? remap->alternate : remap->primary;
    if (positive)
    {
        if (negative)
        {
            m.reset();
            return;
        }
        m.positiveKey = 0;
        m.positiveButton = 0;
    }
    else if (negative)
    {
        m.negativeKey = 0;
        m.negativeButton = 0;
    }
    if (m.positiveKey == 0 && m.negativeKey == 0 && m.positiveButton == 0 && m.negativeButton == 0)
    {
        m.axis = 15;
        m.device = 0;
    }
}

 
 
 
bool ControlMap::validate()
{
    char buffer[336];
    return true;
}

 
 
void ControlMap::setButtonRiseTime(float t)
{
    m_buttonRiseTime = t;
}

 
bool ControlMap::axisToTrigger(IAdvancedInputDevice* device, TriggerMapping& mapping)
/* RECON: unverified */ {
    if (mapping.threshold > 0.0f)
        return false;

    const int type = device->getType();
    if (type == IDTGameController)
        return static_cast<IAdvancedInputDevice*>(device)->buttonDown(static_cast<InputDeviceButtons>(mapping.button));
    if (type > IDTGameController)
    {
        if (type != IDTKeyboard)
            return false;
        return static_cast<IKeyboardDevice*>(static_cast<IInputDevice*>(device))
                   ->keyDown(static_cast<InputDeviceKeys>(mapping.key));
    }
    if (type != IDTMouse)
        return false;

    float value = device->readAxis(static_cast<InputDeviceAxes>(mapping.axis), true);
    if (m_invertMouse && mapping.axis == 1)
        value = -value;
     
     
    if (mapping.axisOptions == ATANegativeHalf)
        return 0.0f > value;
    return value > 0.0f;
}

 
 
void ControlMap::setDoubleTapTime(float t)
{
    m_doubleTapTime = t;
}

 
void ControlMap::setButtonFallTime(float t)
{
    m_buttonFallTime = t;
}

 
 
 
 
float ControlMap::getAxisValue(int axisId) const
{
    std::map<int, AxisRemap*>::const_iterator it = m_axisMappings.find(axisId);
    if (it == m_axisMappings.end())
        return 0.0f;

    return it->second->value;            
}

 
 
 
 
bool ControlMap::isAxisValueAnalogue(int axisId) const
{
    std::map<int, AxisRemap*>::const_iterator it = m_axisMappings.find(axisId);
    if (it != m_axisMappings.end())
        return it->second->isAnalogue;
    return false;
}


int ControlMap::getTriggerState(int triggerId) const
{
    std::map<int, TriggerRemap*>::const_iterator it = m_triggerMappings.find(triggerId);
    if (it != m_triggerMappings.end())
        return it->second->state;
    return 0;
}


float ControlMap::getTriggerSampleLatency(int triggerId) const
/* RECON: different 33:42401 */ {
    std::map<int, TriggerRemap*>::const_iterator it = m_triggerMappings.find(triggerId);
    if (it == m_triggerMappings.end())
        return 0.0f;
    const TriggerRemap* remap = it->second;
    const TriggerMapping* mapping = remap->selector ? &remap->primary : &remap->alternate;
    if (mapping->device == IDFMouse)
    {
        IAdvancedInputDevice* const mouse =
            static_cast<IAdvancedInputDevice*>(deviceManager()->getInputDevice(IDFMouse));
        return mouse->buttonPressedSampleLatency(static_cast<InputDeviceButtons>(mapping->button));
    }
    return 0.0f;
}


void ControlMap::update(float deltaTime)
/* RECON: different 33:14765 */ {
    if (!m_axisMappings.empty())
    {
        for (std::map<int, AxisRemap*>::iterator it = m_axisMappings.begin();
             it != m_axisMappings.end(); ++it)
        {
            AxisRemap* const remap = it->second;
            if (!remap->primary.device)                      
                continue;

            remap->value      = resolveAxisMapping(remap->primary, deltaTime);
            remap->isAnalogue = (remap->primary.type == 1);

            if (!remap->alternate.device)
                continue;

            const float alternate = resolveAxisMapping(remap->alternate, deltaTime);
             
            bool takeAlternate = (fabsf(remap->value) < 0.0001f && fabsf(alternate) > 0.0001f);
            if (!takeAlternate)
            {
                 
                IInputDevice* const device = deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(remap->primary.device));
                takeAlternate = !device
                             || !deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(remap->primary.device))->isActive();
            }
            if (takeAlternate)
            {
                remap->isAnalogue = (remap->alternate.type == 1);
                remap->value      = alternate;
            }
        }
    }

    if (!m_triggerMappings.empty())
    {
        for (std::map<int, TriggerRemap*>::iterator it = m_triggerMappings.begin();
             it != m_triggerMappings.end(); ++it)
        {
            TriggerRemap* const remap = it->second;
            if (!remap->primary.device)
                continue;

            remap->state    = resolveTriggerMapping(remap->primary, deltaTime) ? 1 : 0;
            remap->selector = 1;                             

            if (!remap->alternate.device)
                continue;

            const bool alternate = resolveTriggerMapping(remap->alternate, deltaTime);
            if (remap->state || alternate)                   
                remap->state = 1;
        }
    }
}

 


 
float ControlMap::resolveAxisMapping(AxisMapping& mapping, float deltaTime)
/* RECON: different 33:33139 */ {
    float value = 0.0f;
    IInputDevice* const device = deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(mapping.device));
    if (device)
    {
        switch (mapping.type)
        {
        case 1:
            value = axisToAxis(static_cast<IAdvancedInputDevice*>(device), mapping);
            break;
        case 2:
        case 3:
            value = buttonsToAxis(device, mapping, deltaTime);
            break;
        case 4:
            value = povToAxis(static_cast<IPOVInputDevice*>(device), mapping, deltaTime);
            break;
        case 5:
        {
            IInputDevice* const half = deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(mapping.field28));
            if (deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(mapping.field2C)) && half)
                value = buttonsToAxis(device, mapping, deltaTime);
            break;
        }
        default:
            break;
        }
    }
    return mapping.invert ? -value : value;
}


 
bool ControlMap::resolveTriggerMapping(TriggerMapping& mapping, float deltaTime)
/* RECON: different 33:51105 */ {
    IInputDevice* const device = deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(mapping.device));
    if (!device)
        return false;

    if (mapping.type == 1)
    {
        IAdvancedInputDevice* const advanced =
            static_cast<IAdvancedInputDevice*>(device->queryInterface(IID_IAdvancedInputDevice));
        return axisToTrigger(advanced, mapping);
    }
    if (mapping.type >= 1 && mapping.type <= 3)
        return buttonsToTrigger(device, mapping, deltaTime);
    return false;
}


 
float ControlMap::buttonsToAxis(IInputDevice* device, AxisMapping& mapping, float deltaTime)
/* RECON: different 33:54410 */ {
    bool positive;
    bool negative;
    if (mapping.type == 5)
    {
         
         
        IInputDevice* const first  = deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(mapping.field28));
        IInputDevice* const second = deviceManager()->getInputDevice(static_cast<InputDeviceFlags>(mapping.field2C));
        if (mapping.field28 == IDFKeyboard)
            positive = static_cast<IKeyboardDevice*>(first)->keyDown(static_cast<InputDeviceKeys>(mapping.field38));
        else
            positive = static_cast<IAdvancedInputDevice*>(device)->buttonDown(static_cast<InputDeviceButtons>(mapping.field30));
        if (mapping.field2C == IDFKeyboard)
            negative = static_cast<IKeyboardDevice*>(second)->keyDown(static_cast<InputDeviceKeys>(mapping.field34));
        else
            negative = static_cast<IAdvancedInputDevice*>(device)->buttonDown(static_cast<InputDeviceButtons>(mapping.field3C));
    }
    else if (device->getType() != IDTKeyboard)
    {
        positive = static_cast<IAdvancedInputDevice*>(device)->buttonDown(static_cast<InputDeviceButtons>(mapping.positiveButton));
        negative = static_cast<IAdvancedInputDevice*>(device)->buttonDown(static_cast<InputDeviceButtons>(mapping.negativeButton));
    }
    else
    {
        positive = static_cast<IKeyboardDevice*>(device)->keyDown(static_cast<InputDeviceKeys>(mapping.positiveKey));
        negative = static_cast<IKeyboardDevice*>(device)->keyDown(static_cast<InputDeviceKeys>(mapping.negativeKey));
    }

    if (positive)
    {
        mapping.value = mapping.value + deltaTime / m_buttonRiseTime;
        if (mapping.value > 1.0f)
            mapping.value = 1.0f;
        return mapping.value;
    }
    if (negative)
    {
         
        mapping.value = mapping.value - deltaTime / m_buttonRiseTime;
        if (mapping.value < -1.0f)
            mapping.value = -1.0f;
        return mapping.value;
    }

    float sign = 1.0f;
    if (mapping.value <= 0.0f)
        sign = (mapping.value >= 0.0f) ? 0.0f : -1.0f;
    float magnitude = fabsf(mapping.value) - deltaTime / m_buttonFallTime;
    if (magnitude < 0.0f)
        magnitude = 0.0f;
    mapping.value = sign * magnitude;
    return mapping.value;
}

 
bool ControlMap::buttonsToTrigger(IInputDevice* device, TriggerMapping& mapping, float deltaTime)
/* RECON: different 33:39087 */ {
    bool state;
    if (mapping.threshold <= 0.0f)
    {
        if (device->getType() == IDTKeyboard)
            state = static_cast<IKeyboardDevice*>(device)->keyDown(static_cast<InputDeviceKeys>(static_cast<unsigned char>(mapping.key)));
        else
            state = static_cast<IAdvancedInputDevice*>(device)->buttonDown(static_cast<InputDeviceButtons>(mapping.button));
    }
    else if (mapping.threshold >= 10000.0f)
    {
        if (device->getType() == IDTKeyboard)
            state = static_cast<IKeyboardDevice*>(device)->keyPressed(static_cast<InputDeviceKeys>(static_cast<unsigned char>(mapping.key)));
        else
            state = static_cast<IAdvancedInputDevice*>(device)->buttonPressed(static_cast<InputDeviceButtons>(mapping.button));
    }

    else if (mapping.threshold >= 1000.0f)
    {
        if (mapping.doubleTapLatched)
        {
            if (device->getType() == IDTKeyboard)
                state = static_cast<IKeyboardDevice*>(device)->keyDown(static_cast<InputDeviceKeys>(static_cast<unsigned char>(mapping.key)));
            else
                state = static_cast<IAdvancedInputDevice*>(device)->buttonDown(static_cast<InputDeviceButtons>(mapping.button));
        }
        else if (device->getType() == IDTKeyboard)
        {
            if (static_cast<IKeyboardDevice*>(device)->keyPressed(static_cast<InputDeviceKeys>(static_cast<unsigned char>(mapping.key))))
            {
                state = mapping.timer <= m_doubleTapTime;
                mapping.timer = 0.0;
            }
            else
                state = false;
        }
        else
        {
            if (static_cast<IAdvancedInputDevice*>(device)->buttonPressed(static_cast<InputDeviceButtons>(mapping.button)))
            {
                state = mapping.timer <= 0.1f;
                mapping.timer = 0.0;
            }
            else
                state = false;
        }
        mapping.doubleTapLatched = state;
        mapping.timer = mapping.timer + deltaTime;
    }

    else
    {
        if (device->getType() == IDTKeyboard)
        {
            IKeyboardDevice* keyboard = static_cast<IKeyboardDevice*>(device);
            if (keyboard->keyDown(static_cast<InputDeviceKeys>(static_cast<unsigned char>(mapping.key)))
                && (mapping.timer <= 0.0
                    || keyboard->keyPressed(static_cast<InputDeviceKeys>(static_cast<unsigned char>(mapping.key)))))
            {
                state = true;
                mapping.timer = mapping.threshold;
            }
            else
                state = false;
        }
        else
        {
            IAdvancedInputDevice* advanced = static_cast<IAdvancedInputDevice*>(device);
            if (advanced->buttonDown(static_cast<InputDeviceButtons>(mapping.button))
                && (mapping.timer <= 0.0
                    || advanced->buttonPressed(static_cast<InputDeviceButtons>(mapping.button))))
            {
                state = true;
                mapping.timer = mapping.threshold;
            }
            else
                state = false;
        }
        mapping.timer = mapping.timer - deltaTime;
    }
    return state;
}

 
void ControlMap::save(std::ostream& out, bool playerMap)
/* RECON: different 33:64657 */ {
    std::map<int, AxisRemap*>::iterator it;
    std::map<int, TriggerRemap*>::iterator triggerIt;

    if (m_axisMappings.empty() && m_triggerMappings.empty())
        return;

    out << "ControlMap.create " << getName() << std::endl;    

     
    for (it = m_axisMappings.begin();
         it != m_axisMappings.end(); it++)
    {
        const AxisRemap* const remap = it->second;

         
         
        std::ostringstream name;
        if (playerMap)
            name << static_cast<PlayerInputMap>(it->first);
        else
            name << static_cast<GameInputMap>(it->first);

        for (int i = 0; i <= 1; ++i)
        {
            const AxisMapping& mapping = i ? remap->alternate : remap->primary;
            if (mapping.device != IDFNone)
            {
                if (mapping.device == IDFKeyboard)
                {
                    out << "ControlMap.addKeysToAxisMapping " << "c_" << name.str() << " "
                        << static_cast<InputDeviceFlags>(mapping.device) << " "
                        << static_cast<InputDeviceKeys>(mapping.positiveKey) << " "
                        << static_cast<InputDeviceKeys>(mapping.negativeKey) << " "
                        << i << std::endl;
                }
                else if (mapping.type == 1)
                {
                    out << "ControlMap.addAxisToAxisMapping " << "c_" << name.str() << " "
                        << static_cast<InputDeviceFlags>(mapping.device) << " "
                        << static_cast<InputDeviceAxes>(mapping.axis) << " "
                        << mapping.invert << " "
                        << i << std::endl;
                }
                else if (mapping.type == 2)
                {
                    out << "ControlMap.addButtonsToAxisMapping " << "c_" << name.str() << " "
                        << static_cast<InputDeviceFlags>(mapping.device) << " "
                        << static_cast<InputDeviceButtons>(mapping.positiveButton) << " "
                        << static_cast<InputDeviceButtons>(mapping.negativeButton) << " "
                        << i << std::endl;
                }
            }
        }
    }

     
    for (triggerIt = m_triggerMappings.begin();
         triggerIt != m_triggerMappings.end(); triggerIt++)
    {
        const TriggerRemap* const remap = triggerIt->second;

        float repeat = static_cast<IControlMapManager*>(
            static_cast<void*>(controlMapManager))->getRepeatRate(triggerIt->first, playerMap);

        std::ostringstream name;
        if (playerMap)
            name << static_cast<PlayerInputMap>(triggerIt->first);
        else
            name << static_cast<GameInputMap>(triggerIt->first);

        for (int j = 0; j <= 1; ++j)
        {
            const TriggerMapping& mapping = j ? remap->alternate : remap->primary;
            if (mapping.device != IDFNone)
            {
                if (mapping.threshold == 1000.0f)
                    repeat = 1000.0f;

                if (mapping.device == IDFKeyboard)
                {
                    out << "ControlMap.addKeyToTriggerMapping " << "c_" << name.str() << " "
                        << static_cast<InputDeviceFlags>(mapping.device) << " "
                        << static_cast<InputDeviceKeys>(mapping.key) << " "
                        << repeat << " " << j << std::endl;
                }

                else if (mapping.type == 1)
                {
                    out << "ControlMap.addAxisToTriggerMapping "
                        << (mapping.axisOptions == ATANegativeHalf ? "-1 " : "")
                        << "c_" << name.str() << " "
                        << (mapping.axisOptions == ATAPositiveHalf ? "-1 " : "")
                        << static_cast<InputDeviceFlags>(mapping.device) << " "
                        << static_cast<InputDeviceAxes>(mapping.axis) << " "
                        << j << std::endl;
                }
                else if (mapping.type == 2)
                {
                    out << "ControlMap.addButtonToTriggerMapping " << "c_" << name.str() << " "
                        << static_cast<InputDeviceFlags>(mapping.device) << " "
                        << static_cast<InputDeviceButtons>(mapping.button) << " "
                        << repeat << " " << j << std::endl;
                }
            }
        }
    }

     
    for (std::vector<TriggerMapping*>::size_type k = 0; k < m_unassignedTriggerMappings.size(); ++k)
    {
        const TriggerMapping* const mapping = m_unassignedTriggerMappings[k];
        out << "ControlMap.addKeyToTriggerMapping " << "c_PINone "
            << static_cast<InputDeviceFlags>(mapping->device) << " "
            << static_cast<InputDeviceKeys>(mapping->key) << " "
            << 0 << " " << 0 << std::endl;
    }

     
    if (m_invertMouse)
        out << "ControlMap.invertMouse " << m_invertMouse << std::endl;
    if (m_mouseSensitivity != 1.0f)
        out << "ControlMap.mouseSensitivity " << static_cast<double>(m_mouseSensitivity) << std::endl;
    if (m_keyboardSensitivity != 0.1f)
        out << "ControlMap.keyboardSensitivity " << static_cast<double>(m_keyboardSensitivity) << std::endl;
    if (m_yawFactor != 1.0f)
        out << "ControlMap.setYawFactor " << static_cast<double>(m_yawFactor) << std::endl;
    if (m_pitchFactor != 1.0f)
        out << "ControlMap.setPitchFactor " << static_cast<double>(m_pitchFactor) << std::endl;
    for (int axis = 0; axis < IDA_COUNT; ++axis)
    {
        if (m_axisScale[axis] != 0.03f)
            out << "ControlMap.setAxisScale " << axis << " "
                << static_cast<double>(m_axisScale[axis]) << std::endl;
    }

    out << std::endl;    
}

void ControlMap::setAxisScale(InputDeviceAxes axis, float scale)
/* RECON: different 33:50980 */ {
    m_axisScale[axis] = scale;
}

 
float ControlMap::getAxisScale(InputDeviceAxes axis) const
/* RECON: different 33:40609 */ {
    return m_axisScale[axis];
}


void ControlMap::dump(bool playerMap)
/* RECON: different 33:23241 */ {
    std::ostringstream out;
    char buffer[320];
    save(out, playerMap);
}


bool ControlMap::findDuplicate(InputDeviceFlags& device, InputDeviceAxes& axis,
                               InputDeviceButtons& button, InputDeviceKeys& key,
                               DuplicateKeyVector& out)
/* RECON: different 33:43642 */ {
    if (device == 2)                                     
    {
        for (unsigned int i = 0; i < m_unassignedTriggerMappings.size(); ++i)
            if (m_unassignedTriggerMappings[i]->key == key)
                return true;
    }

    for (std::map<int, AxisRemap*>::iterator it = m_axisMappings.begin(); it != m_axisMappings.end(); ++it)
    {
        for (int slot = 0; slot < 2; ++slot)
        {
            const AxisMapping& m = slot != 0 ? it->second->alternate : it->second->primary;
            if (m.device == 0)
                continue;
            if (m.device == 2)
            {
                if (key == 0)
                    continue;
                if (key == m.positiveKey)
                {
                    out.ids.push_back(it->first);
                    out.negative.push_back(false);
                    out.alternate.push_back(slot > 0);
                }
                else if (key == m.negativeKey)
                {
                    out.ids.push_back(it->first);
                    out.negative.push_back(true);
                    out.alternate.push_back(slot > 0);
                }
            }
            else if (device == m.device)
            {
                if (axis != 15 && axis == m.axis)
                {
                    out.ids.push_back(it->first);
                    out.negative.push_back(false);
                    out.alternate.push_back(slot > 0);
                }
                else if (button != 0)
                {
                    if (button == m.positiveButton)
                    {
                        out.ids.push_back(it->first);
                        out.negative.push_back(false);
                        out.alternate.push_back(slot > 0);
                    }
                    else if (button == m.negativeButton)
                    {
                        out.ids.push_back(it->first);
                        out.negative.push_back(true);
                        out.alternate.push_back(slot > 0);
                    }
                }
            }
        }
    }

    for (std::map<int, TriggerRemap*>::iterator it = m_triggerMappings.begin(); it != m_triggerMappings.end(); ++it)
    {
        for (int slot = 0; slot < 2; ++slot)
        {
            const TriggerMapping& m = slot != 0 ? it->second->alternate : it->second->primary;
            if (m.device == 0)
                continue;
            if (m.device == 2)
            {
                if (key != 0 && key == m.key && m.threshold != 1000.0f)
                {
                    out.ids.push_back(it->first);
                    out.negative.push_back(false);
                    out.alternate.push_back(slot > 0);
                }
            }
            else if (m.type == 1)
            {
                if (device == m.device && axis != 15 && axis == m.axis)
                {
                    out.ids.push_back(it->first);
                    out.negative.push_back(false);
                    out.alternate.push_back(slot > 0);
                }
            }
            else if (device == m.device && button != 0 && button == m.button)
            {
                out.ids.push_back(it->first);
                out.negative.push_back(false);
                out.alternate.push_back(slot > 0);
            }
        }
    }
    return out.ids.size() != 0;
}


bool ControlMap::getInputMappedToMouseButton(bool firstButton, PlayerInputMap& out)
/* RECON: different 33:17333 */ {
    std::map<int, AxisRemap*>::iterator axisIt;
    std::map<int, TriggerRemap*>::iterator triggerIt;
    const int mouseButton = firstButton ? 1 : 2;
    const int falconButton = firstButton ? 1 : 8;
    for (axisIt = m_axisMappings.begin(); axisIt != m_axisMappings.end(); axisIt++)
    {
        AxisRemap* remap = axisIt->second;
        for (int slot = 0; slot < 2; ++slot)
        {
            const AxisMapping& mapping = slot ? remap->alternate : remap->primary;
            switch (mapping.device)
            {
            case IDFMouse:
                if (mapping.positiveButton != mouseButton && mapping.negativeButton != mouseButton)
                    break;
                out = static_cast<PlayerInputMap>(axisIt->first);
                return true;
            case IDFFalcon:
                if (mapping.positiveButton != falconButton && mapping.negativeButton != falconButton)
                    break;
                out = static_cast<PlayerInputMap>(axisIt->first);
                return true;
            }
        }
    }
    for (triggerIt = m_triggerMappings.begin(); triggerIt != m_triggerMappings.end(); triggerIt++)
    {
        TriggerRemap* remap = triggerIt->second;
        for (int slot = 0; slot < 2; ++slot)
        {
            const TriggerMapping& mapping = slot ? remap->alternate : remap->primary;
            switch (mapping.device)
            {
            case IDFMouse:
                if (mapping.button != mouseButton)
                    break;
                out = static_cast<PlayerInputMap>(triggerIt->first);
                return true;
            case IDFFalcon:
                if (mapping.button != falconButton)
                    break;
                out = static_cast<PlayerInputMap>(triggerIt->first);
                return true;
            }
        }
    }
    return false;
}

static int stub_60(int*) /* RECON: stub 33:4703 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_60(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_60(a); } return x+y+z; }
float ControlMap::axisToAxis(IAdvancedInputDevice* device, AxisMapping& mapping)
{
    float sign = 1.0f;
    if (m_invertMouse && mapping.device == IDFMouse)
        sign = (mapping.axis == 1) ? -1.0f : 1.0f;

    if (sign < 0.0f)
        device->setInvertAxis(static_cast<InputDeviceAxes>(1), true);
    mapping.value = device->readAxis(static_cast<InputDeviceAxes>(mapping.axis), true);
    if (sign < 0.0f)
        device->setInvertAxis(static_cast<InputDeviceAxes>(1), false);

    if (mapping.device == IDFMouse)
    {
        mapping.value = mapping.value * m_mouseSensitivity;
         
        if (m_yawFactor > m_pitchFactor && !mapping.axis)
            mapping.value = mapping.value * (m_yawFactor / m_pitchFactor);
        if (m_pitchFactor > m_yawFactor && mapping.axis == 1)
            mapping.value = (m_pitchFactor / m_yawFactor) * mapping.value;
    }

    switch (mapping.axisOptions)
    {
    case 0:
        break;
    case ATAPositiveHalf:
        mapping.value = (mapping.value < 0.0f) ? 0.0f : mapping.value;
        return mapping.value;
    case ATANegativeHalf:
        mapping.value = (mapping.value > 0.0f) ? 0.0f : -mapping.value;
        return mapping.value;
    }
     
    return mapping.value;
}

 
void ControlMap::setInvertMouse(bool invert)
{
    m_invertMouse = invert;
}

bool ControlMap::getInvertMouse()
{
    return m_invertMouse;
}


void ControlMap::setMouseSensitivity(float s)
{
    m_mouseSensitivity = s;
}


float ControlMap::getMouseSensitivity()
{
    return m_mouseSensitivity;
}


void ControlMap::setKeyboardSensitivity(float s)
{
    m_keyboardSensitivity = s;
}


float ControlMap::getKeyboardSensitivity()
{
    return m_keyboardSensitivity;
}

 
void ControlMap::setYawFactor(float f)
{
    m_yawFactor = f;
}

 
void ControlMap::setPitchFactor(float f)
{
    m_pitchFactor = f;
}

 
 
 
 
 
 
float ControlMap::getYawFactor()
{
    return m_yawFactor;
}

 
 
float ControlMap::getPitchFactor()
{
    return m_pitchFactor;
}

static int stub_71(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_71(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_71(a); } return x+y+z; }  
IBase* ControlMap::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    ControlMap* self = new ControlMap();             
    void* itf = self->queryInterface(iid);           
    if (itf == 0)
        self->release();                             
    return static_cast<IBase*>(itf);
}

}  
}  
}  

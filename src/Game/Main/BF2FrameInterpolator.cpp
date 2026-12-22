/* RECON: partial 33:1052 */ #line 1 "Game/Main/BF2FrameInterpolator.cpp"
 

#include "BF2FrameInterpolator.h"

#include <cmath>                             
#include <vector>

#if !DEDICATED
#include "BF2Console.h"
#include "BF2Engine.h"
#include "BF2ClientSeams.h"                  
#include "../../Menu/BF2HudManager.h"        
#endif

#include "../../Core/ClassManager.h"
#include "../../Core/Debug.h"                
#include "../../Core/IBase.h"
#include "../../Core/Ids.h"
#include "../../IO/Input/Input.h"            
#include "../../Math/Mat4.h"
#include "../../Math/Quat.h"                 
#include "../../RendMisc/IRenderView.h"      
#include "../../RendMisc/IRenderer.h"
#include "../../Scene/Object/ObjectManager.h"
#include "../../Scene/Object/ObjectPredicator.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../IGameLogic.h"
#include "../Objects/ICameraObject.h"
#include "../Objects/IObject.h"
#include "../Objects/IObjectTemplate.h"
#include "../Objects/IPlayer.h"
#include "../Objects/ISoldier.h"

namespace dice {
namespace hfe {

extern ClassManager* classManager;           
#if !DEDICATED
extern BF2Engine*    bf2Engine;              

namespace io { extern IBase* inputDeviceManager; }    
#endif

namespace {

 
 
 
inline float clampFloat(float value, float low, float high)
/* RECON: unverified */ {
    float result = value;
    if (value >= high) result = high;
    if (result < low) return low;
    return result;
}

 
 
void lerpTranslation(float* out, const float* a, const float* b, float t)
/* RECON: unverified */ {
    out[0] = a[0];
    out[1] = a[1];
    out[2] = a[2];
    out[0] = (b[0] - out[0]) * t + out[0];
    out[1] = (b[1] - out[1]) * t + out[1];
    out[2] = (b[2] - out[2]) * t + out[2];
}

 
#if DEDICATED
const char kSourcePath[] = "Game/Main/BF2FrameInterpolator.cpp";
#else
const char kSourcePath[] = "C:\\dice\\Projects\\BF2Branches\\Patch_1_50\\Code\\BF2\\Game\\Main\\BF2FrameInterpolator.cpp";
#endif

}  

 
 
 
 
BF2FrameInterpolator::BF2FrameInterpolator()
    : m_enabled(true)
    , m_ticks(0)
    , m_fraction(0.0f)
    , m_objects()
    , m_entries()
{
}

#if !DEDICATED
 
 
 
void BF2FrameInterpolator::interpolate(float exactTime, float prevTickTime)
/* RECON: unverified */ {
    if (!m_enabled)
        return;

     
    dx9rend::IRenderer* renderer =
        static_cast<dx9rend::IRenderer*>(classManager->getSingleton("Renderer"));

     
     
    float fraction = 0.0f;
    if (m_ticks > 0)
        fraction = (exactTime - prevTickTime) / (m_ticks * 0.033333335f);    
    fraction = clampFloat(fraction, -0.1f, 1.1f);
    m_fraction = fraction;                               

     
     
    world::IObject* localVehicleRoot = 0;
    world::IPlayer* localPlayer = world::playerManager->getLocalHumanPlayer();
    if (localPlayer)
    {
        world::IObject* vehicle = localPlayer->getVehicle();
        if (vehicle)
            localVehicleRoot = world::getRootParent(vehicle);
    }

     
     
     
    m_objects.resize(0);
    world::ObjectFlagPredicator predicator(world::IObject::OFIsVisible |
                                           world::IObject::OFHasMobilePhysics |
                                           world::IObject::OFIsRootParent);

    dx9rend::IRenderView* view = renderer->getRenderView();

    world::objectManager->getObjectsFromGrid(*view->getFrustumPtr(), m_objects, &predicator,
                                             true, 0.0f, 0.0f);

     
    for (std::vector<world::IObject*>::iterator it = m_objects.begin(); it != m_objects.end(); ++it)
    {
        if (*it != localVehicleRoot)
            interpolateObject(*it, fraction);
    }

    if (!localVehicleRoot)
        return;

     
    if (localVehicleRoot->getTemplate()->getClassID() == world::CID_FreeCameraTemplate)
    {
        world::ICameraObject* camera = localPlayer->getCamera();
        interpolateObject(static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject)),
                          fraction);
        return;
    }

     
     
     
    world::ICameraObject* camera = localPlayer->getCamera();
    world::IObject* cameraObject = static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
    world::IObject* cameraParent = cameraObject->getParent();

    io::IInputDevice* falcon =
        static_cast<io::IInputDeviceManager*>(io::inputDeviceManager)->getInputDevice(io::IDFFalcon);
    const bool falconActive = falcon ? falcon->isActive() : false;

    if (cameraParent
        && cameraParent->getTemplate()->getClassID() == world::CID_SoldierTemplate
        && !falconActive)
    {
        world::ISoldier* soldier =
            static_cast<world::ISoldier*>(cameraParent->queryInterface(world::IID_ISoldier));

         
         
        const bool relative = (cameraParent->getParent() != 0);
        Mat4 transform(relative ? cameraParent->getRelativeTransformation()
                                : cameraParent->getAbsoluteTransformation());

        interpolateObject(localVehicleRoot, fraction);

        if (relative)
        {
            cameraParent->setRelativeTransformation(transform);
        }
        else
        {
             
             
             
            const Mat4& current = cameraParent->getAbsoluteTransformation();
            transform.m[12] = current.m[12];
            transform.m[13] = current.m[13];
            transform.m[14] = current.m[14];
            cameraParent->setAbsoluteTransformation(transform);
        }

         
         
        io::IAdvancedInputDevice* mouse = static_cast<io::IAdvancedInputDevice*>(
            static_cast<io::IInputDeviceManager*>(io::inputDeviceManager)->getInputDevice(io::IDFMouse));

        float deltaX = 0.0f;
        float deltaY = 0.0f;
        if (gameLogic->isServer() || gameLogic->getGameStatus() != 4)
            mouse->peakXYAxis(deltaX, deltaY);

         
        if (bf2Engine->getMenuActive()
            || (bf2Engine->bf2Console && bf2Engine->bf2Console->getConsoleActive())
            || (hudManager && hudManager->hasActiveMenu()))
        {
            deltaX = 0.0f;
            deltaY = 0.0f;
        }

        soldier->increaseSoldierCameraTransformation(deltaX, deltaY);
        return;
    }

     
     
    interpolateObject(world::getRootParent(localVehicleRoot), fraction);
}

#else
 
void BF2FrameInterpolator::setExtrapolateFrame(bool) {}
void BF2FrameInterpolator::interpolateObjectStates(float, float) {}
#endif

 
 
void BF2FrameInterpolator::postRender()
/* RECON: unverified */ {
    for (std::vector<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); ++it)
    {
         
        if (it->object->getParent())
            it->object->setRelativeTransformation(it->transform);
        else
            it->object->setAbsoluteTransformation(it->transform);
    }
    m_entries.resize(0);
}

 
 
 
void BF2FrameInterpolator::update(int ticks)
/* RECON: unverified */ {
    if (!m_enabled)
        return;

    m_ticks = ticks;
    m_objects.resize(0);

    world::IObject* localVehicleRoot = 0;
    world::IPlayer* localPlayer = world::playerManager->getLocalHumanPlayer();    
    if (localPlayer && localPlayer->getVehicle())                        
        localVehicleRoot = world::getRootParent(localPlayer->getVehicle());

    world::ObjectFlagPredicator predicator(world::IObject::OFIsVisible |
                                           world::IObject::OFHasMobilePhysics |
                                           world::IObject::OFIsRootParent);

#if DEDICATED
     
     
    dx9rend::IRenderView* view = 0;
#else
    dx9rend::IRenderer* renderer =
        static_cast<dx9rend::IRenderer*>(classManager->getSingleton("Renderer"));
    dx9rend::IRenderView* view = renderer->getRenderView();
#endif
    if (!view)
        Debug(DebugTypeError, kSourcePath, 83, "") << "no renderview";

    world::objectManager->getObjectsFromGrid(*view->getFrustumPtr(), m_objects, &predicator,
                                             true, 0.0f, 0.0f);          

    for (std::vector<world::IObject*>::iterator it = m_objects.begin(); it != m_objects.end(); ++it)
    {
        if (*it != localVehicleRoot)
            snapshotObject(*it);
    }

    if (localPlayer)
    {
        if (localPlayer->getVehicle()
            && localPlayer->getVehicle()->getTemplate()->getClassID() == world::CID_FreeCameraTemplate)
        {
            world::ICameraObject* camera = localPlayer->getCamera();     
            world::IObject* cameraObject =
                static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
            if (!cameraObject)
                Debug(DebugTypeError, kSourcePath, 109, "") << "no comp for camera";
            snapshotObject(cameraObject);
        }
        else if (localPlayer->getVehicle())                              
        {
            snapshotObject(world::getRootParent(localPlayer->getVehicle()));
        }
    }
}

 
 
 
void BF2FrameInterpolator::snapshotObject(world::IObject* object)
/* RECON: unverified */ {
    for (world::IObject* current = object; current != 0; current = current->getSibling())
    {
        if (!current->getChild() && !current->getSibling() && !current->m_geometry)    
        {
            const unsigned int classId = current->getTemplate()->getClassID();
            if (classId != world::CID_CameraTemplate && classId != world::CID_FreeCameraTemplate)
                return;                                                  
        }

        if (current->getParent())                                        
        {
            if (const_cast<world::IObjectTemplate*>(current->getTemplate())
                    ->queryImplementation(world::CID_RotationalBundleTemplate))
            {
                if (!current->m_interpolationTransformation)
                    current->m_interpolationTransformation = new Mat4(Mat4::getIdentity());
                *current->m_interpolationTransformation = current->getRelativeTransformation();    
            }
        }
        else
        {
            if (!current->m_interpolationTransformation)
                current->m_interpolationTransformation = new Mat4(Mat4::getIdentity());
            *current->m_interpolationTransformation = current->getAbsoluteTransformation();        
        }

        snapshotObject(current->getChild());
    }
}

 
 
 
void BF2FrameInterpolator::interpolateObject(world::IObject* object, float fraction)
/* RECON: unverified */ {
    for (world::IObject* current = object; current != 0; current = current->getSibling())
    {
        const unsigned int classId = current->getTemplate()->getClassID();    
        if (!current->getChild() && !current->getSibling() && !current->m_geometry
            && classId != world::CID_CameraTemplate && classId != world::CID_FreeCameraTemplate)
            return;                                                      

        const Mat4* currentTransform;
        bool eligible = true;
        if (current->getParent())
        {
            currentTransform = &current->getRelativeTransformation();    
            eligible = classId == world::CID_SoldierTemplate
                    || const_cast<world::IObjectTemplate*>(current->getTemplate())
                           ->queryImplementation(world::CID_RotationalBundleTemplate) != 0;
        }
        else
        {
            currentTransform = &current->getAbsoluteTransformation();    
        }

        if (eligible)
        {
            const Mat4* previous = current->m_interpolationTransformation;    
            if (previous && std::fabs(currentTransform->m[13] - previous->m[13]) < 4.0f)    
            {
                Entry entry;                                             
                entry.object = current;
                entry.transform = *currentTransform;
                m_entries.push_back(entry);

                Mat4 out = Mat4::getIdentity();
                Quat from = { 0.0f, 0.0f, 0.0f, 1.0f };
                from.fromMat(*previous);                                 
                Quat to = { 0.0f, 0.0f, 0.0f, 1.0f };
                to.fromMat(*currentTransform);                           
                Quat blended = { 0.0f, 0.0f, 0.0f, 1.0f };
                blended.slerp(from, to, fraction);
                blended.toMat(out);
                lerpTranslation(&out.m[12], &previous->m[12], &currentTransform->m[12], fraction);

                if (current->getParent())
                    current->setRelativeTransformation(out);             
                else
                    current->setAbsoluteTransformation(out);             
            }
        }

        interpolateObject(current->getChild(), fraction);
    }
}

}  
}  
/* RECON: missing 33:27071 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPSt4pairIPN4dice3hfe5world7IObjectENS4_4Mat4EESt6vectorIS9_SaIS9_EEEES9_EvT_SF_RKT0_ */
/* RECON: missing 33:27584 _ZNSt6vectorISt4pairIPN4dice3hfe5world7IObjectENS2_4Mat4EESaIS7_EE5eraseEN9__gnu_cxx17__normal_iteratorIPS7_S9_EESD_ */
/* RECON: missing 33:28251 _ZSt26__uninitialized_fill_n_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairIPN4dice3hfe5world7IObjectENS4_4Mat4EESt6vectorIS9_SaIS9_EEEEjS9_ET_SF_T0_RKT1_12__false_type */
/* RECON: missing 33:38959 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairIPN4dice3hfe5world7IObjectENS4_4Mat4EESt6vectorIS9_SaIS9_EEEESE_ET0_T_SG_SF_12__false_type */
/* RECON: missing 33:39150 _ZSt24__uninitialized_copy_auxIPSt4pairIPN4dice3hfe5world7IObjectENS2_4Mat4EES8_ET0_T_SA_S9_12__false_type */
/* RECON: missing 33:45676 _ZNSt6vectorISt4pairIPN4dice3hfe5world7IObjectENS2_4Mat4EESaIS7_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS7_S9_EEjRKS7_ */
/* RECON: missing 33:57255 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairIPN4dice3hfe5world7IObjectENS4_4Mat4EESt6vectorIS9_SaIS9_EEEESA_ET0_T_SG_SF_12__false_type */
/* RECON: missing 33:59634 _ZNSt6vectorISt4pairIPN4dice3hfe5world7IObjectENS2_4Mat4EESaIS7_EE13_M_insert_auxEN9__gnu_cxx17__normal_iteratorIPS7_S9_EERKS7_ */
/* RECON: missing 33:62377 _ZSt26__uninitialized_fill_n_auxIPSt4pairIPN4dice3hfe5world7IObjectENS2_4Mat4EEjS7_ET_S9_T0_RKT1_12__false_type */

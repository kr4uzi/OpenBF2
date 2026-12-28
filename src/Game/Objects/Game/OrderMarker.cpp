/* RECON: partial 33:1410 */ #line 1 "Game/Objects/Game/OrderMarker.cpp"
 
 
 
#include <iostream>
#include "OrderMarker.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../../Core/Debug.h"
#include "../../../Core/SettingsRepostitory.h"
#include "../../../IO/Network/NetworkManager.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../GameLogic/SquadManager/Squad.h"
#include "../../IGame.h"
#include "../../SingletonServer.h"
#include "../IObject.h"
#include "../IObjectTemplate.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"

namespace dice {
namespace hfe {

namespace world {
extern IBase* heightmapCluster;                          
}

namespace world {

 
 
 
 
OrderMarker::OrderMarker(SquadOrder& order, int markerId)
    : m_object()
    , m_order(&order)
    , m_markerId(markerId)
/* RECON: different 33:15153 33:54110 */ {
    Vec3 touchPosition( 0.0f, 0.0f, 0.0f );

    if (order.targetNetId != 0)
    {
        IObject* const target = io::networkManager->getObject(order.targetNetId);
        touchPosition.x = 0.0f;
        touchPosition.y = 0.0f;
        touchPosition.z = 0.0f;
        SingletonServer::m_iNametagManager->addTouchItem(&order, markerId, target);
        return;
    }

    IObjectTemplate* markerTemplate;
    switch (order.orderId)
    {
        case 4:
            markerTemplate = objectTemplateManager->getTemplate(
                std::string("ordermarker_move"));
            break;
        case 5:
        case 8:
        case 9:
            markerTemplate = objectTemplateManager->getTemplate(
                std::string("ordermarker_attack"));
            break;
        case 6:
        case 7:
            markerTemplate = objectTemplateManager->getTemplate(
                std::string("ordermarker_defend"));
            break;
        default:
             
             
            Debug(DEBUGTYPE_6, "Game/Objects/Game/OrderMarker.cpp", 69)
                << "No valid orderMarker for ordertype " << markerId;
            return;
    }

    IObject* const markerObject = markerTemplate->createObject();

     
    int worldSizeX = 0;
    settings->intGet(std::string("GLSWorldSizeX"), worldSizeX);
    int worldSizeZ = 0;
    settings->intGet(std::string("GLSWorldSizeZ"), worldSizeZ);

    Vec3 requestedPosition(order.points[0].x,
                           order.points[0].y + 1.0f,
                           order.points[0].z);

    const float terrainHeight =
        static_cast<IHeightmapCluster*>(heightmapCluster)->
            getHeightInWorldCoords(requestedPosition);
    const float waterHeight =
        static_cast<IHeightmapCluster*>(heightmapCluster)->
            getWaterLevelInWorldCoords(requestedPosition);
    float surfaceHeight = std::max(terrainHeight, waterHeight);

    IObject* hitObject;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
     
     
    int hitPart;
    ObjectFlagPredicatorEx predicator(0x1000100u, 8u);

    Vec3 markerPosition = requestedPosition;
    if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                     requestedPosition,
                                     Vec3(0.0f, -100.0f, 0.0f), &predicator,
                                     true, false, false, true, 0))
    {
        markerPosition.y = std::max(surfaceHeight, hitPoint.y);
    }
    else
    {
        markerPosition.y = surfaceHeight;
    }

    markerPosition.y += markerObject->getVisualBoundingRadius() * 0.5f;

    Mat4 transform = Mat4::getIdentity();
    setRotationZXY(transform, -90.0f, 0.0f, 0.0f);
    transform.m[12] = markerPosition.x;
    transform.m[13] = markerPosition.y;
    transform.m[14] = markerPosition.z;
    markerObject->setAbsoluteTransformation(transform);
    markerObject->init();
    m_object = markerObject->getWeakPtr();

    const float dx = requestedPosition.x - markerPosition.x;
    const float dy = requestedPosition.y - markerPosition.y;
    const float dz = requestedPosition.z - markerPosition.z;
    if (std::sqrt(dx * dx + dy * dy + dz * dz) >= 1.5f)
    {
        touchPosition = requestedPosition;
    }
    else
    {
        touchPosition = markerPosition;
        touchPosition.y += 1.5f;
    }

    SingletonServer::m_iNametagManager->addTouchItem(&order, markerId, touchPosition);
}

 
OrderMarker::~OrderMarker()
/* RECON: different 33:27776 33:31198 */ {
    IObject* object = m_object.get();
    if (object)
        game->destroyObject(object);

    SingletonServer::m_iNametagManager->removeItem(1, m_order, m_markerId);
}

ObjectFlagPredicatorEx::ObjectFlagPredicatorEx(unsigned int flags,
                                             unsigned int clearFlags)
    : m_flags(flags), m_clearFlags(clearFlags)
{
}

}  
}  
}  

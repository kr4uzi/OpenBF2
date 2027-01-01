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

namespace {

// Matrix made of four rows; each row is cleared before the source is copied row by row.
struct MarkerTransform // [CHOSEN, not recovered] local stand-in for a row-wise Mat4
{
    Vec4 rows[4]; // [CHOSEN, not recovered] the listing shows four cleared rows

    MarkerTransform(const Mat4& source) // [CHOSEN, not recovered] Mat4 copy constructor form of the listing
    /* RECON: unverified */ {
        setRow(&rows[0].x, source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] helper name and form chosen
        setRow(&rows[1].x, source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] helper name and form chosen
        setRow(&rows[2].x, source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] helper name and form chosen
        setRow(&rows[3].x, source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] helper name and form chosen
    }

    static void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] invented helper, loads before stores
    /* RECON: unverified */ {
        row[0] = x; // [CHOSEN, not recovered] part of the invented helper
        row[1] = y; // [CHOSEN, not recovered] part of the invented helper
        row[2] = z; // [CHOSEN, not recovered] part of the invented helper
        row[3] = w; // [CHOSEN, not recovered] part of the invented helper
    }

    Mat4& matrix() /* RECON: unverified */ { return reinterpret_cast<Mat4&>(*this); } // [CHOSEN, not recovered] view as the shared matrix type
};

// Member by member, as Vec2 assigns.
inline void assignVector(Vec3& target, const Vec3& source) // [CHOSEN, not recovered] stand-in for Vec3 operator= form
/* RECON: unverified */ {
    target.x = source.x; // [CHOSEN, not recovered] part of the invented helper
    target.y = source.y; // [CHOSEN, not recovered] part of the invented helper
    target.z = source.z; // [CHOSEN, not recovered] part of the invented helper
}

}

OrderMarker::OrderMarker(SquadOrder& order, int markerId)
    : m_object()
    , m_order(&order)
    , m_markerId(markerId)
{
    Vec3 touchPosition( 0.0f, 0.0f, 0.0f );

    if (order.targetNetId == 0)
    {
        IObjectTemplate* markerTemplate;
        switch (order.orderId) // [CHOSEN, not recovered] form of the switch chosen
        {
            case 4:
                markerTemplate = objectTemplateManager->getTemplate(
                    std::string("ordermarker_move"));
                break;
            case 5:
                markerTemplate = objectTemplateManager->getTemplate(
                    std::string("ordermarker_attack"));
                break;
            case 8: // [CHOSEN, not recovered] own statement per order type chosen
                markerTemplate = objectTemplateManager->getTemplate( // [CHOSEN, not recovered] own statement per order type chosen
                    std::string("ordermarker_attack"));
                break;
            case 9: // [CHOSEN, not recovered] own statement per order type chosen
                markerTemplate = objectTemplateManager->getTemplate( // [CHOSEN, not recovered] own statement per order type chosen
                    std::string("ordermarker_attack"));
                break;
            case 6:
                markerTemplate = objectTemplateManager->getTemplate(
                    std::string("ordermarker_defend"));
                break;
            case 7: // [CHOSEN, not recovered] own statement per order type chosen
                markerTemplate = objectTemplateManager->getTemplate(
                    std::string("ordermarker_defend"));
                break;
            default:
                Debug(DEBUGTYPE_6, "Game/Objects/Game/OrderMarker.cpp", 69).getStream()
                    << "No valid orderMarker for ordertype " << markerId;
                return;
        }

        IObject* const markerObject = markerTemplate->createObject();

        const int worldSizeX = settings->intGet(std::string("GLSWorldSizeX"), 0); // [CHOSEN, not recovered] listing leaves the result unused
        const int worldSizeZ = settings->intGet(std::string("GLSWorldSizeZ"), 0); // [CHOSEN, not recovered] listing leaves the result unused

        float touchHeight = 1.5f; // [CHOSEN, not recovered] local and its place chosen
        Vec3 requestedPosition(order.points[0].x,
                               order.points[0].y,
                               order.points[0].z);
        requestedPosition.y += 1.0f; // [CHOSEN, not recovered] value hidden in listing, earlier value kept

        const float terrainHeight =
            static_cast<IHeightmapCluster*>(heightmapCluster)->
                getHeightInWorldCoords(requestedPosition);
        const float waterHeight =
            static_cast<IHeightmapCluster*>(heightmapCluster)->
                getWaterLevelInWorldCoords(requestedPosition);
        const float surfaceHeight =
            waterHeight > terrainHeight ? waterHeight : terrainHeight;

        IObject* hitObject;
        Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
        Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
        int hitPart;
        ObjectFlagPredicatorEx predicator(0x1000100u, 8u);

        Vec3 markerPosition = requestedPosition;
        if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         requestedPosition,
                                         Vec3(0.0f, -100.0f, 0.0f), &predicator, // [CHOSEN, not recovered] value -100.0f not confirmed by listing
                                         true, false, false, true, 0))
        {
            markerPosition.y =
                hitPoint.y > surfaceHeight ? hitPoint.y : surfaceHeight;
        }
        else
        {
            markerPosition.y = surfaceHeight;
        }

        markerPosition.y += markerObject->getVisualBoundingRadius() * 0.5f; // [CHOSEN, not recovered] form of the expression chosen

        MarkerTransform transform(Mat4::getIdentity()); // [CHOSEN, not recovered] local stand-in for a row-wise Mat4
        Vec3 rotation( 0.0f, 0.0f, 90.0f ); // [CHOSEN, not recovered] value 90.0f not confirmed by listing
        const float angleZ = -rotation.z; // [CHOSEN, not recovered] local chosen, negated before the call
        const float angleX = -rotation.x; // [CHOSEN, not recovered] local chosen, negated before the call
        const float angleY = -rotation.y; // [CHOSEN, not recovered] local chosen, negated before the call
        setRotationZXY(transform.matrix(), angleZ, angleX, angleY);
        transform.matrix().m[12] = markerPosition.x;
        transform.matrix().m[13] = markerPosition.y;
        transform.matrix().m[14] = markerPosition.z;
        markerObject->setAbsoluteTransformation(transform.matrix());
        markerObject->init();
        m_object = markerObject->getWeakPtr();

        const Vec3 difference(requestedPosition.x - markerPosition.x,
                              requestedPosition.y - markerPosition.y,
                              requestedPosition.z - markerPosition.z);
        if (std::sqrt(difference.x * difference.x + difference.y * difference.y
                      + difference.z * difference.z) < touchHeight) // [CHOSEN, not recovered] value hidden, same local as below chosen
        {
            assignVector(touchPosition, Vec3(markerPosition.x, // [CHOSEN, not recovered] stand-in for Vec3 operator= form
                                             markerPosition.y + touchHeight,
                                             markerPosition.z));
        }
        else
        {
            assignVector(touchPosition, requestedPosition); // [CHOSEN, not recovered] stand-in for Vec3 operator= form
        }

        SingletonServer::m_iNametagManager->addTouchItem(&order, markerId, touchPosition);
    }
    else
    {
        IObject* const target = io::networkManager->getObject(order.targetNetId);
        assignVector(touchPosition, Vec3(0.0f, 0.0f, 0.0f)); // [CHOSEN, not recovered] stand-in for Vec3 operator= form
        SingletonServer::m_iNametagManager->addTouchItem(&order, markerId, target);
    }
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

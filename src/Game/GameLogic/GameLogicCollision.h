#line 1 "Game/GameLogic/GameLogicCollision.h"
 
 
 
 
 

#ifndef GAME_GAMELOGIC_GAMELOGICCOLLISION_H      
#define GAME_GAMELOGIC_GAMELOGICCOLLISION_H

#include "../../Math/Mat4.h"
#include "../../Math/Vec3.h"
#include "../IGameLogic.h"                  

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IPlayer;
class IArmorGLComp;
class IObjectTemplate;

 
 
 
 
float getMassMod(IObject* other, IObject* self);

class GameLogicCollision
{
public:
     
     
     
    
#ifndef ENUMDEF_GLCollisionType
#define ENUMDEF_GLCollisionType
enum GLCollisionType
    {
        GLCT_ObjectVsSoldier = 0,       
        GLCT_ObjectVsObject  = 1,
        GLCT_LandOrWater     = 2,
        GLCT_Type3           = 3,       
        GLCT_Type4           = 4        
    };
#endif


     
     
    struct CollisionLog
    {
        bool  enabled;                  
        bool  showObjectNames;          
        bool  showMaterialNames;        
        float minDamage;                
        bool  showZeroDamage;           
        bool  enableType1;              
        bool  enableType2;              
        bool  enableType3;              
        bool  enableType4;              
        bool  detailed;                 
        bool  byte0E;                   
        bool  byte0F;                   
        bool  suppressRepeats;          
                                        
        int   lastOwnMaterial;          
        int   lastOtherMaterial;        

         
         
        void report(GLCollisionType type, IObject* self, IObject* other, int ownMaterial,
                    int otherMaterial, float total, float constant, float angle, float speed,
                    float material, float mass);
    };

     
     
     
     
    static void serverHandleCollisionLandOrWater(IObject* other, IObject* self, const Vec3& speed,
                                                 const Vec3& normal, const Vec3& relative,
                                                 int surfaceMaterial, int ownMaterial);
     
     
     
    static void serverHandleCollisionObjectVsObject(IObject* other, IObject* self, const Vec3& speed,
                                                    const Vec3& normal, const Vec3& relative,
                                                    int otherMaterial, int ownMaterial);
     
     
    static void serverHandleCollisionObjectVsSoldier(IObject* other, IObject* self, const Vec3& speed,
                                                     const Vec3& normal, const Vec3& relative,
                                                     int otherMaterial, int ownMaterial);

     
     
    static bool serverHandleCollisionForProjectile(IObject* projectile, IObject* hitObject,
                                                   const Vec3& velocity, const Vec3& normal,
                                                   const Vec3& collisionOffset, int materialA,
                                                   int materialB, CollisionFaceInfo* faceA,
                                                   CollisionFaceInfo* faceB);

     
     
    static bool serverHandleCollisionForReplenisher(bool, IObject*, IObject*, const Vec3&,
                                                    const Vec3&, const Vec3&, int, int);
    static bool serverHandleCollisionForResurrecter(IObject*, IObject*, float, float, const Vec3&,
                                                    const Vec3&, const Vec3&, int, int);
    static void doProjectileImpact(int, int, MaterialCollisionType, const Vec3&, const Vec3&,
                                   const Vec3&, IProjectileObject*, IObject*, IObject*,
                                   IArmorGLComp*, bool, CollisionFaceInfo*);

     
     
     
     
    static void doImpact(int, int, MaterialCollisionType, const Vec3&, const Vec3&, const Vec3&,
                         IObject*, IObject*, IProjectileObject*, CollisionFaceInfo*, Vec3, bool);

     
     
    static IObject* playCollisionEffect(Vec3 position, const IObjectTemplate* effectTemplate,
                                        Vec3 up, Vec3 normal);
     
     
    static IObject* playCollisionEffect(const IObjectTemplate* effectTemplate, const Mat4& transform);

     
     
     
     
    static bool calculateCollisionType(const Vec3& speed, const Vec3& normal, int materialA,
                                       int materialB, float& out);

     
     
     
     
    static void getAttackPlayer(const IObject* other, const IObject* self, const Vec3& speed,
                                IPlayer*& player, int& team);

    static Mat4 m_effectTransformation;       
                                              
     
     
     
    static const Mat4& getCollisionEffectTransformation(const Vec3& position, const Vec3& up,
                                                       const Vec3& normal);
};

}  
}  
}  

#endif  

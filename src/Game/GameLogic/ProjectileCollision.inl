/* RECON: partial */ #line 1 "Game/GameLogic/ProjectileCollision.inl"
 

(void)faceA;
const __typeof__(projectile_collision_arithmetic::prepare(velocity,normal)) prepared = projectile_collision_arithmetic::prepare(velocity,normal);
Vec3 unitVelocity=prepared.direction;
const float impactCos=prepared.incidence;
bool playImpact=prepared.impact,damaged=false;
IObject* const root=getRootParent(projectile);
IProjectileObject* proj=0;
if(root)proj=static_cast<IProjectileObject*>(root->queryInterface(IID_IProjectileObject));
GenericProjectile* const gp=static_cast<GenericProjectile*>(proj);
const Vec3& rootPosition=root->getAbsolutePosition();
const Vec3 contact=collision_direction_arithmetic::contact(collisionOffset,rootPosition);
const unsigned tick=WorldPref::getTickCount();
if(tick-gp->getPlayedImpactEffectAtTick()<=10u)playImpact=false;
float ricochetFraction=0;
int collisionType=1;
bool queryType=hitObject && hitObject!=projectile;
if(!queryType)
/* RECON: unverified */ {
    const float speed=projectile_collision_arithmetic::detonationSpeed(velocity);
    const float minimum=gp->getMinDetonationSpeed();
    queryType=!(((minimum))>((speed)));
}
if(queryType)
/* RECON: unverified */ {
    collisionType=gp->getDefaultCollisionType(materialB);
    if(!collisionType)collisionType=calculateCollisionType(normal,unitVelocity,materialA,materialB,ricochetFraction)?1:0;
}
if(hitObject)
/* RECON: unverified */ {
    IArmorGLComp* const armor=findArmor(hitObject);
    if(armor)
    {
        if(root==getRootParent(hitObject))return false;
        const float baseDamage=gp->getDamage(contact);
        const float angle=armor->getAngleMod();
        const float term=projectile_collision_arithmetic::angleTerm(angle,impactCos,*g_damageAngleModChoke);
        const float modifier=materials()->getDamageMod(materialA,materialB);
        const float damage=projectile_collision_arithmetic::damage(modifier,term,baseDamage);
        if((((damage))>((.0099999998f))))
        {
            const bool canTK=gp->canTK();
            const Vec3 damageDirection=unitVelocity;
            const Vec3 startPos=gp->getStartPos();
            IObject* launcherVehicle=gp->getLauncherVehicle();
            IObject* launcherWeapon=gp->getLauncherWeapon();
            const int team=gp->getTeam();
            __typeof__(gp->getAssistPlayers()) assists = gp->getAssistPlayers();
            IPlayer* const owner=gp->getPlayer();
            IObject* const target=armor->getObject();
            IGameLogic* const logic=gameLogic;
            damaged=logic->giveDamage(target,damage,owner,assists,projectile,team,
                launcherWeapon,launcherVehicle,startPos,damageDirection,materialB,true,canTK,false);
        }
    }
    if(playImpact)
    {
        gp->setPlayedImpactEffectAtTick(tick);
        doProjectileImpact(materialA,materialB,static_cast<MaterialCollisionType>(collisionType),
            contact,normal,unitVelocity,proj,projectile,hitObject,armor,damaged,faceB);
    }
    ai::IBFCollisionHandler* const collision=static_cast<ai::IBFCollisionHandler*>(ai::CommonSingletonServer::m_iBFCollisionHandler);
    if(collision)
        collision->handleCollision(projectile,hitObject,contact);
}
else
{
    if(playImpact)
    /* RECON: unverified */ {
        gp->setPlayedImpactEffectAtTick(tick);
        doProjectileImpact(materialA,materialB,static_cast<MaterialCollisionType>(collisionType),
            contact,normal,unitVelocity,proj,projectile,0,0,false,faceB);
    }
    ai::IBFCollisionHandler* const collision=static_cast<ai::IBFCollisionHandler*>(ai::CommonSingletonServer::m_iBFCollisionHandler);
    if(collision)
    /* RECON: unverified */ {
        IPlayer* const owner=gp->getPlayer();
        const int ownerId=owner?owner->getId():-1;
        collision->handleProjectileMiss(ownerId,projectile,projectile->getObjectId(),contact);
    }
}
if(collisionType==1)
    gp->ricochet(collisionOffset,velocity,normal,((float)((((1))-((ricochetFraction))))));
else if(!collisionType)
    gp->penetrate(hitObject,collisionOffset,materialA,materialB,((float)((((1))-((ricochetFraction))))));
IPlayer* const owner=getPlayer(gp->getPlayer());
IArmorGLComp* const hitArmor=hitObject?findArmor(hitObject):0;
if(hitArmor && owner && damaged)
/* RECON: unverified */ {
    IPlayerControlObject* const pco=findPco(getRootParent(hitArmor->getObject()));
    if(pco)
    {
        const int team=pco->getTeam();
        const int ownerTeam=owner->getTeam();
        if(team==ownerTeam || !pco->getTeam())damaged=false;
        IObject* const hitRoot=getRootParent(hitObject);
        if(hitRoot)
        {
            ISoldier* const soldier=static_cast<ISoldier*>(hitRoot->queryInterface(IID_ISoldier));
            if(soldier)
            {
                IPlayer* const victim=soldier->getOccupingPlayer();
                if(victim)
                {
                    if(!victim->getIsAlive())return false;
                    if(victim->getIsManDown())
                    {
                        const unsigned downTick=victim->getManDownAtTick();
                        if(downTick!=WorldPref::getTickCount())return false;
                    }
                }
            }
        }
    }
}
return damaged;

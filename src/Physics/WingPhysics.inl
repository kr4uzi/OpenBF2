/* RECON: partial */ #line 1 "Physics/WingPhysics.inl"
 
 
    using namespace wing_arithmetic;
    if (m_template->m_startDelay>0) /* RECON: unverified */ {
        if (m_startTick==-1) {
            const unsigned tick=WorldPref::getTickCount();
            const __typeof__(((long long)((((30))*((m_template->m_startDelay)))))) delay = ((long long)((((30))*((m_template->m_startDelay)))));
            const unsigned deadline=tick+static_cast<unsigned>(delay);
            std::memcpy(&m_startTick,&deadline,sizeof(deadline));
            return;
        }
        if (static_cast<unsigned>(m_startTick)>static_cast<unsigned>(WorldPref::getTickCount())) return;
    }
    if (IPhysicsNode* root=getRootNode()) setSleepiness(root->getSleepiness());
    if (getIsSleeping()) return;

    const WingTemplate* const scaleTemplate=static_cast<const Wing*>(m_object2)->m_template;
    const float liftScale=((float)((((scaleTemplate->m_flapLift))+((scaleTemplate->m_wingLift)))));
    const float scale=((float)((((((static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity()))*((liftScale))))/((-9.8199997f)))));
    const float* const tm=getTopFixParent()->getAbsoluteTransformation().m;
    const float* const rm=getRelativeTransformation().m;
    const Vector local={(((m_template->m_positionOffset.x))+((rm[12]))),
        (((m_template->m_positionOffset.y))+((rm[13]))),(((m_template->m_positionOffset.z))+((rm[14])))};
    stored(local);
    const Vec3 offset(
        ((float)((((((((tm[4]))*(local.y)))+((((tm[0]))*(local.x)))))+((((tm[8]))*(local.z)))))),
        ((float)((((((tm[9]))*(local.z)))+((((((tm[5]))*(local.y)))+((((tm[1]))*(local.x)))))))),
        ((float)(((((local.z)*((tm[10]))))+(((((local.y)*((tm[6]))))+(((local.x)*((tm[2]))))))))));
    const Vec3& parentPosition=getObject()->getParent()->getAbsolutePosition();
    const Vec3 at(((float)((((parentPosition.x))+((offset.x))))),((float)((((parentPosition.y))+((offset.y))))),
        ((float)((((parentPosition.z))+((offset.z))))));
    const float water=(static_cast<IHeightmapCluster*>(heightmapCluster)->getWaterLevelInWorldCoords(at.x,at.z));
    const bool underwater=((water)>((at.y)));
    Vec3 airflow;
    if (!underwater) /* RECON: unverified */ {
        const Vec3& tangent=getTangentSpeed(at);
        const Vec3 wind=static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getWind();
        airflow=stored(difference(tangent,wind));
    } else airflow=getTangentSpeed(at);

    const Vec3 up(m_matrix.m[4],m_matrix.m[5],m_matrix.m[6]);
    const Vec3& forward=*reinterpret_cast<const Vec3*>(m_matrix.m+8);
    const float lift=calculateLift(airflow,forward,up,scale);
    float force;
    if (underwater) force=((lift)*((*g_phyWingWaterMod)));
    else {
         
        const float savedLift=((float)(lift));
        float altitude=(((at.y))/((static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getAirDensityZeroAtHeight())));
        if (((altitude)>((1)))) altitude=(1);
        if (((altitude)<((0)))) altitude=(0);
        force=(((((1))-(altitude)))*((savedLift)));
    }
    if (((force)>((200)))) force=(200);
    if (((force)<((-200)))) force=(-200);
    const float along=-force,zero=(0);
    const Vec3 acceleration(
        ((float)((((((((m_matrix.m[4]))*(along)))+((((m_matrix.m[0]))*(zero)))))+((((m_matrix.m[8]))*(zero)))))),
        ((float)((((((((m_matrix.m[5]))*(along)))+((((m_matrix.m[1]))*(zero)))))+((((m_matrix.m[9]))*(zero)))))),
        ((float)((((((((m_matrix.m[2]))*(zero)))+(((along)*((m_matrix.m[6]))))))+(((zero)*((m_matrix.m[10]))))))));
    getTopFixParent()->addAccelerationAtAbsolutePosition(at,acceleration);
    if (!m_template->m_liftRegulated) return;

    const float speed=root(squaredXYZ(load(airflow)));
    const Vec3 along3(((float)((((tm[8]))*(speed)))),((float)((((tm[9]))*(speed)))),((float)(((speed)*((tm[10]))))));
     
    const Vec3& currentUp=*reinterpret_cast<const Vec3*>(m_matrix.m+4);
    const float regulated=((float)(calculateLift(along3,forward,currentUp,scale)));
    const WingTemplate* const ratioTemplate=m_template;
    const float neutral=static_cast<Wing*>(m_object)->calculateNeutralLift(along3,-m_template->m_pitchOffset,scale);
    float value=((neutral)*((ratioTemplate->m_wingToRegulatorRatio)));
    value=((value)+((regulated)));
    const float saved=((float)(-((value)+((m_template->m_regulateToLift)))));
    value=(((((static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity()))*((saved))))/((-9.8199997f)));
    if (((value)>((1)))) value=(1);
    if (((value)<((-1)))) value=(-1);
    static_cast<Wing*>(m_object)->m_liftRegulator=((float)(value));

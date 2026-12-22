/* RECON: partial */ #line 1 "Game/Objects/Game/EnginePhysics.inl"
 
 
    using namespace response_arithmetic;
    (void)dt;
    typedef object_detail::LayoutAccess L;
    if ((L::flags(getRootParent(this))&1u)!=0) return;
    IPhysicsNode* const physicsNode=static_cast<IPhysicsNode*>(L::physicsNode(getRootParent(this)));
    if (!physicsNode) return;
    if ((m_template->getEngineType()&1)!=0) /* RECON: unverified */ {
        const Vec3 position=getAbsolutePosition();
        const float water=(static_cast<IHeightmapCluster*>(heightmapCluster)->getWaterLevelInWorldCoords(position.x,position.z));
        bool skip=false;
        if (!((water)>((position.y)))) {
            if ((m_template->getEngineType()&8)!=0 && std::fabs(m_input)>0.02f) { m_input=1; skip=true; }
        } else if ((m_template->getEngineType()&8)==0) { m_input=0; skip=true; }
        if (!skip) {
            if ((m_template->getEngineType()&0x20)!=0) {
                const Mat4& t=getAbsoluteTransformation();
                Vec3 forward(t.m[8],t.m[9],t.m[10]);
                Vec3 air=physicsNode->getTangentSpeed(position);
                if (m_template->getPureRotational()) {
                    const float retained=((float)((((1))-((m_template->m_airFlowAffect)))));
                    const Vec3& speed=physicsNode->getPositionalSpeed();
                    air=stored(minus(load(air),times(load(speed),(retained))));
                }
                float force=((float)((((0))+(((((dot(load(forward),load(air)))*(-(((std::fabs(m_currentAngle)))+((1))))))/((m_template->m_noPropellerEffectAtSpeed)))))));
                force=((float)(((((forceIntoEngine(0))*((m_currentAngle))))+((force)))));
                forward.y=((float)(((getAirDensity(position.y))*((forward.y)))));
                const Vec3& velocity=physicsNode->getPositionalSpeed();
                const Vec3 horizontal(velocity.x,0,velocity.z);
                const float horizontalLength=root(squaredXYZ(load(horizontal)));
                 
                float ratio=((horizontalLength)/((m_template->m_noEffectAtPerpSpeed)));
                if (!(((1))>(ratio))) ratio=(1);
                if (!((ratio)>((0)))) ratio=(0);
                float attenuated=(((((1))-(ratio)))*((force)));
                force=((float)(attenuated));
                if (m_input<FLT_EPSILON) {
                    force=((float)(((attenuated)*((0.05f)))));
                    const Vec3& speed=physicsNode->getPositionalSpeed();
                    const Mat4& nodeTransform=physicsNode->getAbsoluteTransformation();
                    const Vec3 side(nodeTransform.m[4],nodeTransform.m[5],nodeTransform.m[6]);
                    const float sideways=dot(load(side),load(speed));
                    if (m_template->m_spinWhenNoEngineInAir>FLT_EPSILON && std::fabs(((float)(sideways)))>3)
                        force=((float)(((((sideways)*((m_template->m_spinWhenNoEngineInAir))))+((force)))));
                }
                if (m_template->getPureRotational()) {
                    const float half=(((force))*((0.5f)));
                    force=((float)(half));
                    const Vec3 first(((float)(((half)*((forward.x))))),((float)((((force))*((forward.y))))),((float)((((force))*((forward.z))))));
                    physicsNode->addAccelerationAtAbsolutePosition(position,first);
                    const Vec3 opposite=stored(times(load(forward),-(force)));
                    const Vec3& centre1=physicsNode->getAbsolutePosition();
                    const Vec3& centre2=physicsNode->getAbsolutePosition();
                    const Vec3 at=stored(minus(plus(load(centre2),load(centre1)),load(position)));
                    physicsNode->addAccelerationAtAbsolutePosition(at,opposite);
                } else {
                    if (force<*g_forceRegLimit && m_template->m_horizontalDampAngle>0) {
                        const Vec3& speed3=physicsNode->getPositionalSpeed();
                        const Vec3 horizontal(speed3.x,0,speed3.z);
                        const float maximum=m_template->m_dampHorizontalVel;
                        const float speed=root(squaredXYZ(load(horizontal)));
                        if ((((maximum))>(speed))) {
                            if (((speed)>((0.01f)))) {
                                const Vector direction=times(load(horizontal),(((1))/(speed)));
                                stored(direction);
                                const float factor=(m_template->m_dampHorizontalVelFactor);
                                float damping=((factor)*(speed));
                                const float half=(((maximum))*((0.5f)));
                                if (((speed)>(half))) damping=((damping)-(((((speed)-(half)))*(((factor)+(factor))))));
                                const Vec3 acceleration=stored(times(direction,damping));
                                physicsNode->addAccelerationAtAbsolutePosition(position,acceleration);
                            }
                            const float limit=((float)((((0.017453292f))*((m_template->m_horizontalDampAngle)))));
                            float up=physicsNode->getAbsoluteTransformation().m[5];
                            if (up<0) up=0;
                            else if (up>1) up=1;
                            const float angle=acosf(up);  
                            if ((((limit))>(angle))) {
                                const float phaseInput=((float)((((((((1.5707964f))/((limit))))/((m_template->m_horizontalDampAngleFactor))))*(angle))));
                                const float phase=::fmodf(phaseInput,6.2831855f);
                                forward.x=((float)(((sinf(phase))*((forward.x)))));  
                                forward.z=((float)(((sinf(phase))*((forward.z)))));  
                            }
                        }
                    }
                    const Vec3 acceleration=stored(times(load(forward),(force)));
                    physicsNode->addAccelerationAtAbsolutePosition(position,acceleration);
                    if (m_input>FLT_EPSILON) {
                        forward.y=0;
                        const float extra=(((((m_template->getHorizontalSpeedMagnifier()))-((1))))*((force)));
                        const Vec3 acceleration=stored(times(load(forward),extra));
                        physicsNode->addAccelerationAtRelativePosition(Vec3::getZero(),acceleration);
                    }
                }
            } else {
                const Mat4& t=getAbsoluteTransformation();
                Vec3 forward(t.m[8],t.m[9],t.m[10]);
                const float density=((float)(getAirDensity(position.y)));
                const float projection=dot(load(forward),load(physicsNode->getPositionalSpeed()));
                const float liveScalar=engine_arithmetic::propellerScalar(m_input,density,projection,m_template->m_noPropellerEffectAtSpeed);
                const float scalar=((float)(liveScalar));
                feedbackLoop(stored(times(load(forward),liveScalar)),forward);
                const Mat4& updated=getAbsoluteTransformation();
                forward=Vec3(updated.m[8],updated.m[9],updated.m[10]);
                const float amount=(((getCurrentRatio()))*((scalar)));
                Vec3 acceleration=stored(times(load(forward),amount));
                IPlayerControlObject* const pco=findParentPlayerControlObject(this);
                if (pco && pco->getIsSprinting()) acceleration=stored(times(load(acceleration),(pco->getSprintFactor())));
                physicsNode->addAccelerationAtAbsolutePosition(position,acceleration);
            }
        }
    }
    if (m_template->getEngineType()==2 || m_template->getEngineType()==9) /* RECON: unverified */ {
        IPlayerControlObject* const pco=findParentPlayerControlObject(this);
        if (!pco || !pco->getIsSprinting()) return;
        IPhysicsNode* const node=static_cast<IPhysicsNode*>(L::physicsNode(getRootParent(this)));
        if (!node) return;
        const Mat4& t=getAbsoluteTransformation();
        Vec3 force(t.m[8],t.m[9],t.m[10]);
        float dampen=0;
        switch (m_gear) {
            case 1: dampen=m_template->m_sprintGear1Dampen; break;
            case 2: dampen=m_template->m_sprintGear2Dampen; break;
            case 3: dampen=m_template->m_sprintGear3Dampen; break;
            case 4: dampen=m_template->m_sprintGear4Dampen; break;
            case 5: dampen=m_template->m_sprintGear5Dampen; break;
        }
        force=stored(times(load(force),dampen>0 ? (((12))/((dampen))) : (0)));
        force=stored(times(load(force),(pco->getSprintFactor())));
        if (m_gear==m_template->m_numberOfGears) {
            float input=m_input;
            if (input<0) input=0;
            else if (input>1) input=1;
            force=stored(times(load(force),1-input));
        }
        float modifier=1;
        ICollisionMesh* const mesh=static_cast<ICollisionMesh*>(L::collisionMesh(getRootParent(this)));
        if (mesh && mesh->hasLod(1)) {
            const LocalBoundingBox* const box=mesh->getBoundingBox(1);
            const bool terrain=m_template->getEngineType()==2;
            const Vec3& z=getAbsolutePosition();
            const Vec3& x=getAbsolutePosition();
            IHeightmapCluster* const heights=static_cast<IHeightmapCluster*>(heightmapCluster);
            const float surface=terrain ? ((float)(heights->getHeightInWorldCoords(x.x,z.z))) : heights->getWaterLevelInWorldCoords(x.x,z.z);
            const Vec3& position=getRootParent(this)->getAbsolutePosition();
            if ((((((((box->m_min.y))+((position.y))))-((0.25f))))>((surface))))
                modifier=m_template->m_dampenSprintRotationalForceInAirMod;
        }
        node->addPositionalAccelerationToRootParent(force);
        const Vec3 rotation=stored(times(load(force),(modifier)));
        node->addRotationalAccelerationAtAbsolutePosition(getAbsolutePosition(),rotation);
    }

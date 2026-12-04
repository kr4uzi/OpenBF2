// [INFERRED] Source fragment of ResponsePhysics.cpp, not a separate retail TU.
// ELF 0836C3D0..0836E14F; included only in the native dedicated body.
    using namespace response_arithmetic;
    typedef object_detail::LayoutAccess L;
    static float lat_lim=1;
    if (!m_enabled || L::objectTemplate(m_object)->getClassID()!=CID_SpringTemplate) return;
    EngineBase* const engine=static_cast<EngineBase*>(static_cast<Spring*>(m_object)->getEngine());
    if (engine && (engine->getEngineType()&0x80)!=0) { addFrictionNew(node); return; }
    Vec3 force{0,0,0},relative{0,0,0};
    if ((getPermanentGrip()&0x80)!=0) return;
    if (!m_contactCount || !getPermanentGrip()) { m_grip=1; return; }
    IPhysicsNode* const rootNode=node->getRootNode();
    getRootResponse();
    Vec3 speed=m_averageSpeed;
    const Real speedY=add(div(wide(static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity()),wide(30)),wide(speed.y));
    speed.y=store(speedY);
    const Vec3 normalPart=stored(projectOn({wide(speed.x),speedY,wide(speed.z)},load(m_averageNormal)));
    const Vec3 tangent=stored(difference(speed,normalPart));
    IObject* const parent=L::parent(m_object);
    const Mat4& transform=parent ? parent->getAbsoluteTransformation() : m_object->getAbsoluteTransformation();
    const Vec3 forward{transform.m[8],transform.m[9],transform.m[10]};
    if (m_averageResistance>0) {
        const Vec3 drag=stored(times(load(tangent),-wide(m_averageResistance)));
        rootNode->addAccelerationAtRelativePosition(Vec3::getZero(),drag);
    }
    float drive=0;
    const unsigned char grip=m_grip;
    bool haveForce=true;
    if ((grip&8)!=0) {
        if (!engine) haveForce=false;
        else if ((engine->getEngineType()&0x40)!=0) {
            const float spin=static_cast<PhysicsSpring*>(L::physicsNode(m_object))->m_wheelSpin;
            Vec3 np=stored(projectOn(load(forward),load(m_averageNormal)));
            for (float* p : {&np.x,&np.y,&np.z}) if (std::fabs(*p)<0.001f) *p=0;
            Vec3 dir=snappedDifference(forward,np);
            normalize(dir);
            force=stored(times(load(dir),wide(spin)));
            Real slope=greaterEqual(wide(spin),wide(0)) ? wide(dir.y) : -wide(dir.y);
            // FCMOV clamps unordered slope to the upper bound.
            if (!less(slope,wide(1))) slope=wide(1);
            if (less(slope,wide(-1))) slope=wide(-1);
            const Real reduction=sub(wide(1),mul(slope,wide(s_uphillDriveReduction)));
            force=stored(times(load(force),reduction));
            relative=stored(difference(force,tangent));
            const Real slip=sub(wide(spin),dot(load(dir),load(tangent)));
            drive=contactDrive(slip,spin,dir.y,s_slopeDriveGain);
        } else {
            const float numerator=store(mul(wide(3.5f),wide(engine->m_template->m_differential)));
            const float ratio=store(div(wide(numerator),engine->getGearRatioLive(engine->m_gear)));
            const Real rpm=mul(engine->getCurrentDifferentialRPM(node->getRelativePosition().x),wide(ratio));
            if (engine->m_byte1DC!=true) {
                const Real k=sub(wide(1),mul(wide(engine->m_soundInput),wide(0.5f)));
                force=stored(times(times(load(forward),rpm),k));
            }
            const Vec3 alongForward=stored(projectOn(load(tangent),load(forward)));
            const Real half=mul(wide(engine->m_soundInput),wide(0.5f));
            const Vector added=plus(load(force),times(load(alongForward),half));
            force=stored(added);
            // X/Y are reloaded at the projection, but Z is retained through FSTS.
            const Vec3 np=stored(projectOn({wide(force.x),wide(force.y),added.z},load(m_averageNormal)));
            const Vector liveForce=difference(force,np);
            force=stored(liveForce);
            relative=stored(minus(liveForce,load(tangent)));
            static_cast<PhysicsSpring*>(L::physicsNode(m_object))->m_wheelSpin=store(dot(liveForce,load(forward)));
            if (!static_cast<const SpringTemplate*>(L::objectTemplate(m_object))->m_rotateUV) {
                const float degrees=store(mul(wide(57.295776f),wide(static_cast<PhysicsSpring*>(node)->m_wheelAngle)));
                IObject* const object=m_object;
                const Mat4& base=L::parent(object) ? object->getRelativeTransformation() : object->getAbsoluteTransformation();
                Mat4 turned=base;
                if (std::fabs(degrees)>FLT_EPSILON) {
                    Mat4 rotation=Mat4::getIdentity();
                    setRotateAboutLine(rotation,degrees,*reinterpret_cast<const Vec3*>(&turned.m[0]));
                    const Mat4 copy(turned);
                    turned.rotMult(copy,rotation);
                }
                if (L::parent(object)) object->setRelativeTransformation(turned);
                else object->setAbsoluteTransformation(turned);
            }
        }
    } else if ((grip&4)!=0) {
        const Mat4& first=node->getAbsoluteTransformation();
        const Vec3 right{first.m[0],first.m[1],first.m[2]};
        const Vec3 np=stored(projectOn(load(right),load(m_averageNormal)));
        const Mat4& second=node->getAbsoluteTransformation();
        Vector lateral=minus({wide(second.m[0]),wide(second.m[1]),wide(second.m[2])},load(np));
        lateral.z=wide(store(lateral.z));
        const Vec3 part=stored(projectOn(load(tangent),lateral));
        relative={-part.x,-part.y,-part.z};
        force=stored(difference(tangent,part));
        if (L::objectTemplate(getObject())->getClassID()==CID_SpringTemplate)
            static_cast<PhysicsSpring*>(node)->m_wheelSpin=store(dot(load(forward),load(force)));
    } else relative=stored(minus({wide(0),wide(0),wide(0)},load(tangent)));

    if (haveForce && engine && (engine->getEngineType()&0x40)!=0) {
        const float along=store(dot(load(relative),load(forward)));
        if (std::fabs(along)>lat_lim) {
            const Vector right{wide(transform.m[0]),wide(transform.m[1]),wide(transform.m[2])};
            const Vec3 side=stored(projectOn(load(relative),right,false));
            const Real gain=sub(wide(s_lateralAmplification),wide(1));
            relative=stored(plus(load(relative),times(load(side),gain)));
        }
    }
    Vec3 out;
    if (engine && (engine->getEngineType()&0x40)!=0) {
        Vector live=times(load(relative),wide(s_frictionForceScale));
        out=stored(live);
        const auto snap=[](Real value) { return less(bf2x87::abs(value),wide(0.001f)) ? wide(0) : value; };
        live={wide(store(snap(live.x))),snap(live.y),snap(live.z)};
        out=stored(live);
        const Vec3 original=out;
        const Real power=contactNormalPower(m_averageNormal.y,s_normalPowerExtra);
        const auto limit=[&](float factor) {
            return mul(mul(mul(wide(factor),wide(m_averageFriction)),wide(s_carFrictionScale)),power);
        };
        if ((m_grip&0x40)!=0) {
            if (clipContactFriction(out,live,limit(s_grippingFrictionFactor))) {
                m_grip=static_cast<unsigned char>(m_grip&~0x40u);
                // ELF 0836D0D4 reloads the original lanes for the second norm,
                // while 0836D161 scales the already gripping-clamped output.
                clipContactFriction(out,load(original),limit(s_slidingFrictionFactor));
            }
        } else if (!clipContactFriction(out,live,limit(s_slidingFrictionFactor))) m_grip=static_cast<unsigned char>(m_grip|0x40u);
    } else {
        const Real ny=wide(m_averageNormal.y);
        const Real gripping=mul(div(mul(mul(wide(m_averageFriction),wide(2.25f)),wide(9.8199997f)),wide(30)),ny);
        const Real sliding=mul(ny,div(mul(wide(9.8199997f),mul(wide(m_averageFriction),wide(1.5f))),wide(30)));
        out=relative;
        if ((m_grip&0x40)==0) {
            if (!clipContactFriction(out,load(out),sliding)) m_grip=static_cast<unsigned char>(m_grip|0x40u);
        } else if (clipContactFriction(out,load(out),gripping)) {
            m_grip=static_cast<unsigned char>(m_grip&~0x40u);
            clipContactFriction(out,load(out),sliding);
        }
    }
    if (engine) {
        if ((engine->getEngineType()&0x40)!=0) {
            const Real feedback=mul(wide(drive),wide(engine->m_soundInput));
            store(feedback);
            engine->m_dword1EC=store(add(feedback,wide(engine->m_dword1EC)));
            engine->m_dword1F0=increment(engine->m_dword1F0);
        } else {
            if (s_projectTrackForce) out=stored(projectOn(load(out),load(forward)));
            Engine* const tracked=static_cast<Engine*>(engine);
            tracked->feedbackLoop(out,forward);
            tracked->m_dword210=store(add(wide(tracked->m_dword210),wide(m_averageFriction)));
            tracked->m_dword214=increment(tracked->m_dword214);
            tracked->setTrackHasContact(getObject()->getRelativePosition().x);
        }
    }
    const Vec3 impulse=stored(times(load(out),wide(30)));
    const Vec3& at=node->getAbsolutePosition();
    const Vec3 where=stored(plus(load(m_averagePosition),load(at)));
    rootNode->addFrictionAtAbsolutePosition(where,impulse);
    if (greater(squaredXYZ(load(m_averageSpeed)),wide(0.1f)) && rootNode->getSleepiness()>=0) rootNode->setIsAwake();
    m_contactCount=0;
    m_averageNormal={0,0,0}; m_averageSpeed={0,0,0}; m_averagePosition={0,0,0};

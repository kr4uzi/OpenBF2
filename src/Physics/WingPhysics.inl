/* RECON: partial */ #line 1 "Physics/WingPhysics.inl"


    if (m_template->m_startDelay > 0.0f)
    /* RECON: unverified */ {
        if (m_startTick == -1)
        {
            m_startTick = WorldPref::getTickCount() + static_cast<unsigned int>(30.0f * m_template->m_startDelay);
            return;
        }
        if (static_cast<unsigned int>(m_startTick) > static_cast<unsigned int>(WorldPref::getTickCount()))
            return;
    }

    if (IPhysicsNode* root = getRootNode())
        setSleepiness(root->getSleepiness());
    if (getIsSleeping())
        return;

    const WingTemplate* const wingTemplate = static_cast<const Wing*>(m_object2)->m_template;
    float scale = wingTemplate->m_wingLift + wingTemplate->m_flapLift;
    scale = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() * scale / -9.8199997f;

    Vec3 local;
    Vec3 offset;
    Vec3 force;
    Vec3 airflow;
    Mat4 firstMatrix; // [CHOSEN, not recovered] never read, name guessed
    setWingMatrixIdentity(firstMatrix); // [CHOSEN, not recovered] stands for a default constructor
    Mat4 secondMatrix; // [CHOSEN, not recovered] never read, name guessed
    setWingMatrixIdentity(secondMatrix); // [CHOSEN, not recovered] stands for a default constructor
    Vec3 position;

    const Mat4& parentMatrix = getTopFixParent()->getAbsoluteTransformation();
    assignVector(local, getRelativeTransformation().getTranslation().plus(m_template->m_positionOffset)); // [CHOSEN, not recovered] helper stands for an assignment operator
    offset.set(parentMatrix.m[0] * local.x + parentMatrix.m[4] * local.y + parentMatrix.m[8] * local.z,
               parentMatrix.m[1] * local.x + parentMatrix.m[5] * local.y + parentMatrix.m[9] * local.z,
               parentMatrix.m[2] * local.x + parentMatrix.m[6] * local.y + parentMatrix.m[10] * local.z);
    assignVector(position, offset.plus(getObject()->getParent()->getAbsolutePosition())); // [CHOSEN, not recovered] helper stands for an assignment operator

    bool underWater = false;
    if (static_cast<IHeightmapCluster*>(heightmapCluster)->getWaterLevelInWorldCoords(position.x, position.z) > position.y)
    /* RECON: unverified */ {
        underWater = true;
        assignVector(airflow, getTangentSpeed(position)); // [CHOSEN, not recovered] helper stands for an assignment operator
    }
    else
    {
        assignVector(airflow, vectorDifference(getTangentSpeed(position), static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getWind())); // [CHOSEN, not recovered] helpers stand for Vec3 operators
    }

    const Vec3 up(m_matrix.m[4], m_matrix.m[5], m_matrix.m[6]);
    const Vec3& forward = *reinterpret_cast<const Vec3*>(&m_matrix.m[8]);
    float lift = calculateLift(airflow, forward, up, scale);
    if (underWater)
    /* RECON: unverified */ {
        lift *= *g_belowWaterLiftMod;
    }
    else
    {
        float altitude = position.y / static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getAirDensityZeroAtHeight();
        if (altitude > 1.0f)
            altitude = 1.0f;
        if (altitude < 0.0f)
            altitude = 0.0f;
        lift *= 1.0f - altitude;
    }
    if (lift > 200.0f)
        lift = 200.0f;
    if (lift < -200.0f)
        lift = -200.0f;

    {
        const Vec3 push(0.0f, -lift, 0.0f);
        force.set(m_matrix.m[0] * push.x + m_matrix.m[4] * push.y + m_matrix.m[8] * push.z,
                  m_matrix.m[1] * push.x + m_matrix.m[5] * push.y + m_matrix.m[9] * push.z,
                  m_matrix.m[2] * push.x + m_matrix.m[6] * push.y + m_matrix.m[10] * push.z);
    }
    getTopFixParent()->addAccelerationAtAbsolutePosition(position, force);

    if (!m_template->m_liftRegulated)
        return;

    const float speed = sqrtf(airflow.x * airflow.x + airflow.y * airflow.y + airflow.z * airflow.z);
    const Vec3& direction = *reinterpret_cast<const Vec3*>(&parentMatrix.m[8]);
    assignVector(airflow, Vec3(direction.x * speed, direction.y * speed, direction.z * speed)); // [CHOSEN, not recovered] helper stands for an assignment operator

    lift = calculateLift(airflow, forward, *reinterpret_cast<const Vec3*>(&m_matrix.m[4]), scale);
    lift += m_template->m_wingToRegulatorRatio
          * static_cast<Wing*>(m_object)->calculateNeutralLift(airflow, -m_template->m_pitchOffset, scale);
    lift = -(lift + m_template->m_regulateToLift);
    float regulator = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() * lift / -9.8199997f;
    if (regulator > 1.0f)
        regulator = 1.0f;
    if (regulator < -1.0f)
        regulator = -1.0f;
    static_cast<Wing*>(m_object)->m_liftRegulator = regulator;

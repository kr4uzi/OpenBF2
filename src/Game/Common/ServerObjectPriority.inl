/* RECON: partial */ #line 1 "Game/Common/ServerObjectPriority.inl"
    Vec3 direction(objectPosition); // [CHOSEN, not recovered] mutable copy for later normalization
    float priority = 0.0f; // [CHOSEN, not recovered] common result initialized before range test
    {
        Vec3 delta; // [CHOSEN, not recovered] separate vector for range test
        const Vec3 position(direction); // [CHOSEN, not recovered] second copy for range subtraction
        const Vec3 eye(viewTransform.getTranslation()); // [CHOSEN, not recovered] copy translation for range subtraction
        delta.set(eye.x - position.x, eye.y - position.y, eye.z - position.z); // [CHOSEN, not recovered] set all range components together
        if (!(rangeSq >= delta.x * delta.x + delta.y * delta.y + delta.z * delta.z)) // [CHOSEN, not recovered] use early exit for unordered comparison
            return priority; // [CHOSEN, not recovered] return shared initial zero
    }

    const Vec3& eye = viewTransform.getTranslation(); // [CHOSEN, not recovered] reference for in-place subtraction
    direction.x -= eye.x; // [CHOSEN, not recovered] subtract components in place
    direction.y -= eye.y; // [CHOSEN, not recovered] subtract components in place
    direction.z -= eye.z; // [CHOSEN, not recovered] subtract components in place
    float distance = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z); // [CHOSEN, not recovered] scalar expression for direction length
    if (distance < 1.1920929e-07f) // [CHOSEN, not recovered] epsilon from existing dedicated calculation
        distance = 0.001f; // [CHOSEN, not recovered] fallback distance from existing calculation

    const float inverse = 1.0f / distance; // [CHOSEN, not recovered] share reciprocal between components
    direction.set(direction.x * inverse, direction.y * inverse, direction.z * inverse); // [CHOSEN, not recovered] set normalized components together
    const float falloff = 1.0f - distance / range; // [CHOSEN, not recovered] named distance contribution

    const Vec3& forward = reinterpret_cast<const Vec3&>(view[8]); // [CHOSEN, not recovered] matrix row accessed like camera translation
    const float dot = direction.x * forward.x + direction.y * forward.y + direction.z * forward.z; // [CHOSEN, not recovered] explicit forward dot product
    float cone = 0.0f; // [CHOSEN, not recovered] start outside view cone
    if (dot >= fovThreshold) // [CHOSEN, not recovered] separate threshold and proximity tests
        cone = 1.0f; // [CHOSEN, not recovered] assign full cone contribution
    if (distance < 10.0f) // [CHOSEN, not recovered] near distance from existing calculation
        cone = 1.0f; // [CHOSEN, not recovered] override cone for nearby objects

    Vec3 velocity(0, 0, 0); // [CHOSEN, not recovered] explicit zero vector construction
    world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>( // [CHOSEN, not recovered] use existing physics access path
        world::object_detail::LayoutAccess::physicsNode(root)); // [CHOSEN, not recovered] use existing physics access path
    velocity = node ? node->getPositionalSpeed() : Vec3(); // [CHOSEN, not recovered] conditional vector temporary for missing physics
    const float speedSq = velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z; // [CHOSEN, not recovered] explicit squared speed expression
    const float speed = speedSq / 1600.0f; // [CHOSEN, not recovered] divisor from existing calculation
    float speedContribution = 1.0f; // [CHOSEN, not recovered] start speed contribution at cap
    if (speed < speedContribution) // [CHOSEN, not recovered] use smaller speed when ordered
        speedContribution = speed; // [CHOSEN, not recovered] keep speed below cap

    const float rawPriority = cone + falloff + speedContribution; // [CHOSEN, not recovered] keep unscaled sum across projectile query
    priority = rawPriority; // [CHOSEN, not recovered] default result for raw mode
    if (!rawOnly) // [CHOSEN, not recovered] single return after optional scaling
    /* RECON: unverified */ {
        float bonus = 0.0f; // [CHOSEN, not recovered] form guessed, function not exact
        if (object) // [CHOSEN, not recovered] form guessed, function not exact
            bonus = object->queryInterface(world::IID_IProjectileObject) ? 0.30000001f : 0.0f; // [CHOSEN, not recovered] conditional form from sibling ghosting loop
        priority = rawPriority + bonus; // [CHOSEN, not recovered] accumulate bonus before scaling
        priority *= networkable->m_basePriority; // [CHOSEN, not recovered] scale accumulated priority in place
    }
    return priority; // [CHOSEN, not recovered] single result for both modes

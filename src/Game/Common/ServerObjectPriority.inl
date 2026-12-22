/* RECON: partial */ #line 1 "Game/Common/ServerObjectPriority.inl"
 
 
 

const float gx = (((view[12]))-((objectPosition.x)));
const float gy = (((view[13]))-((objectPosition.y)));
const float gz = (((view[14]))-((objectPosition.z)));
if (!(((rangeSq))>=(((((gz)*(gz)))+(((((gy)*(gy)))+(((gx)*(gx)))))))))
    return 0.0f;

const float dx = (((objectPosition.x))-((view[12])));
const float dy = (((objectPosition.y))-((view[13])));
const float dz = (((objectPosition.z))-((view[14])));
const Vec3 delta(((float)(dx)),((float)(dy)),((float)(dz)));  
float distance = sqrtf(((((((dy)*(dy)))+(((dx)*(dx)))))+(((dz)*(dz)))));  
 
if ((((1.1920929e-07f))>(distance)))
    distance = (0.001f);
const float inverse = (((1))/(distance));
const float nx = (((delta.x))*(inverse));
const float ny = (((delta.y))*(inverse));
const float nz = (((delta.z))*(inverse));
const float falloff = ((float)((((1))-(((distance)/((range)))))));  
const float dot = ((((((ny)*((view[9]))))+(((nx)*((view[8]))))))+(((nz)*((view[10])))));
float cone = ((dot)>=((fovThreshold))) ? 1.0f : 0.0f;
if ((((10))>(distance))) cone = 1.0f;

Vec3 velocity(0,0,0);
world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>(
    world::object_detail::LayoutAccess::physicsNode(root));
if (node) velocity = node->getPositionalSpeed();
const float vx = (velocity.x), vy = (velocity.y), vz = (velocity.z);
const float speed = ((((((((vx)*(vx)))+(((vy)*(vy)))))+(((vz)*(vz)))))/((1600)));
 
float priority = (((((cone))+((falloff))))+((((1))>(speed)) ? speed : (1)));
if (rawOnly) return ((float)(priority));  

float bonus = 0;
if (objEntry->m_object)
/* RECON: unverified */ {
     
    priority = (((float)(priority)));
    bonus = objEntry->m_object->queryInterface(world::IID_IProjectileObject) ? 0.30000001f : 0;
}
return ((float)(((((priority)+((bonus))))*((networkable->m_basePriority)))));  

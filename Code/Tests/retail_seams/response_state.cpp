// [TEMP] [CHOSEN, not recovered] Real mesh response with access to its contact accumulators.
#include "../../BF2/Physics/ResponsePhysics.cpp"
#include "response_state.h"
#include "member_access.h"
using namespace dice::hfe;
using namespace dice::hfe::world;
namespace retail_seam { namespace access {
RETAIL_MEMBER(PositionAdjust,ResponsePhysics,Vec3,m_positionalAdjusts)
RETAIL_MEMBER(RootAdjust,ResponsePhysics,Vec3,m_rootPositionalAdjusts)
RETAIL_MEMBER(SpeedAdjust,ResponsePhysics,Vec3,m_speedAdjusts)
RETAIL_MEMBER(AverageNormal,ResponsePhysics,Vec3,m_averageNormal)
RETAIL_MEMBER(AverageSpeed,ResponsePhysics,Vec3,m_averageSpeed)
RETAIL_MEMBER(AveragePosition,ResponsePhysics,Vec3,m_averagePosition)
RETAIL_MEMBER(Count,ResponsePhysics,int,m_contactCount)
RETAIL_MEMBER(Friction,ResponsePhysics,float,m_averageFriction)
RETAIL_MEMBER(Elasticity,ResponsePhysics,float,m_averageElasticity)
RETAIL_MEMBER(Resistance,ResponsePhysics,float,m_averageResistance)
RETAIL_MEMBER(Grip,ResponsePhysics,unsigned char,m_grip)
RETAIL_MEMBER(Peak,ResponsePhysics,float,m_peakAdjustSq)
RETAIL_MEMBER(HardPush,ResponsePhysics,float,m_hardPush)
RETAIL_MEMBER(PushLevel,ResponsePhysics,int,m_pushLevel)
RETAIL_MEMBER(FirstEffect,ResponsePhysics,ResponsePhysics::EffectRecord,m_effect0)
RETAIL_MEMBER(SecondEffect,ResponsePhysics,ResponsePhysics::EffectRecord,m_effect1)
using Contacts=std::vector<ResponsePhysics::Contact>;
RETAIL_MEMBER(ContactVector,ResponsePhysics,Contacts,m_contacts)
} }
namespace retail_seam {
using namespace access;
ResponseSolveState responseSolveState(const ResponsePhysics& n)
{
    return {n.*member(Peak{}),n.*member(HardPush{}),n.*member(PushLevel{}),
        n.*member(FirstEffect{}),n.*member(SecondEffect{})};
}
void setResponseSolveState(ResponsePhysics& n,const ResponseSolveState& s)
{
    n.*member(Peak{})=s.peak; n.*member(HardPush{})=s.hardPush; n.*member(PushLevel{})=s.pushLevel;
    n.*member(FirstEffect{})=s.first; n.*member(SecondEffect{})=s.second;
}
ResponseSolveTuning exchangeResponseSolveTuning(const ResponseSolveTuning& s)
{
    ResponseSolveTuning old{s_maxImpulseSq,s_frictionScale,s_elasticityScale,s_hardPushAdjust,
        s_hardPushScale,s_contactsForHasContact,s_wheelAdjustAlongNormal,s_hardPushLevel};
    s_maxImpulseSq=s.maximumImpulse; s_frictionScale=s.frictionScale; s_elasticityScale=s.elasticityScale;
    s_hardPushAdjust=s.hardPushAdjust; s_hardPushScale=s.hardPushScale;
    s_contactsForHasContact=s.contactsForContact; s_wheelAdjustAlongNormal=s.wheelAlongNormal;
    s_hardPushLevel=s.hardPushLevel;
    return old;
}
ResponseContactState responseContactState(const ResponsePhysics& n)
{
    return {n.*member(PositionAdjust{}),n.*member(RootAdjust{}),n.*member(SpeedAdjust{}),
        n.*member(AverageNormal{}),n.*member(AverageSpeed{}),n.*member(AveragePosition{}),
        n.*member(Count{}),n.*member(Friction{}),n.*member(Elasticity{}),n.*member(Resistance{}),
        n.*member(Grip{}),n.*member(ContactVector{})};
}
void setResponseContactState(ResponsePhysics& n,const ResponseContactState& s)
{
    n.*member(PositionAdjust{})=s.positionAdjust; n.*member(RootAdjust{})=s.rootAdjust;
    n.*member(SpeedAdjust{})=s.speedAdjust; n.*member(AverageNormal{})=s.normal;
    n.*member(AverageSpeed{})=s.speed; n.*member(AveragePosition{})=s.position;
    n.*member(Count{})=s.count; n.*member(Friction{})=s.friction;
    n.*member(Elasticity{})=s.elasticity; n.*member(Resistance{})=s.resistance;
    n.*member(Grip{})=s.grip; n.*member(ContactVector{})=s.contacts;
}
}

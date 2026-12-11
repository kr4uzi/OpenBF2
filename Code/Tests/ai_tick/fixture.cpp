// [TEMP] [CHOSEN, not recovered] Real AI classes with the navigation fixture's registry setup.
#include "replay.h"
#include "../../BF2/AI/AIDLL/AI/AIKnowledge/IPIPhysicalKnown.h"
#include "../../BF2/AI/AIDLL/AI/AIBotActionPlan/BAPAAimAtObject3d.h"
#include "../../BF2/AI/AIDLL/AI/AIBot/BotMain.h"
#include "../../BF2/AI/AIDLL/AI/AIBot/BotMemory.h"
#include "../../BF2/AI/AIDLL/AI/AIKnowledge/InformationReal.h"
#include "../../BF2/AI/AIDLL/AI/AIBotActionPlan/BAPALookInDir.h"
#include "../../BF2/AI/AIDLL/AI/AIBotActionPlan/BAPConTrue.h"
#include "../../BF2/AI/AIDLL/AI/AIBotActionPlan/BAPConFalse.h"
#include "../../BF2/AI/AIDLL/AI/AIBotActionPlan/BAPAAimAtPoint.h"
#include "../../BF2/AI/AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../BF2/AI/AIDLL/AI/Main/InformationManager.h"
#include "../../BF2/AI/AIDLL/AI/Main/AISettings.h"
#include "../../BF2/AI/AIDLL/AI/Main/AIRandom.h"
#include "../../BF2/AI/AIInterface/BFKnowledge/BFTimer.h"
#include "../../BF2/AI/AIInterface/Module/BFConsole.h"
#include "../../BF2/IO/Input/PlayerInput.h"
#include "../retail_seams/member_access.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <type_traits>
#include <sys/wait.h>
#include <unistd.h>
using namespace dice::hfe;
using namespace dice::hfe::ai;
namespace r=retail_seam::ai_tick;
namespace retail_seam { namespace access {
RETAIL_MEMBER(Equipment,BotMain,unsigned int,m_currentEquipment)
}}
namespace dice { namespace hfe { namespace ai {
IBFTimer::IBFTimer() {} IBFTimer::~IBFTimer() {}
IBFModuleCourier::IBFModuleCourier() {} IBFModuleCourier::~IBFModuleCourier() {}
}}}
static unsigned checks;
template<class A,class B> static void equal(const char* address,A actual,B expected)
{
    ++checks;
    if (actual==expected) return;
    std::fprintf(stderr,"AI tick fixture assertion %u at ELF %s: actual %.21Lg, expected %.21Lg\n",
                 checks,address,static_cast<long double>(actual),static_cast<long double>(expected));
    std::fflush(stderr); std::abort();
}
struct Timer : IBFTimer {
    double getGameTime() const override { return 0; }
    double getTimeIncrease() const override { return 1.0/60; }
    UpdateTimeScalar getUpdateTime() const override { std::abort(); }
    double getWallClockTime() const override { return 1; }
    void setPause(bool) override { std::abort(); }
    bool getPause() override { std::abort(); }
    void reset() override { std::abort(); }
};
struct Courier : IBFModuleCourier {
    void initSingletons() override { std::abort(); }
    void clearSingletons() override { std::abort(); }
    void aiMainInit() override { std::abort(); }
    void reset() override { std::abort(); }
    bool getAIMessageSettings(int,AIRadioMessageSettings&) override { std::abort(); }
    bool getVoiceFromAiMessageType(AIRadioMessageType,int&) override { return false; }
};
struct BotProbe : BotMain {
    explicit BotProbe(io::PlayerInput& input)
        : BotMain(nullptr,1,nullptr,0,0,nullptr,new BotMemory(),nullptr,1,nullptr,nullptr)
    { m_playerInput=&input; }
    void equipment(unsigned value) { this->*member(retail_seam::access::Equipment{})=value; }
};
template<class Entry> static void refuses(const char* address,Entry& entry,BotProbe* bot,BotScript* script=nullptr)
{
    bool ok=true,done=false;
    equal(address,r::execute(entry,script,bot,ok,done),true);
    equal(address,ok,false); equal(address,done,true);
}
static void run(unsigned block)
{
    Timer timer; Courier courier;
    CommonSingletonServer::m_iBFTimer=&timer;
    CommonSingletonServer::m_iBFModuleCourier=&courier;
    std::aligned_storage<sizeof(AISettings),alignof(AISettings)>::type settingsStorage;
    AISettings* settings=reinterpret_cast<AISettings*>(&settingsStorage);
    CommonSingletonServer::m_iaiSettings=static_cast<IAISettings*>(settings);
    CommonSingletonServer::m_iaiSettingsModifier=static_cast<IAISettingsModifier*>(settings);
    new(settings) AISettings();
    InformationManager manager; informationManager=&manager;
    AIRandom random; random.init();
    io::PlayerInput input; BotProbe* bot=new BotProbe(input);
    if (block==0) {
        bool done=false;
        equal("002AA9D0",BoatControl::resetControls(bot,false,true,true,done),1);
        equal("002AAA10",done,true);
    } else if (block==1) {
        InformationReal equipment(nullptr,0,0,0,0);Vec2 direction={1,0};
        float mode=7,angle=8,sign=9,limit=10;
        equal("002AF057",CarControl::actionStatusDecision(bot,&equipment,direction,1,nullptr,mode,angle,sign,limit),0);
        equal("002AB9CE",mode,7);
    } else if (block==2) {
        Vec3 origin={0,0,0},axis={1,0,0};float front=3,back=4;
        CommonControls::updateSpaceWithObstacles(bot,origin,axis,front,back,0xFFFFFFFFu);
        equal("002AF4E8",front,3);equal("002AF4E8",back,4);
    } else if (block==3) {
        // Only radius is queried with an empty navigation obstacle list.
        struct Radius : IPIPhysicalKnown {
            Radius() : IPIPhysicalKnown(nullptr) {}
            float getRadius() override { return 1; }
        } physical;
        InformationReal equipment(nullptr,0,0,0,0);const Vec2 direction={1,0};
        float dot=7,angle=8,avoid=9,tangent=10;bool out=false,passing=false,seen=true,touch=false;
        unsigned obstacle=0xFFFFFFFFu,collided=0xFFFFFFFFu;
        equal("002AFF66",CommonControls::checkCollisions(bot,&equipment,&physical,direction,dot,angle,out,
            direction,direction,1,passing,obstacle,collided,seen,avoid,tangent,1,touch,static_cast<AvoidSide>(0),true),false);
        equal("002AF5E0",dot,0);equal("002AF5E5",seen,false);
    } else if (block==4) {
        const Vec3 zero={0,0,0};bool stop=true;
        equal("002B0907",CommonControls::checkSlowDown(nullptr,nullptr,zero,0,zero,stop),9999);
        equal("002AFFA3",stop,false);
    } else if (block==6) {
        BAPAAimAtObject3d aim(bot,0xFFFFFFFFu,{0,0,0},new BAPConFalse(),0,0,0,0);
        EntryHeliAimAt entry;refuses("002B63D0",entry,bot,&aim);
    } else if (block==7) {
        BAPAAimAtPoint aim(nullptr,nullptr,{0,0,1},new BAPConFalse(),0,0,nullptr,nullptr);
        EntryKeyTurretAimAt entry;refuses("002B9550",entry,bot,&aim);
    } else if (block==5) { EntryBoatMoveToDirection entry;refuses("002B31BA",entry,bot); } else if (block==8) { EntryMoveToMedium entry;refuses("002BB192",entry,bot); } else if (block==9) { EntryMoveToMediumBoat entry;refuses("002BC252",entry,bot); } else if (block==10) { EntryMoveToMediumSoldier entry;refuses("002BCFC5",entry,bot); } else if (block==11) { EntryMoveToObjectMedium entry;refuses("002BDEA9",entry,bot); } else if (block==12) { EntryMoveToObjectMediumBoat entry;refuses("002BEE3C",entry,bot); } else if (block==13) { EntryMoveToObjectMediumSoldier entry;refuses("002BFABD",entry,bot); }
    std::printf("AI tick fixture block %u: %u checks passed\n",block,checks);std::fflush(stdout);
}
int main()
{
    unsigned failed=0;
    for (unsigned block=0;block<14;++block) {
        const pid_t child=fork();
        if (child<0) { std::perror("AI tick fixture fork");++failed;continue; }
        if (!child) { run(block);std::_Exit(0); }
        int status=0;pid_t waited;
        do { waited=waitpid(child,&status,0); } while (waited<0&&errno==EINTR);
        if (waited!=child || !WIFEXITED(status) || WEXITSTATUS(status)) {
            std::fprintf(stderr,"AI tick fixture block %u failed (status 0x%x)\n",block,status);++failed;
        }
    }
    if (failed) return 1;
    std::puts("AI tick fixtures: all independent blocks passed");
}

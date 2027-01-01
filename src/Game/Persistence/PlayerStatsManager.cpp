/* RECON: partial 33:2896 */ #line 1 "Game/Persistence/PlayerStatsManager.cpp"
 

 
#include "PlayerStatsManager.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"
#include "../../External/GameSpy/ghttp/ghttp.h"
#include <cstdlib>
namespace dice { namespace hfe {
 
 
 
const std::string fetchUrlPrefix("http://stage-net.gamespy.com/bf2/getplayerinfo.aspx?pid=");
PlayerStatsManager::PlayerStatsManager() : m_refCount(1), m_connected(false), m_updating(false)
{
    m_keys.push_back(PlayerStatKey("player id", "pID"));
    m_keys.push_back(PlayerStatKey("player id", "pID"));
    m_keys.push_back(PlayerStatKey("clanID", "cID"));
    m_keys.push_back(PlayerStatKey("team", "t"));
    m_keys.push_back(PlayerStatKey("map", "m"));
    m_keys.push_back(PlayerStatKey("game mode", "gm"));
    m_keys.push_back(PlayerStatKey("round end army", "a"));
    m_keys.push_back(PlayerStatKey("time", "ctime"));
    m_keys.push_back(PlayerStatKey("complete", "c"));
    m_keys.push_back(PlayerStatKey("hostname", "h", "undefined"));
    m_keys.push_back(PlayerStatKey("ip address", "ip"));
    m_keys.push_back(PlayerStatKey("version", "v"));
    m_keys.push_back(PlayerStatKey("times kicked", "kck"));
    m_keys.push_back(PlayerStatKey("times banned", "ban"));
    m_keys.push_back(PlayerStatKey("round end score", "rs"));
    m_keys.push_back(PlayerStatKey("commander score", "cs"));
    m_keys.push_back(PlayerStatKey("team score", "ts"));
    m_keys.push_back(PlayerStatKey("skill scoare", "ss"));
    m_keys.push_back(PlayerStatKey("badges", "ab"));
    m_keys.push_back(PlayerStatKey("medals", "am"));
    m_keys.push_back(PlayerStatKey("end of round start", "as"));
    m_keys.push_back(PlayerStatKey("purple hear", "ap"));
    m_keys.push_back(PlayerStatKey("time played as commander", "tco"));
    m_keys.push_back(PlayerStatKey("time played as squad leader", "tsl"));
    m_keys.push_back(PlayerStatKey("time played as squad member", "tsm"));
    m_keys.push_back(PlayerStatKey("time played as lone wolf", "tlw"));
    m_keys.push_back(PlayerStatKey("time as anti-tank", "tk0"));
    m_keys.push_back(PlayerStatKey("time as assault", "tk1"));
    m_keys.push_back(PlayerStatKey("time as engineer", "tk2"));
    m_keys.push_back(PlayerStatKey("time as medic", "tk3"));
    m_keys.push_back(PlayerStatKey("time as spec op", "tk4"));
    m_keys.push_back(PlayerStatKey("time as support", "tk5"));
    m_keys.push_back(PlayerStatKey("time as sniper", "tk6"));
    m_keys.push_back(PlayerStatKey("kills as anti-tank", "kk0"));
    m_keys.push_back(PlayerStatKey("kills as assault", "kk1"));
    m_keys.push_back(PlayerStatKey("kills as engineer", "kk2"));
    m_keys.push_back(PlayerStatKey("kills as medic", "kk3"));
    m_keys.push_back(PlayerStatKey("kills as spec ops", "kk4"));
    m_keys.push_back(PlayerStatKey("kills as support", "kk5"));
    m_keys.push_back(PlayerStatKey("kills as sniper", "kk6"));
    m_keys.push_back(PlayerStatKey("deaths as anti-tank", "dk0"));
    m_keys.push_back(PlayerStatKey("deaths as assault", "dk1"));
    m_keys.push_back(PlayerStatKey("deaths as engineer", "dk2"));
    m_keys.push_back(PlayerStatKey("deaths as medic", "dk3"));
    m_keys.push_back(PlayerStatKey("deaths as spec ops", "dk4"));
    m_keys.push_back(PlayerStatKey("deaths as support", "dk5"));
    m_keys.push_back(PlayerStatKey("deaths as sniper", "dk6"));
    m_keys.push_back(PlayerStatKey("time in armor", "tv0"));
    m_keys.push_back(PlayerStatKey("time in aviator", "tv1"));
    m_keys.push_back(PlayerStatKey("time in air-defense", "tv2"));
    m_keys.push_back(PlayerStatKey("time in helicopter", "tv3"));
    m_keys.push_back(PlayerStatKey("time in transport", "tv4"));
    m_keys.push_back(PlayerStatKey("time in artillery", "tv5"));
    m_keys.push_back(PlayerStatKey("time in ground-def", "tv6"));
    m_keys.push_back(PlayerStatKey("time in parachute", "tvp"));
    m_keys.push_back(PlayerStatKey("time in night vision", "tnv"));
    m_keys.push_back(PlayerStatKey("time in gas mask", "tgm"));
    m_keys.push_back(PlayerStatKey("kills in armor", "kv0"));
    m_keys.push_back(PlayerStatKey("kills in aviator", "kv1"));
    m_keys.push_back(PlayerStatKey("kills in air-defense", "kv2"));
    m_keys.push_back(PlayerStatKey("kills in helicopter", "kv3"));
    m_keys.push_back(PlayerStatKey("kills in transport", "kv4"));
    m_keys.push_back(PlayerStatKey("kills in artillery", "kv5"));
    m_keys.push_back(PlayerStatKey("kills in ground-def", "kv6"));
    m_keys.push_back(PlayerStatKey("road kill", "kvr"));
    m_keys.push_back(PlayerStatKey("deaths by armor", "bv0"));
    m_keys.push_back(PlayerStatKey("deaths by aviator", "bv1"));
    m_keys.push_back(PlayerStatKey("deaths by air-def", "bv2"));
    m_keys.push_back(PlayerStatKey("deaths by helicopter", "bv3"));
    m_keys.push_back(PlayerStatKey("deaths by transport", "bv4"));
    m_keys.push_back(PlayerStatKey("deaths by artillery", "bv5"));
    m_keys.push_back(PlayerStatKey("deaths by ground-def", "bv6"));
    m_keys.push_back(PlayerStatKey("time as USA", "ta0"));
    m_keys.push_back(PlayerStatKey("time as MEC", "ta1"));
    m_keys.push_back(PlayerStatKey("time as Chinese", "ta2"));
    m_keys.push_back(PlayerStatKey("time as SEALS", "ta3"));
    m_keys.push_back(PlayerStatKey("time as SAS", "ta4"));
    m_keys.push_back(PlayerStatKey("time as Spetsnaz", "ta5"));
    m_keys.push_back(PlayerStatKey("time as MEC Special Forces", "ta6"));
    m_keys.push_back(PlayerStatKey("time as Rebels", "ta7"));
    m_keys.push_back(PlayerStatKey("time as Insurgent Forces", "ta8"));
    m_keys.push_back(PlayerStatKey("time as European Union", "ta9"));
    m_keys.push_back(PlayerStatKey("time with assault rifle", "tw0"));
    m_keys.push_back(PlayerStatKey("time with assault rifle w/gl", "tw1"));
    m_keys.push_back(PlayerStatKey("time with carbine", "tw2"));
    m_keys.push_back(PlayerStatKey("time with light mg", "tw3"));
    m_keys.push_back(PlayerStatKey("time with sniper rifle", "tw4"));
    m_keys.push_back(PlayerStatKey("time with pistol", "tw5"));
    m_keys.push_back(PlayerStatKey("time with at/aa", "tw6"));
    m_keys.push_back(PlayerStatKey("time with smg", "tw7"));
    m_keys.push_back(PlayerStatKey("time with shotgun", "tw8"));
    m_keys.push_back(PlayerStatKey("kills with assault rifle", "kw0"));
    m_keys.push_back(PlayerStatKey("kills with assault rifle w/gl", "kw1"));
    m_keys.push_back(PlayerStatKey("kills with carbine", "kw2"));
    m_keys.push_back(PlayerStatKey("kills with light mg", "kw3"));
    m_keys.push_back(PlayerStatKey("kills with sniper rifle", "kw4"));
    m_keys.push_back(PlayerStatKey("kills with pistol", "kw5"));
    m_keys.push_back(PlayerStatKey("kills with at/aa", "kw6"));
    m_keys.push_back(PlayerStatKey("kills with smg", "kw7"));
    m_keys.push_back(PlayerStatKey("kills with shotgun", "kw8"));
    m_keys.push_back(PlayerStatKey("deaths by assault rifle", "bw0"));
    m_keys.push_back(PlayerStatKey("deaths by assault rifle w/gl", "bw1"));
    m_keys.push_back(PlayerStatKey("deaths by carbine", "bw2"));
    m_keys.push_back(PlayerStatKey("deaths by light mg", "bw3"));
    m_keys.push_back(PlayerStatKey("deaths by sniper rifle", "bw4"));
    m_keys.push_back(PlayerStatKey("deaths by pistol", "bw5"));
    m_keys.push_back(PlayerStatKey("deaths by at/aa", "bw6"));
    m_keys.push_back(PlayerStatKey("deaths by smg", "bw7"));
    m_keys.push_back(PlayerStatKey("deaths by shotgun", "bw8"));
    m_keys.push_back(PlayerStatKey("shots with assault rifle", "sw0"));
    m_keys.push_back(PlayerStatKey("shots with assault rifle w/gl", "sw1"));
    m_keys.push_back(PlayerStatKey("shots with carbine", "sw2"));
    m_keys.push_back(PlayerStatKey("shots with light mg", "sw3"));
    m_keys.push_back(PlayerStatKey("shots with sniper rifle", "sw4"));
    m_keys.push_back(PlayerStatKey("shots with pistol", "sw5"));
    m_keys.push_back(PlayerStatKey("shots with at/aa", "sw6"));
    m_keys.push_back(PlayerStatKey("shots with smg", "sw7"));
    m_keys.push_back(PlayerStatKey("shots with shotgun", "sw8"));
    m_keys.push_back(PlayerStatKey("hits with assault rifle", "hw0"));
    m_keys.push_back(PlayerStatKey("hits with assault rifle w/gl", "hw1"));
    m_keys.push_back(PlayerStatKey("hits with carbine", "hw2"));
    m_keys.push_back(PlayerStatKey("hits with light mg", "hw3"));
    m_keys.push_back(PlayerStatKey("hits with sniper rifle", "hw4"));
    m_keys.push_back(PlayerStatKey("hits with pistol", "hw5"));
    m_keys.push_back(PlayerStatKey("hits with at/aa", "hw6"));
    m_keys.push_back(PlayerStatKey("hits with smg", "hw7"));
    m_keys.push_back(PlayerStatKey("hits with shotgun", "hw8"));
    m_keys.push_back(PlayerStatKey("time with knife", "te0"));
    m_keys.push_back(PlayerStatKey("time with C4", "te1"));
    m_keys.push_back(PlayerStatKey("time with claymore", "te2"));
    m_keys.push_back(PlayerStatKey("time with handgrenade", "te3"));
    m_keys.push_back(PlayerStatKey("time with shockpaddles", "te4"));
    m_keys.push_back(PlayerStatKey("time with AT mine", "te5"));
    m_keys.push_back(PlayerStatKey("time with tactical", "te6"));
    m_keys.push_back(PlayerStatKey("time with grappling hook", "te7"));
    m_keys.push_back(PlayerStatKey("time with zip line", "te8"));
    m_keys.push_back(PlayerStatKey("kills with knife", "ke0"));
    m_keys.push_back(PlayerStatKey("kills with C4", "ke1"));
    m_keys.push_back(PlayerStatKey("kills with claymore", "ke2"));
    m_keys.push_back(PlayerStatKey("kills with handgrenade", "ke3"));
    m_keys.push_back(PlayerStatKey("kills with shockpaddles", "ke4"));
    m_keys.push_back(PlayerStatKey("kills with AT mine", "ke5"));
    m_keys.push_back(PlayerStatKey("kills with tactical", "ke6"));
    m_keys.push_back(PlayerStatKey("kills with grappling hook", "ke7"));
    m_keys.push_back(PlayerStatKey("kills with zip line", "ke8"));
    m_keys.push_back(PlayerStatKey("killed by knife", "be0"));
    m_keys.push_back(PlayerStatKey("killed by C4", "be1"));
    m_keys.push_back(PlayerStatKey("killed by claymore", "be2"));
    m_keys.push_back(PlayerStatKey("killed by handgrenade", "be3"));
    m_keys.push_back(PlayerStatKey("killed by shockpaddles", "be4"));
    m_keys.push_back(PlayerStatKey("killed by AT mine", "be5"));
    m_keys.push_back(PlayerStatKey("killed by zip line", "be8"));
    m_keys.push_back(PlayerStatKey("deployed tactical", "de6"));
    m_keys.push_back(PlayerStatKey("deployed grappling hook", "de7"));
    m_keys.push_back(PlayerStatKey("deployed zip line", "de8"));
    m_keys.push_back(PlayerStatKey("cp capture", "cpc"));
    m_keys.push_back(PlayerStatKey("cp assist", "cpa"));
    m_keys.push_back(PlayerStatKey("cp defened", "cpd"));
    m_keys.push_back(PlayerStatKey("kill assist", "ka"));
    m_keys.push_back(PlayerStatKey("heal", "he"));
    m_keys.push_back(PlayerStatKey("revive", "riv"));
    m_keys.push_back(PlayerStatKey("resupply", "rsp"));
    m_keys.push_back(PlayerStatKey("target enemy", "tre"));
    m_keys.push_back(PlayerStatKey("driver special", "drs"));
    m_keys.push_back(PlayerStatKey("driver kill assist", "drka"));
    m_keys.push_back(PlayerStatKey("team kill", "tmkl"));
    m_keys.push_back(PlayerStatKey("team damage", "tmdg"));
    m_keys.push_back(PlayerStatKey("team vehicle damage", "tmvd"));
    m_keys.push_back(PlayerStatKey("suicide", "su"));
    m_keys.push_back(PlayerStatKey("kill streak", "ks"));
    m_keys.push_back(PlayerStatKey("death streak", "ds"));
    m_keys.push_back(PlayerStatKey("my victim name", "mvns"));
    m_keys.push_back(PlayerStatKey("my victim kills", "mvks"));
    m_keys.push_back(PlayerStatKey("victimized me name", "vmns"));
    m_keys.push_back(PlayerStatKey("victimized me kills", "vmks"));
    m_query = "&getarg=";
    for (unsigned int i = 0; i < m_keys.size() - 1; ++i) {
        m_query += m_keys[i].wireCode;
        m_query += ",";
    }
    m_query += m_keys[m_keys.size() - 1].wireCode;
}
PlayerStatsManager::~PlayerStatsManager() { disconnect(); }
bool PlayerStatsManager::connect()
/* RECON: different 33:66958 */ {
    ghttpStartup();
    m_connected = true;
    return true;
}
void PlayerStatsManager::disconnect()
/* RECON: different 33:64855 */ {
    if (!m_connected) {
        m_updating = false;
        return;
    }
    ghttpCleanup();
    m_connected = false;
    m_updating = false;
}
PlayerStatKey* PlayerStatsManager::findKey(const std::string& name)
/* RECON: different 33:32884 */ {
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    for (unsigned int i = 0; i < m_keys.size(); ++i)
         
        if (compareIgnoreCase(m_keys[i].wireCode, name)) return &m_keys[i];
    return 0;
}
std::vector<PlayerStatKey>& PlayerStatsManager::getKeys() { return m_keys; }
bool PlayerStatsManager::isConnected() { return m_connected; }
bool PlayerStatsManager::isUpdating() { return m_updating; }
GHTTPBool cbCompleted(GHTTPRequest, GHTTPResult result, char* body, GHTTPByteCount, void* data)
/* RECON: different 33:12254 */ {
    IPlayerStatsManager* manager = static_cast<IPlayerStatsManager*>(data);
    if (result == GHTTPSuccess) manager->downloadCallback(body);
    else manager->downloadFailed();
    return GHTTPTrue;
}
bool PlayerStatsManager::update()
/* RECON: different 33:35406 */ {
    char buffer[256];  // [CHOSEN, not recovered] unused buffer for stack size
    if (!isConnected() || isUpdating()) return false;
    const std::string url = fetchUrlPrefix + m_profile + m_query;
    if (ghttpGetA(url.c_str(), GHTTPFalse, cbCompleted, this) < 0) return false;
    m_updating = true;
    return true;
}
void PlayerStatsManager::downloadCallback(const char* body)
{
    m_updating = false;
    BF_ASSERT(body);
    const std::string text(body);
    std::string unused;
    std::string::size_type end = text.find(',', 0);
    if (end == std::string::npos) return;
    std::string::size_type start = 0;
    for (unsigned int i = 0; i < m_keys.size(); ++i) {
        PlayerStatKey& key = m_keys[i];
        key.set(text.substr(start, end - start));
        start = end + 1;
        end = text.find(',', end + 1);
    }
}
void PlayerStatsManager::downloadFailed() /* RECON: different 33:29279 */ { m_updating = false; }
void PlayerStatKey::set(const std::string& value)
/* RECON: different 33:32404 */ {
    if (type == 0) numberValue = std::atoi(value.c_str());
    else if (type == 1) textValue = value;
}
void PlayerStatsManager::addRef() { ++m_refCount; }
int PlayerStatsManager::getRef() { return m_refCount; }
int PlayerStatsManager::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining) delete this;
    return remaining;
}
void* PlayerStatsManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase) return const_cast<PlayerStatsManager*>(this);
    return iid == IID_IPlayerStatsManager ? const_cast<PlayerStatsManager*>(this) : 0;
}
static int stub_17(int*) /* RECON: stub */ { int a[40]; stub_17(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_17(a); } return x+y+z; } IBase* PlayerStatsManager::create(unsigned int iid, IBase* outer)
{
    if (outer) return 0;
    PlayerStatsManager* object = new PlayerStatsManager();
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}
} }

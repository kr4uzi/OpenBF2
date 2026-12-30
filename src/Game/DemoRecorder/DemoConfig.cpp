/* RECON: partial 33:1120 */ #line 1 "Game/DemoRecorder/DemoConfig.cpp"
 
 
 
#include <iostream>
#include "DemoConfig.h"

#include <fstream>
#include <istream>
#include <ostream>
#include <cctype>        

#include "../../Core/Debug.h"             
#include "../../Core/StringUtil.h"        
#include "../../IO/File/FileManager.h"    

namespace dice {
namespace hfe {

}
}

namespace {
using namespace dice::hfe;
 
std::string demoGetString(std::istream& is)
/* RECON: different 33:37551 */ {
    is >> std::ws;
    std::string s;
    std::getline(is, s, is.widen('\n'));
    std::string::size_type n = s.size();
    while (n > 0 && (s[n-1] == ' ' || s[n-1] == '\t')) --n;   
    s.erase(n);
    return s;
}

std::string demoGetPath(std::istream& is)
{
    return getFixPathDelimiters(demoGetString(is), '/');
}

 
int   demoGetInt(std::istream& is)   { int v = 0;      is >> std::ws >> v; return v; }

bool  demoGetBool(std::istream& is)  { bool v = false; is >> std::ws >> v; return v; }

float demoGetFloat(std::istream& is) { float v = 0.0f; is >> std::ws >> v; return v; }
std::ostream& operator<<(std::ostream& os, DemoConfig::DemoMode m)
{
    switch (m) {
    case DemoConfig::PLAYBACK:    os << "playback";    break;
    case DemoConfig::RECORD:      os << "record";      break;
    case DemoConfig::RENDER:      os << "render";      break;
    case DemoConfig::RENDERSOUND: os << "rendersound"; break;
    default:
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoConfig.cpp", 83)       
            << "Invalid demoMode " << (int)m;
    }
    return os;
}
DemoConfig::DemoMode demoGetDemoMode(std::istream& is)
{
    std::string s = demoGetString(is);
    for (std::string::size_type i = 0; i < s.size(); ++i) s[i] = (char)tolower(s[i]);
    if (s == "playback")    return DemoConfig::PLAYBACK;
    if (s == "record")      return DemoConfig::RECORD;
    if (s == "render")      return DemoConfig::RENDER;
    if (s == "rendersound") return DemoConfig::RENDERSOUND;
    Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoConfig.cpp", 104)         
        << "Invalid demoMode: " << s;
    return DemoConfig::PLAYBACK;
}

std::ostream& operator<<(std::ostream& os, DemoConfig::CameraMode m)
{
    switch (m) {
    case DemoConfig::USER:            os << "user";     break;
    case DemoConfig::CAMERA_RECORD:   os << "record";   break;
    case DemoConfig::CAMERA_PLAYBACK: os << "playback"; break;
    default:
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoConfig.cpp", 120)      
            << "Invalid cameraMode " << (int)m;
    }
    return os;
}

DemoConfig::CameraMode demoGetCameraMode(std::istream& is)
{
    std::string s = demoGetString(is);
    for (std::string::size_type i = 0; i < s.size(); ++i) s[i] = (char)tolower(s[i]);
    if (s == "playback") return DemoConfig::CAMERA_PLAYBACK;
    if (s == "record")   return DemoConfig::CAMERA_RECORD;
    if (s == "user")     return DemoConfig::USER;
    Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoConfig.cpp", 140).getStream()
        << "Invalid cameraMode: " << s;
    return DemoConfig::CAMERA_PLAYBACK;    
}

}  

namespace dice {
namespace hfe {

 
static int stub_9(int*) /* RECON: stub 33:44998 */ { int a[40]; stub_9(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_9(a); } return x+y+z; }  
DemoConfig::DemoConfig()
    : demoMode(PLAYBACK)
    , cameraMode(USER)
    , demoFile("")
    , cameraFile("")
    , renderFile("")
    , renderWidth(400)
    , renderHeight(300)
    , renderFps(30)
    , renderFieldOfView(90.0f)
    , renderCompressed(true)
    , renderPanorama(false)
    , numPanoramaSlices(0)
    , syncCameraAndDemo(true)
    , timeDemo(false)
    , renderStats(0)
    , vtuneFrame(-1)
    , vtuneRendering(false)
    , vtuneRepeatCount(1)
{
}

 
DemoConfig::~DemoConfig()
{
}

 
bool DemoConfig::sanityCheck() const
{
    if (demoMode == RENDER || demoMode == RENDERSOUND)
    {
        if (!io::fileManager->fileExists(demoFile))
            return fail(demoFile + " does not exist");
        if (!io::fileManager->fileExists(cameraFile))
            return fail(cameraFile + " does not exist");
    }
    if (demoMode == PLAYBACK)
    {
        if (!io::fileManager->fileExists(demoFile))
            return fail(demoFile + " does not exist");
        if (cameraMode == CAMERA_PLAYBACK && !io::fileManager->fileExists(cameraFile))
            return fail(cameraFile + " does not exist");
    }
    return true;
}

 
float DemoConfig::getFOV() const
{
    float rad = 0.017453292f * renderFieldOfView;
    return getAspect() * rad;
}

 
float DemoConfig::getAspect() const
{
    return (float)renderHeight / (float)renderWidth;
}

 
bool DemoConfig::fail(const std::string& msg) const
/* RECON: different 33:46330 */ {
    Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoConfig.cpp", 231)         
        << "DemoConfig sanity check failure: " << msg;
    return false;
}

 
static int stub_15(int*) /* RECON: stub 33:46330 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_15(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_15(a); } return x+y+z; }  
std::ostream& operator<<(std::ostream& os, const DemoConfig& c)
{
    os << "demo.demomode"           << (int)c.demoMode     << std::endl;    
    os << "demo.cameramode"         << (int)c.cameraMode   << std::endl;    
    os << "demo.demofile"           << c.demoFile          << std::endl;
    os << "demo.camerafile"         << c.cameraFile        << std::endl;
    os << "demo.renderfile"         << c.renderFile        << std::endl;
    os << "demo.renderwidth "       << c.renderWidth       << std::endl;
    os << "demo.renderheight "      << c.renderHeight      << std::endl;
    os << "demo.renderfps "         << c.renderFps         << std::endl;
    os << "demo.renderfieldofview " << c.renderFieldOfView << std::endl;
    os << "demo.rendercompressed "  << c.renderCompressed  << std::endl;
    os << "demo.renderpanorama "    << c.renderPanorama    << std::endl;
    os << "demo.numpanoramaslices " << c.numPanoramaSlices << std::endl;
    os << "demo.timedemo "          << c.timeDemo          << std::endl;
    os << "demo.renderstats "       << c.renderStats       << std::endl;
    os << "demo.vtuneframe "        << c.vtuneFrame        << std::endl;
    os << "demo.vtunerendering "    << c.vtuneRendering    << std::endl;    
    os << "demo.vtunerepeatcount "  << c.vtuneRepeatCount  << std::endl;
    os << "demo.synccameraanddemo"  << c.syncCameraAndDemo << std::endl;    
    return os;
}

 
 
std::istream& operator>>(std::istream& is, DemoConfig& c)
/* RECON: different 33:49925 */ {
    while (is.good() && !is.eof())
    {
        std::string t;
        is >> std::ws >> t;
        for (std::string::size_type i = 0; i < t.size(); ++i) t[i] = (char)tolower(t[i]);
        if      (t == "demo.demomode")          c.demoMode          = demoGetDemoMode(is);
        else if (t == "demo.cameramode")        c.cameraMode        = demoGetCameraMode(is);
        else if (t == "demo.demofile")          c.demoFile          = demoGetPath(is);
        else if (t == "demo.camerafile")        c.cameraFile        = demoGetPath(is);
        else if (t == "demo.renderfile")        c.renderFile        = demoGetPath(is);
        else if (t == "demo.renderwidth")       c.renderWidth       = demoGetInt(is);
        else if (t == "demo.renderheight")      c.renderHeight      = demoGetInt(is);
        else if (t == "demo.renderfps")         c.renderFps         = demoGetInt(is);
        else if (t == "demo.renderfieldofview") c.renderFieldOfView = demoGetFloat(is);
        else if (t == "demo.rendercompressed")  c.renderCompressed  = demoGetBool(is);
        else if (t == "demo.synccameraanddemo") c.syncCameraAndDemo = demoGetBool(is);
        else if (t == "demo.renderpanorama")    c.renderPanorama    = demoGetBool(is);
        else if (t == "demo.numpanoramaslices") c.numPanoramaSlices = demoGetInt(is);
        else if (t == "demo.timedemo")          c.timeDemo          = demoGetBool(is);
        else if (t == "demo.renderstats")       c.renderStats       = demoGetInt(is);
        else if (t == "demo.vtuneframe")        c.vtuneFrame        = demoGetInt(is);
        else if (t == "demo.vtunerendering")    c.vtuneRendering    = demoGetBool(is);
        else if (t == "demo.vtunerepeatcount")  c.vtuneRepeatCount  = demoGetInt(is);
        else if (t == "" || t == "rem")         demoGetString(is);    
        else
        {
            Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoConfig.cpp", 308)
                << "Syntax error in demo config: " << t;
            continue;
        }
    }
    if (c.demoMode == DemoConfig::RENDER && !c.renderCompressed)
        c.renderFile = getFixPath(c.renderFile, '/');
    return is;
}

 
bool loadDemoConfig(DemoConfig* config, const std::string& filename)
{
    std::string path = getFixPathDelimiters(filename, '\\');
    if (!path.empty())
    {
        std::ifstream file(path.c_str());
        if (file.good())
        {
            file >> *config;
            return true;
        }
    }
    return false;
}

}  
}  

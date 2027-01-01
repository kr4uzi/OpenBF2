/* RECON: partial 33:1130 */ #line 1 "Game/DemoRecorder/DemoRecorder.cpp"
 
 
 

#include <iostream>
#include "DemoRecorder.h"

#include "DemoHeader.h"
#include "DemoSpectatorCamera.h"
#include "../GameServer/ServerSettings.h"      
#include "../IGame.h"                          
#include "../../Core/Debug.h"                  
#include "../../Core/SystemInfo.h"             
#include "../../Core/System.h"                 
#include "../../IO/Console/Console.h"          
#include "../../IO/BitStream.h"                
#include "../../IO/File/FileManager.h"         
#include "../../IO/Stream/IStream.h"           
#include "../../IO/Stream/ZStream.h"           



namespace {

 
 
 
 
dice::hfe::io::IStream* openCompressedDemoFile(const std::string& path, bool forWrite, bool secondFlag = false)
{
    using namespace dice::hfe;

    io::IStream* const file = forWrite
        ? io::fileManager->open(path, static_cast<io::FileMode>(secondFlag ? 0 : 1),
                                static_cast<io::FileAccess>(2), 0)
        : io::fileManager->open(path, static_cast<io::FileMode>(2),
                                static_cast<io::FileAccess>(0), 0);
    if (!file)
        return 0;

     
    io::ZStream* const z = new io::ZStream(file, forWrite ? io::ZStream::ZSTREAMMODE_WRITE
                                                          : io::ZStream::ZSTREAMMODE_READ);
    file->release();                                      
    return z;
}

template <class T>
inline void writeValue(dice::hfe::io::IStream* stream, T value)
/* RECON: unverified */ {
    stream->write(&value, sizeof(value));
}

template <class T>
inline void readValue(dice::hfe::io::IStream* stream, T& value)
/* RECON: unverified */ {
    stream->read(&value, sizeof(value));
}

}  

 

 
 
namespace dice {
namespace hfe {

DemoRecorder::DemoRecorder(const std::string& configFile)
{
    DemoConfig config;
    loadConfig(&config, configFile);
    init(config);
}

 
 
DemoRecorder::DemoRecorder(const DemoConfig& config)
{
    init(config);
}

 
void DemoRecorder::init(const DemoConfig& config)
{
     
    byte84          = false;
    playbackPlaying = false;
    renderMode      = false;

    demoConfig = config;                                  

    zStreamFile         = 0;
    cameraStreamFile    = 0;
    byte54              = false;
    isOpenForRecordFlag = false;
    byte56              = false;
    cameraSuppressed    = false;

    demoHeader = new DemoHeader();                        

    visualUpdateB       = 0.0f;
    tickResynced        = false;
    frameHeaderRead     = false;
    frameTick           = 0;
    frameSize           = 0;
    bufferCapacity      = 0x40000;
    bufferData          = 0;
    demoSpectatorCamera = 0;
    endOfStream         = false;
    renderType          = 0;
    byte84              = false;

    if (!demoConfig.sanityCheck())
    {
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 123, "").getStream()
            << "Invalid demo configuration.";
        return;
    }

    bool inited;
    switch (demoConfig.demoMode)
    {
    case 0:  inited = initPlayback();    break;
    case 1:  inited = initRecord();      break;
    case 2:  inited = initRender();      break;
    case 3:  inited = initRenderSound(); break;
    default:
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 133, "").getStream()
            << "Invalid demo mode" << static_cast<int>(demoConfig.demoMode);
        return;
    }
    renderMode = inited;
}

 
 
 
 
void DemoRecorder::loadConfig(DemoConfig* out, const std::string& file)
{
    loadDemoConfig(out, file);
}

namespace {
 
void runDemoCameraConfig(const char* file)
/* RECON: unverified */ {
    io::mainConsole->run(file, "", "", "", "", "", "", "", "", io::Console::ignoredString_);    
}
}  

 
 
 
bool DemoRecorder::initRecord()
/* RECON: different 33:51243 */ {
    if (!openRecordStream(demoConfig.demoFile))
        return false;

    if (demoConfig.cameraMode == 1)
    {
        demoSpectatorCamera = new DemoSpectatorCamera(this);          
        if (!recordCameraToStream(demoConfig.cameraFile))
            return false;
        runDemoCameraConfig("Settings/demo-recordcam.con");
    }
    return true;
}

 
 
 
 
 
bool DemoRecorder::initPlayback()
/* RECON: different 33:38224 */ {
    demoSpectatorCamera = new DemoSpectatorCamera(this);              
    if (!openPlaybackStream(demoConfig.demoFile))
        return false;

    switch (demoConfig.cameraMode)
    {
    case 0:
        return true;
    case 1:
        if (!recordCameraToStream(demoConfig.cameraFile))
            return false;
        runDemoCameraConfig("Settings/demo-recordcam.con");
        return true;
    case 2:
        if (!playCameraFromStream(demoConfig.cameraFile))
            return false;
        runDemoCameraConfig("Settings/demo-playcam.con");
        return true;
    default:
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 192, "")
            << "Invalid camera mode: " << static_cast<int>(demoConfig.cameraMode);
        return false;
    }
}

 
 
 
bool DemoRecorder::initRenderSound()
/* RECON: different 33:43994 */ {
    demoSpectatorCamera = new DemoSpectatorCamera(this);              
    if (!openPlaybackStream(demoConfig.demoFile))
        return false;
    if (!playCameraFromStream(demoConfig.cameraFile))
        return false;
    runDemoCameraConfig("Settings/demo-recordcam.con");
    return true;
}

 
 
static int stub_12(int*) /* RECON: stub 33:58661 */ { int a[40]; a[0] = 0; a[1] = 0; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }  
bool DemoRecorder::openRecordStream(const std::string& path)
{
    if (zStreamFile)
        return false;

    zStreamFile = openCompressedDemoFile(path, true, false);
    if (!zStreamFile)
    {
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 300, "")
                << "Failed to open demo file " << path;
        return false;
    }

    isOpenForRecordFlag = true;

    demoHeader->version    = 3153;
    demoHeader->serverName = serverSettings->m_configFile;
    demoHeader->dateTime   = systemInfo()->getDateTimeString();         
    demoHeader->mapName    = game->getCurrentMapName();                 

    demoHeader->writeTo(zStreamFile);
    return true;
}

 
 
 
 
bool DemoRecorder::openPlaybackStream(const std::string& path)
{
    if (zStreamFile)
        return false;
    if (!bufferData)
    {
        bufferData = new unsigned char[bufferCapacity];
        if (!bufferData)
            return false;
    }
    zStreamFile = openCompressedDemoFile(path, false, false);
    if (!zStreamFile)
    {
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 330, "")
                << "Failed to open demo file " << path;
        return false;
    }

    isOpenForRecordFlag = false;
    if (!demoHeader->readFrom(zStreamFile))
    {
        close();
        return false;
    }
    demoSpectatorCamera->setPlaybackMode(false);
    demoSpectatorCamera->setPlaybackStream(0);
    return true;
}

 
 
 
bool DemoRecorder::recordCameraToStream(const std::string& path)
{
    cameraStreamFile = openCompressedDemoFile(path, true, false);
    if (!cameraStreamFile)
    {
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 355, "")
            << "Failed to open camera file " << path << " for writing. It probably exist already.";
        return false;
    }
    byte56           = true;
    cameraSuppressed = false;
    demoSpectatorCamera->setPlaybackStream(0);
    demoSpectatorCamera->setRecordStream(cameraStreamFile);
    return true;
}

 
bool DemoRecorder::playCameraFromStream(const std::string& path)
{
    cameraStreamFile = openCompressedDemoFile(path, false);
    if (!cameraStreamFile)
        return false;
    byte56           = false;
    cameraSuppressed = true;
    demoSpectatorCamera->setPlaybackMode(true);
    demoSpectatorCamera->setPlaybackStream(cameraStreamFile);
    return true;
}

 
 
static int stub_16(int*) /* RECON: stub 33:25001 */ { int a[40]; a[0] = 0; a[1] = 0; stub_16(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_16(a); } return x+y+z; }  
bool DemoRecorder::readData(int tick, io::BitStream* stream)
{
    BF_ASSERT(stream);
    const bool read = internalReadData(tick, stream);
    if (!read && cameraStreamFile && demoConfig.syncCameraAndDemo)
    {
        cameraStreamFile->release();                               
        cameraStreamFile = 0;
        if (demoSpectatorCamera)
        {
            demoSpectatorCamera->setRecordStream(0);
            demoSpectatorCamera->setPlaybackStream(0);
        }
    }
    return read;
}

 
 
 
 
 
bool DemoRecorder::internalReadData(int tick, io::BitStream* stream)
{
    if (!zStreamFile || endOfStream)
        return false;

    if (!frameHeaderRead)
    {
        for (;;)
        {
            if (!readNextFrameHeader())
            {
                endOfStream = true;
                return false;
            }
            if (frameTick != -2)
                break;
            handleSpecialPacket(static_cast<DemoRecorderSpecialPacket>(frameSize));
        }
    }

    if (frameTick != -1)
    {
        if (!tickResynced || frameTick - tick > 100)
        {
            WorldPref::resetTickCount(static_cast<unsigned int>(frameTick));
            tick         = WorldPref::getTickCount();
            tickResynced = true;
        }
        if (frameTick > tick)
        {
            stream->setBuffer(bufferData, 0);
            stream->resetPositions();
            stream->setReadMode();
            return true;
        }
    }

    const unsigned int got = zStreamFile->read(bufferData, frameSize);    
    if (got != frameSize)
    {
        endOfStream = true;
        return false;
    }
    stream->setBuffer(bufferData, got);
    stream->resetPositions();
    stream->setReadMode();
    frameHeaderRead = false;
    return true;
}

 
 
 
bool DemoRecorder::readNextFrameHeader()
{
    BF_ASSERT(zStreamFile);
    if (!zStreamFile->getAvailableBytes())                             
        return false;
    readValue(zStreamFile, frameTick);
    readValue(zStreamFile, frameSize);
    if (frameSize > bufferCapacity)
    {
        frameHeaderRead = false;
        return false;
    }
    frameHeaderRead = zStreamFile->getAvailableBytes() != 0;
    return frameHeaderRead;
}



bool DemoRecorder::initRender()
/* RECON: different 33:16274 */ {
    demoSpectatorCamera = new DemoSpectatorCamera(this);
    renderType = 1;
    if (!openPlaybackStream(demoConfig.demoFile))
        return false;
    if (!playCameraFromStream(demoConfig.cameraFile))
        return false;
    runDemoCameraConfig("Settings/demo-playcam.con");
    return true;
}

void DemoRecorder::handleSpecialPacket(DemoRecorderSpecialPacket packet)
{
    switch (packet)
    {
    case DemoRecorderSpecialPacket_InitialState:
        if (renderType == 1)
            renderType = 2;
        break;
    default:
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 563, "")
            << "Invalid special packet " << static_cast<int>(packet);
        break;
    }
}

void DemoRecorder::writeData(int tick, io::BitStream* stream)
{
    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 588, "")
            << "Writing demo data for tick " << tick;

    const unsigned char* const buffer = stream->getBuffer();
    const unsigned int bits = stream->m_highWaterBits;
    const unsigned int wholeBytes = bits >> 3;
    const unsigned int bytes = (bits & 7) ? wholeBytes + 1 : wholeBytes;
    if (!bytes)
        return;

    writeValue(zStreamFile, tick);
    writeValue(zStreamFile, bytes);
    zStreamFile->write(buffer, bytes);
}

 
void DemoRecorder::restartPlayback()
{
    if (!isOpenForPlayback())
        return;
    close();
    init(demoConfig);
    playbackPlaying = true;
}

void DemoRecorder::writeFakePacketData(io::BitStream* stream, int tick)
{
    BF_ASSERT(stream);
    const unsigned char* const buffer = stream->getBuffer();
    const unsigned int bits = stream->m_highWaterBits;
    unsigned int bytes = (bits >> 3) + 1;
    if ((bits & 7) == 0)
        bytes = bits >> 3;

    writeValue(zStreamFile, tick);
    writeValue(zStreamFile, bytes);
    zStreamFile->write(buffer, bytes);
}

 
 
 

 
 
DemoRecorder::~DemoRecorder()
{
    close();
    delete demoSpectatorCamera;
    delete[] bufferData;
    delete demoHeader;
}

 
 
 
void DemoRecorder::stopCameraRecording()
{
    close();
}

 


void DemoRecorder::close()
{
    if (zStreamFile)
    {
        zStreamFile->release();                           
        zStreamFile = 0;
    }
    if (cameraStreamFile)
    {
        cameraStreamFile->release();
        cameraStreamFile = 0;
    }
    endOfStream  = false;
    tickResynced = false;

    if (demoSpectatorCamera)
    {
        demoSpectatorCamera->setPlaybackStream(0);
        demoSpectatorCamera->setRecordStream(0);
    }
}

const DemoHeader* DemoRecorder::getHeader() const
{
    return demoHeader;
}

void DemoRecorder::setHeader(const DemoHeader& header)
{
    *demoHeader = header;
}

bool DemoRecorder::isOpenForRecord() const
{
    return zStreamFile != 0 && isOpenForRecordFlag;
}


 
bool DemoRecorder::isOpenForPlayback() const
{
    return zStreamFile != 0 && !isOpenForRecordFlag;
}

bool DemoRecorder::isRenderingSound() const
{
    return demoConfig.demoMode == 3;
}

bool DemoRecorder::startRenderMovie()
{
    if (renderType != 2)
        return false;
    renderType = 3;
    return true;
}

bool DemoRecorder::isRenderingToFile() const
{
    return renderType == 3;
}
static int stub_33(int*) /* RECON: stub 33:23395 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_33(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_33(a); } return x+y+z; }
void DemoRecorder::writeEndOfStream(int tick)
{
    if (!zStreamFile)
        return;

    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 604, "")
            << "Writing end of stream at tick " << tick;

    writeValue(zStreamFile, tick);
    writeValue(zStreamFile, 0);
}

void DemoRecorder::writeSpecialPacket(DemoRecorderSpecialPacket packet)
{
    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/DemoRecorder/DemoRecorder.cpp", 596, "")
            << "Writing special packet " << static_cast<int>(packet);

    writeValue(zStreamFile, -2);
    writeValue(zStreamFile, static_cast<int>(packet));
}

 
 
 

void DemoRecorder::updateTicks(int ticks)
{
    if (demoSpectatorCamera)
        demoSpectatorCamera->updateTicks(ticks);
}

void DemoRecorder::demoVisualUpdate(float a, float b)
{
    if (!cameraSuppressed)
        demoSpectatorCamera->demoVisualUpdate(a);
    visualUpdateB = b;
}

 
void DemoRecorder::addPlayerInput(const io::PlayerInput& input)
{
    if (isOpenForPlayback())
        playerInputs.push_back(input);
}

void DemoRecorder::handlePlayerInput(float deltaTime)
{
    while (playerInputs.size() != 0)
    {
        internalHandlePlayerInput(playerInputs.front(), deltaTime);
        playerInputs.pop_front();
    }
}


void DemoRecorder::internalHandlePlayerInput(const io::PlayerInput& input, float deltaTime)
{
    if (demoSpectatorCamera && !byte54)
        demoSpectatorCamera->handlePlayerInput(input, deltaTime);
}


void DemoRecorder::getPlaybackMatrixAndFOV(Mat4* matrix, float* fov)
{
    if (demoSpectatorCamera)
        demoSpectatorCamera->getPlaybackMatrixAndFOV(matrix, fov, visualUpdateB);
}

 
bool DemoRecorder::quit() const
{
    return demoSpectatorCamera ? demoSpectatorCamera->getEOF() : false;
}

bool DemoRecorder::nextCamera()                
{
    return demoSpectatorCamera ? demoSpectatorCamera->nextCamera() : false;
}

bool DemoRecorder::nextPlayer()                
{
    return demoSpectatorCamera ? demoSpectatorCamera->nextPlayer() : false;
}

bool DemoRecorder::previousPlayer()            
{
    return demoSpectatorCamera ? demoSpectatorCamera->previousPlayer() : false;
}

int DemoRecorder::getCurrentDemoPlayerId()     
{
    return demoSpectatorCamera ? demoSpectatorCamera->getCurrentDemoPlayerId() : -1;
}

bool DemoRecorder::getIsFreeFlying()           
{
    return demoSpectatorCamera ? demoSpectatorCamera->getIsFreeFlying() : false;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:1136 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }

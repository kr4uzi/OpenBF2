#line 1 "Game/DemoRecorder/DemoRecorder.h"
 
 
 

#ifndef GAME_DEMORECORDER_DEMORECORDER_H      
#define GAME_DEMORECORDER_DEMORECORDER_H

#include <list>
#include <string>

#include "../../Math/Mat4.h"       

#include "DemoConfig.h"                       
#include "../../IO/Input/PlayerInput.h"       

namespace dice {
namespace hfe {

namespace io { class BitStream; class IStream; }

class DemoHeader;

class DemoSpectatorCamera;                    


#ifndef ENUMDEF_DemoRecorderSpecialPacket
#define ENUMDEF_DemoRecorderSpecialPacket
enum DemoRecorderSpecialPacket
{
    DemoRecorderSpecialPacket_InitialState = 0
};
#endif


class DemoRecorder
{
public:
     
     
     
    explicit DemoRecorder(const DemoConfig& config);
    explicit DemoRecorder(const std::string& configFile);      
    ~DemoRecorder();

    static void loadConfig(DemoConfig* out, const std::string& file);    

     
    void init(const DemoConfig& config);
    bool initRecord();
    bool initPlayback();
    bool initRender();
    bool initRenderSound();

     
    bool openPlaybackStream(const std::string& path);
    bool recordCameraToStream(const std::string& path);
    bool playCameraFromStream(const std::string& path);
    bool readData(int tick, io::BitStream* stream);
    void restartPlayback();

     
    bool openRecordStream(const std::string& path);
    void writeData(int tick, io::BitStream* stream);
    void writeFakePacketData(io::BitStream* stream, int tick);
    void writeSpecialPacket(DemoRecorderSpecialPacket packet);
    void writeEndOfStream(int tick);
    void close();

    const DemoHeader* getHeader() const;
    void setHeader(const DemoHeader& header);
    void stopCameraRecording();

     
    bool isOpenForRecord() const;
    bool isOpenForPlayback() const;
    bool isRenderingSound() const;
    bool isRenderingToFile() const;
    bool startRenderMovie();

     
    bool quit() const;
    void updateTicks(int ticks);
    void handlePlayerInput(float deltaTime);
    void addPlayerInput(const io::PlayerInput& input);
    void demoVisualUpdate(float a, float b);
    void getPlaybackMatrixAndFOV(Mat4* matrix, float* fov);
    bool nextCamera();
    bool nextPlayer();
    bool previousPlayer();
    int  getCurrentDemoPlayerId();
    bool getIsFreeFlying();

     
     
      bool         renderMode;           
      DemoConfig   demoConfig;           
      std::string  string44;             
      std::string  string48;             
      io::IStream* zStreamFile;          
      io::IStream* cameraStreamFile;     
      bool         byte54;               
      bool         isOpenForRecordFlag;  
      bool         byte56;               
      bool         cameraSuppressed;     
      DemoHeader*  demoHeader;           
      bool         tickResynced;         
      bool         frameHeaderRead;      
      int          frameTick;            
      unsigned int frameSize;            
      unsigned int bufferCapacity;       
      unsigned char* bufferData;         
      DemoSpectatorCamera* demoSpectatorCamera;    
      bool         endOfStream;          
      float        visualUpdateB;        
      std::list<io::PlayerInput> playerInputs;      
      int          renderType;           
      bool         byte84;               
      bool         playbackPlaying;      

private:
    bool internalReadData(int tick, io::BitStream* stream);
    bool readNextFrameHeader();
    void handleSpecialPacket(DemoRecorderSpecialPacket packet);
    void internalHandlePlayerInput(const io::PlayerInput& input, float deltaTime);

    DemoRecorder(const DemoRecorder&);                         
    DemoRecorder& operator=(const DemoRecorder&);
};

}  
}  

#endif  

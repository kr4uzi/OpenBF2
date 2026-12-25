/* RECON: partial */ #line 1 "Platform/InputScript.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
#ifndef PLATFORM_INPUTSCRIPT_H
#define PLATFORM_INPUTSCRIPT_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {
namespace inputscript {

 
 
class IInputScriptSink
{
public:
     
     
    virtual void scriptKey(unsigned short keyCode, bool down, const std::u16string& text) = 0;
     
    virtual void scriptMouseTo(float x, float y) = 0;
     
    virtual void scriptMouseBy(float dx, float dy) = 0;
    virtual void scriptButton(int button, bool down) = 0;
    virtual void scriptWheel(int delta) = 0;             
     
    virtual std::u16string scriptKeyCharacter(unsigned short keyCode, bool shift) = 0;
    virtual void scriptQuit() = 0;
protected:
    ~IInputScriptSink() /* RECON: unverified */ {}
};

 
 
 
 
 
typedef bool (*ScriptQueryFn)(const char* target, float viewPos[3], float viewFwd[3], float targetPos[3]);
void setScriptQuery(ScriptQueryFn fn);

class InputScript
{
public:
     
    bool loadFromEnvironment();
    bool active() const /* RECON: unverified */ { return m_active; }
     
    void tick(IInputScriptSink& sink);

     
     
    bool takeCaptureRequest(std::string& label);
     
    void requestCapture(const std::string& label);

private:
    
#ifndef ENUMDEF_Op
#define ENUMDEF_Op
enum Op
    {
        OpWaitFrames, OpWaitMs, OpWaitLog, OpKeyDown, OpKeyUp, OpText, OpMoveTo, OpMoveBy,
        OpButtonDown, OpButtonUp, OpWheel, OpCapture, OpLog, OpQuit, OpTimeout, OpEnd,
        OpAim, OpFace, OpWalkTo, OpWaitLogElse, OpLabel
    };
#endif

    struct Step
    {
        Op op;
        int line;
        int a, b;
        float x, y;
        std::string text;
        std::string label;           
        std::u16string chars;
    };

    bool parse(const std::string& path);
    bool parseLine(const std::string& line, int number);
    void addKeyPress(unsigned short keyCode, bool shift, const std::u16string& text, int line, int holdMs);
    void addWaitFrames(int frames, int line);
    void addWaitMs(int ms, int line);
    bool expandText(const std::u16string& text, int line);
    bool logContains(const std::string& needle);
    void report(const char* fmt, ...) const;
    void finish(const char* why);
     
    bool steer(Step& s, IInputScriptSink& sink);

    bool m_active;
    bool m_finished;
    std::vector<Step> m_steps;
    std::size_t m_pc;
    unsigned long m_frame;
     
    bool m_waiting;
    unsigned long m_waitFrame;
    double m_waitStart;
    double m_timeoutSeconds;
    double m_startSeconds;
     
    std::string m_logPath;
    std::string m_logTail;                
    long long m_logOffset;
     
    IInputScriptSink* m_sink;
    std::vector<std::string> m_captures;
    bool m_shiftHeld;
    float m_pointerScale;          
     
    float m_gainX;    
    float m_lastYaw;
    bool m_haveLast;
    bool m_walkKeyDown;
    unsigned long m_steerFrame;
};

InputScript& inputScript();

 
 
namespace keys {
bool lookup(const std::string& name, unsigned short& code);
 
std::u16string controlCharacters(unsigned short code);
bool isModifier(unsigned short code);
bool isShift(unsigned short code);
unsigned short leftShift();
unsigned short grave();           
unsigned short enter();
unsigned short w();               
}  

}  
}  
}  


 
 
extern "C" bool openbf2InputScriptTakeCapture(char* label, unsigned long size);

#endif  

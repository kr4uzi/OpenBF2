/* RECON: partial 33:1060 */ #line 1 "Game/Main/BF2Log.cpp"
 
 
 

#include "BF2Log.h"
#include <cctype>
#include "../../Core/System.h"

#include <cstdlib>        
#include <iostream>       
#include <set>            
#include <sstream>        

#include "../../IO/Console/Console.h"    
#include "../../IO/File/File.h"          
#include "../../IO/File/FileManager.h"   
#include "../../IO/Stream/IStream.h"     
#include "../Utility/BuildNrUtil.h"      
#include "../Utility/Vars.h"             

namespace dice {
namespace hfe {

namespace {
 
void convertToValidFilename(std::string* name)
{
    for (unsigned int i = 0; i < name->size(); ++i)
    {
        const char c = (*name)[i];
        if (!std::isalnum(c) && c != '_' && c != '.' && c != '/' && c != '\\')
            (*name)[i] = '_';
    }
}
}

namespace memory {
 
void register_err_callback(void (*callback)(bool, const char*));
void register_err_callback(void (*  )(bool, const char*)) { }
}

 
 
void memoryDebugCallback(bool ok, const char* text);

 
 
BF2Log::BF2Log()
    : m_debugCallbackDisabled(false)         
    , m_doNotDisplayErrorWindow(false)       
    , m_exitInsteadOfErrorWindow(true)       
    , m_debugOutputOnlyToFile(false)         
    , m_logFileName("")
    , m_logFile(0)                           
    , m_pureLogFile(0)                       
{
     
     
    memory::register_err_callback(&memoryDebugCallback);
#if DEDICATED
     
    m_exitInsteadOfErrorWindow = false;
#endif
}

 
static int stub_4(int*) /* RECON: stub 33:43256 */ { int a[40]; a[0] = 0; a[1] = 0; stub_4(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_4(a); } return x+y+z; }  
BF2Log::~BF2Log()
{
    if (m_logFile)                                                   
    {
        m_logFile->close();
        delete m_logFile;
    }
    if (m_pureLogFile)                                               
    {
        m_pureLogFile->close();
        delete m_pureLogFile;
    }

    memory::register_err_callback(0);
    setDebugCallback(static_cast<DebugType>(0), 0, 0);               
    setDebugCallback(static_cast<DebugType>(2), 0, 0);               
    setDebugCallback(static_cast<DebugType>(3), 0, 0);               
    setDebugCallback(static_cast<DebugType>(5), 0, 0);               
    setDebugCallback(static_cast<DebugType>(1), 0, 0);               
    setDebugCallback(static_cast<DebugType>(6), 0, 0);               
    setDebugCallback(static_cast<DebugType>(8), 0, 0);               
}

 
bool BF2Log::initLogFiles(const std::string&  )
{
    char buffer[368];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)buffer;
    return true;
}

 
 
bool BF2Log::getDebugCallbackDisabled() const    { return m_debugCallbackDisabled; }
void BF2Log::setDebugCallbackDisabled(bool v)
{
    char buffer[312];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)buffer;
    m_debugCallbackDisabled = v;
}
void BF2Log::setDoNotDisplayErrorWindow(bool v)  { m_doNotDisplayErrorWindow = v; }
bool BF2Log::getDoNotDisplayErrorWindow() const  { return m_doNotDisplayErrorWindow; }
void BF2Log::setExitInsteadOfErrorWindow(bool)   { m_exitInsteadOfErrorWindow = false; }
bool BF2Log::getExitInsteadOfErrorWindow() const { return m_exitInsteadOfErrorWindow; }

 
void BF2Log::setDebugOutputOnlyToFile(bool value) { m_debugOutputOnlyToFile = value; }
bool BF2Log::getDebugOutputOnlyToFile() const { return m_debugOutputOnlyToFile; }

 
void BF2Log::setLogInsteadOfAssert(bool enabled, const std::string& fileName)
{
    if (enabled)
        m_logFileName = fileName;
    else
        m_logFileName = "";
}

 
static int stub_15(int*) /* RECON: stub 33:18279 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_15(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_15(a); } return x+y+z; }  
bool BF2Log::initDebugCallback()
{
    setDebugCallback(static_cast<DebugType>(0), &BF2Log::debugCallback, this);    
    setDebugCallback(static_cast<DebugType>(2), &BF2Log::debugCallback, this);    
    setDebugCallback(static_cast<DebugType>(3), &BF2Log::debugCallback, this);    
    setDebugCallback(static_cast<DebugType>(5), &BF2Log::debugCallback, this);    
    setDebugCallback(static_cast<DebugType>(1), &BF2Log::debugCallback, this);    
    setDebugCallback(static_cast<DebugType>(6), &BF2Log::debugCallback, this);    
    setDebugCallback(static_cast<DebugType>(8), &BF2Log::debugCallback, this);    

    return true;
}

 
 
 
void BF2Log::addPureLogEntry(const std::string& entry)
{
    if (m_pureLogFile && m_pureLogFile->isOpen())
        m_pureLogFile->write(entry);
}

void BF2Log::addLogEntry(DebugType type, const std::string& entry)
{
#if defined(_WIN32)
    if (type == DebugTypeAssert || type == DebugTypeError || type == DebugTypeDxAssert)
        addCrashDumpAssertInfo(entry);
#endif
    if (m_logFile && m_logFile->isOpen())
        m_logFile->write(entry);
}

 
 
 
 
namespace {

void rotateOne(io::File* file, std::string& name,
               const std::string& prefix, const std::string& suffix)
/* RECON: unverified */ {
    if (!file || !file->isOpen())
        return;

    file->close();

    const std::string target = prefix + "Logs/" + name + suffix + ".log";
    if (io::fileManager->fileExists(target))             
        io::fileManager->deleteFile(target);             

    const std::string source = prefix + "Logs/" + name + ".log";
    if (!io::fileManager->moveFile(source, target))      
        return;                                          

    name.append(suffix);                                 
    file->open(prefix + "Logs/" + name + ".log",
               io::IFileSystem::FILEMODE_READ, io::IFileSystem::FILEACCESS_2, 0);
    file->seek(io::SEEKORIGIN_END, 0);                   
}

}  

void BF2Log::renameAndReOpenPureLog(const std::string& prefix, const std::string& tag)
/* RECON: different 33:38251 */ {
    const std::string suffix = "_" + tag;                

    rotateOne(m_pureLogFile, m_pureLogName, prefix, suffix);    
    rotateOne(m_logFile,     m_logName,     prefix, suffix);    
}

 
 
void BF2Log::displayErrorWindow(const std::string& text, DebugType type)
{
    flushWrite();

    if (type == DebugTypeError || *Vars::getInt("hack-ignore-asserts", 0) != 1)
    {
        std::cerr << "FATAL ERROR: " << text << std::endl;
        exit(1);
    }
}

 
 
void BF2Log::flushWrite()
{
    if (m_logFile && m_logFile->isOpen())
        m_logFile->getStream()->flushWrite();

    if (m_pureLogFile && m_pureLogFile->isOpen())
        m_pureLogFile->getStream()->flushWrite();
}

 
static bool sStoreCaption = false;
namespace {
std::set<std::string> g_supressions;
}

 
 
 
 
void BF2Log::debugCallback(DebugType type, const std::string& module,
                           const std::string&  , int line,
                           const std::string& func, const std::string& text,
                           const std::string& fullFileName, void* data)
/* RECON: different 33:54711 */ {
    BF2Log* log = 0;
    if (data)
    {
        log = static_cast<BF2Log*>(data);
        if (log->getDebugCallbackDisabled())
        {
            if (type <= DebugTypeWarning || type == DebugTypeLog)
                return;                              
        }
    }

    std::string typeName;
    switch (type)                                    
    {
    case DebugTypeDebug:    typeName = "Debug";     break;
    case DebugTypeInfo:     typeName = "Info";      break;
    case DebugTypeWarning:  typeName = "Warning";   break;
    case DebugTypeAssert:   typeName = "Assert";    break;
    case DebugTypeDxAssert: typeName = "DxAssert";  break;
    case DebugTypeError:    typeName = "Error";     break;
    case DebugTypeLog:      typeName = "Log";       break;
    default:                break;                   
    }

    std::ostringstream out;                          
    out << fullFileName << '(' << line << "): " << typeName << ": " << module << ": ";
    if (type == DebugTypeAssert)
        out << "(" << func << ") ";
    out << text << std::endl;

    if (log)
    {
        if (type == DebugTypeLog)
        {
            std::string entry(text);                 
            entry.append(1, '\n');
            log->addPureLogEntry(entry);
        }
        else
        {
            log->addLogEntry(type, out.str());
        }
    }

    switch (type)                                    
    {
    case DebugTypeInfo:
        if (io::mainConsole)
        {
            std::string entry(text);
            entry.append(1, '\n');
            io::mainConsole->output(entry);
        }
        break;

    case DebugTypeWarning:
    {
        std::ostringstream warning;
        warning << typeName << '[' << module << "] : " << text << std::endl;
        if (io::mainConsole)
            io::mainConsole->output(warning.str());
        break;
    }

    case DebugTypeAssert:                            
    case DebugTypeError:
    {
        std::ostringstream caption;                  
        std::ostringstream msg;
        msg << "Debug assertion failed!" << std::endl << std::endl;

        std::string buildDate("implement unix date here");
        std::string buildNr(BuildNrUtil::getBuildNrString());
        msg << "Version: " << buildNr << " Build date:" << buildDate << std::endl;

        msg << "Module: " << module << std::endl;
        msg << "File: " << fullFileName << std::endl;
        msg << "Line: " << line << std::endl << std::endl;

        if (!func.empty())
            msg << "Expression: " << func << std::endl;
        if (!text.empty())
            msg << "Text: " << text << std::endl;
        msg << std::endl;

         
        msg << "Current confile:" << io::mainConsole->getWorkingFile();
        msg << std::endl;

        if (log)
        {
            log->addPureLogEntry(msg.str());

            if (log->getDoNotDisplayErrorWindow())
            {
                if (log->getExitInsteadOfErrorWindow())
                    exit(0);                         
            }
            else
            {
                log->displayErrorWindow(msg.str(), type);    
            }

            if (sStoreCaption)                       
            {
                g_supressions.insert(caption.str());
                sStoreCaption = false;
            }
        }
        break;
    }

    case DebugTypeDxAssert:
    {
        std::ostringstream msg;
        msg << "Debug assertion failed!" << std::endl << std::endl;
        msg << "Module: " << module << std::endl;
        msg << "File: " << fullFileName << std::endl;
        msg << "Line: " << line << std::endl << std::endl;

        if (!text.empty())
            msg << "Text: " << text << std::endl;
        if (!func.empty())
        {
            std::string hres = func.substr(0, func.find('\n'));
            msg << "Hres: " << hres << std::endl;
        }
        if (!func.empty())
        {
            std::string errorString = func.substr(func.find('\n') + 1);
            msg << "ErrorString: " << errorString;   
        }
        msg << std::endl;

        if (log)
        {
            log->addPureLogEntry(msg.str());

            if (log->getDoNotDisplayErrorWindow())
            {
                if (log->getExitInsteadOfErrorWindow())
                    exit(0);
            }
            else
            {
                log->displayErrorWindow(msg.str(), DebugTypeAssert);    
            }
        }
        break;
    }

    default:
        break;
    }
}

void memoryDebugCallback(bool ok, const char* text)
/* RECON: different 33:12427 */ {
    if (!ok)
        Debug(DEBUGTYPE_7, "Game/Main/BF2Log.cpp", 688) << text;
}

}  
}  

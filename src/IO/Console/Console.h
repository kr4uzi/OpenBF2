/* RECON: partial */ #line 1 "IO/Console/Console.h"
 

#ifndef IO_CONSOLE_CONSOLE_H         
#define IO_CONSOLE_CONSOLE_H

#include <string>
#include <deque>
#include <map>
#include <vector>
#include <list>
#include <sstream>

 
 
 
#include "../File/IFileSystem.h"

namespace dice {
namespace hfe {


#ifndef ENUMFWD_AccessType
#define ENUMFWD_AccessType
enum AccessType {};
#endif
               
                                     

namespace io {

class ConsoleCompiler;
class GameInput;

 
class Console
{
public:
     
    static std::string ignoredString_;

    virtual ~Console() {}

     
     
    virtual void setConsoleCompiler(ConsoleCompiler*) = 0;                             
    virtual void executeLine(const std::string& cmd, std::string& out,
                             bool outputToConsole, bool outputError,
                             bool addToHistory, bool, bool) = 0;                      
    virtual void executeLines(const std::list<std::string>&, std::list<std::string>&,
                              bool, bool, bool) = 0;                                   
    virtual void output(const std::string&) = 0;                                       
    virtual void updateAsciiKey(char) = 0;                                             
    virtual void updateGameInput(const GameInput&) = 0;                                
    virtual void updateKeyMacros(const GameInput&) = 0;                                
    virtual void getLines(int, std::vector<std::string>&) const = 0;                   
    virtual bool run(const std::string& file, const std::string& a1, const std::string& a2,
                     const std::string& a3, const std::string& a4, const std::string& a5,
                     const std::string& a6, const std::string& a7, const std::string& a8,
                     std::string& out) = 0;                                             
    virtual bool runFullAccess(const std::string& file, const std::string& a1,
                               const std::string& a2, const std::string& a3,
                               const std::string& a4, const std::string& a5,
                               const std::string& a6, const std::string& a7,
                               const std::string& a8, std::string& out) = 0;            
    virtual bool include(const std::string& file, const std::string& a1,
                         const std::string& a2, const std::string& a3,
                         const std::string& a4, const std::string& a5,
                         const std::string& a6, const std::string& a7,
                         const std::string& a8, std::string& out) = 0;                  
    virtual bool bindKeyToConsoleScript(int key, const std::string& script) = 0;        
    virtual void setExitCallBack(void (*fn)(void*), void* userData) = 0;                
    virtual void update(char, std::string&, std::vector<std::string>&) = 0;             
    virtual bool addVariable(const std::string& name, const std::string& value) = 0;    
    virtual bool addConstant(const std::string& name, const std::string& value) = 0;    
    virtual std::string listVariables(const std::string& filter) = 0;                   
    virtual std::string listConstants(const std::string& filter) = 0;                   
    virtual void setEchoErrors(bool) = 0;                                               
    virtual bool getEchoErrors() const = 0;                                             
    virtual void setEcho(bool) = 0;                                                     
    virtual bool getEcho() const = 0;                                                   
    virtual void setMaxLineSize(int) = 0;                                               
    virtual int getMaxLineSize() const = 0;                                             
    virtual void setMaxHistorySize(int) = 0;                                            
    virtual int getMaxHistorySize() const = 0;                                          
    virtual void setMaxCommandHistorySize(int) = 0;                                     
    virtual int getMaxCommandHistorySize() const = 0;                                   
    virtual void setUseRelativePaths(bool) = 0;                                         
    virtual bool getUseRelativePaths() const = 0;                                       
    virtual void setAllowMultipleFileLoad(bool) = 0;                                    
    virtual bool getAllowMultipleFileLoad() const = 0;                                  
    virtual const std::string& getWorkingPath() const = 0;                              
    virtual void setWorkingPath(const std::string&) = 0;                                
    virtual const std::string& getWorkingFile() const = 0;                              
    virtual std::string getWorkingFileAndLine() const = 0;                              
    virtual void setAccess(int) = 0;                                                    
    virtual int getAccess() const = 0;                                                  
    virtual void setCurrentLine(std::string&) = 0;                                      
     
    virtual void setConsoleActive(bool active);
     
    virtual bool getConsoleActive();
                                                                                        
    virtual void loadCommandHistory(const std::string&);
    virtual void saveCommandHistory(const std::string&);
    virtual void addAutoComplArgument(const std::string&) = 0;                          
    virtual void removeAutoComplArgument(const std::string&) = 0;                       
    virtual void setHandleCommandHook(bool (*hook)(const char*, int)) = 0;              
protected:
      bool m_consoleActive;    
};

 
 
bool console_expr(const std::string& lhs, const std::string& op, const std::string& rhs,
                  std::string& error);

class OldConsole : public Console
{
public:
     
    OldConsole();
     
    ~OldConsole() ;

     
     
    void setConsoleCompiler(ConsoleCompiler*) ;
     
    virtual void executeLine(const std::string& cmd, std::string& out,
                             bool outputToConsole, bool outputError,
                             bool addToHistory, bool, bool) ;
     
     
    void executeLines(const std::list<std::string>&, std::list<std::string>&,
                      bool, bool, bool) ;
     
    void output(const std::string&) ;
     
    void updateAsciiKey(char) ;
     
    void updateGameInput(const GameInput&) ;
     
    void updateKeyMacros(const GameInput&) ;                                
     
    void getLines(int, std::vector<std::string>&) const ;
     
    bool run(const std::string& file, const std::string& a1, const std::string& a2,
             const std::string& a3, const std::string& a4, const std::string& a5,
             const std::string& a6, const std::string& a7, const std::string& a8,
             std::string& out) ;
     
    bool runFullAccess(const std::string& file, const std::string& a1, const std::string& a2,
                       const std::string& a3, const std::string& a4, const std::string& a5,
                       const std::string& a6, const std::string& a7, const std::string& a8,
                       std::string& out) ;
     
    bool include(const std::string& file, const std::string& a1, const std::string& a2,
                 const std::string& a3, const std::string& a4, const std::string& a5,
                 const std::string& a6, const std::string& a7, const std::string& a8,
                 std::string& out) ;
     
     
     
    bool bindKeyToConsoleScript(int key, const std::string& script) ;
     
    void setExitCallBack(void (*fn)(void*), void* userData) ;
     
    void update(char, std::string&, std::vector<std::string>&) ;
     
     
    bool addVariable(const std::string& name, const std::string& value) ;
     
    bool addConstant(const std::string& name, const std::string& value) ;
     
     
    std::string listVariables(const std::string& filter) ;
     
    std::string listConstants(const std::string& filter) ;
     
    void setEchoErrors(bool) ;                                              
     
    bool getEchoErrors() const ;                                            
     
    void setEcho(bool) ;                                                    
     
    bool getEcho() const ;                                                  
     
    void setMaxLineSize(int) ;                                              
     
    int getMaxLineSize() const ;                                            
     
     
    void setMaxHistorySize(int) ;
     
    int getMaxHistorySize() const ;                                         
     
    void setMaxCommandHistorySize(int) ;
     
    int getMaxCommandHistorySize() const ;                                  
     
    void setUseRelativePaths(bool) ;                                        
     
    bool getUseRelativePaths() const ;                                      
     
    void setAllowMultipleFileLoad(bool) ;                                   
     
    bool getAllowMultipleFileLoad() const ;                                 
     
    const std::string& getWorkingPath() const ;                             
     
    void setWorkingPath(const std::string&) ;                               
     
    const std::string& getWorkingFile() const ;                             
     
    std::string getWorkingFileAndLine() const ;
     
    void setAccess(int) ;
     
    int getAccess() const ;                                                 
     
    void setCurrentLine(std::string&) ;
     
    void loadCommandHistory(const std::string&) ;                           
    void saveCommandHistory(const std::string&) ;                           
     
     
     
     
    void addAutoComplArgument(const std::string&) ;                         
    void removeAutoComplArgument(const std::string&) ;                      
     
    void setHandleCommandHook(bool (*hook)(const char*, int)) ;

     
     
     
     
    int  handleCommand(const std::string& cmd, std::string& result, AccessType access);
     
    int  getArgs(std::istringstream& in, std::string* out, std::string* raw,
                 int maxArgs, std::string& error, int expandFrom);
     
    bool exchangeVarsAndConsts(const std::string& token, std::string& out,
                               std::string& error);
     
    bool exchangeVariable(const std::string& name, std::string& out);
     
    bool exchangeConstant(const std::string& name, std::string& out);
     
    void pushOutputLine(const std::string& line);

     
     
     
     
     
    bool isDispatchingArchiveScript() const /* RECON: unverified */ { return m_fromArchive && m_depth > 0; }

     
     
    bool setVariable(const std::string& name, const std::string& value);
     
    bool calcBooleanExpr(const std::string& lhs, const std::string& op,
                         const std::string& rhs, bool& result, std::string& error);
    int addAlias(std::string&, std::string&, std::string&);
     
    void addToCommandHistory(const std::string&);
     
     
     
     
    void autoCompletion();
    void setPrompt(const std::string&);
     
     
    bool incDepth();
     
    bool decDepth();

     
     
    struct Level
    {
     
        Level();
     
        void reset();

         
        std::map<std::string, std::string, NoCaseStringCompare> m_variables;
         
        std::map<std::string, std::string, NoCaseStringCompare> m_constants;

         
         
        bool m_unknown18;

         
        std::list<std::string> m_lines1C;

         
        int  m_whileDepth;

         
        std::string m_string24;
        std::string m_string28;
        std::string m_string2C;

         
        int  m_beginRemDepth;
        int  m_beginNoExecutionDepth;

         
        int  m_unknown38;

         
         
        bool m_executing;
        bool m_branchTaken;
        bool m_ifOpen;
        bool m_elseSeen;

         
        bool m_returning;
    };

private:
    struct BucketHash  // [CHOSEN, not recovered] invented helper struct, name guessed
    {
        BucketHash() /* RECON: unverified */ {}
    };

    struct BucketTable
    {
        BucketTable(unsigned int count = 3011, const BucketHash& hash = BucketHash())
            : m_bucketCount(count)
            , m_hash(hash)
        /* RECON: unverified */ {
            m_buckets = new void*[m_bucketCount];
            for (unsigned int i = 0; i < m_bucketCount; ++i)
                m_buckets[i] = 0;
        }

        ~BucketTable()
        /* RECON: unverified */ {
            delete[] m_buckets;
        }

        void** m_buckets;
        unsigned int m_bucketCount;
        const BucketHash& m_hash;
    };

      ConsoleCompiler* m_consoleCompiler;
      BucketTable      m_commandBuckets;

     
      std::deque<std::string> m_lines;
      int              m_maxHistorySize;
     
      int              m_linesWritten;
      std::deque<std::string> m_commandHistory;     
      int              m_maxCommandHistorySize;
      char             m_currentLineBuffer[132];    
      int              m_maxLineSize;
     
     
     
     
      int              m_currentLineLength;
      bool             m_fullAccess;
      std::string      m_prompt;

     
      int              m_scrollPageSize;    
     
     
      int              m_scrollPage;
      int              m_historyCursor;
      bool             m_useRelativePaths;
      std::string      m_workingPath;
      std::string      m_workingFile;
      bool             m_allowMultipleFileLoad;
     
     
     
      int              m_access;                    

     
      std::string      m_keyBindings[12];

     
      void           (*m_exitCallBack)(void*);
      void*            m_exitCallBackData;
      int              m_autoComplLength;
      bool             m_autoComplNoDot;
      int              m_autoComplPresses;
     
     
     
     
     
      bool             m_pendingExtendedKey;
      bool             m_echoErrors;
      bool             m_echo;

      std::string      m_currentScript;             
      int              m_currentScriptLine;         
     
     
     
     
      Level            m_levels[10];
      Level*           m_currentLevel;  
      int              m_depth;         

      bool             m_fromArchive;  
     
    std::map<std::string, std::string, NoCaseStringCompare> m_aliases;

      int              m_unknown438;
      BucketTable      m_aliasBuckets;
      std::map<std::string, bool> m_autoComplArguments;

      std::string      m_outputRedirectFile;  
      bool             m_outputRedirectAppend;      
                                                             
                                                             
      bool           (*m_handleCommandHook)(const char*, int);
     
};

 
extern OldConsole* mainConsole;

 
 
extern OldConsole* g_executingConsole;

}  
}  
}  

#endif  

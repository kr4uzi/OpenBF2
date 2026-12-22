#line 1 "Game/PunkBuster/PbGlue.h"
 
 
 
 
 
 
 
 
 
 
 
#ifndef GAME_PUNKBUSTER_PBGLUE_H
#define GAME_PUNKBUSTER_PBGLUE_H

 
void  PbClientInitialize(void* instance);               
void  PbClientConnect();                                
 
void  PbClientSendDisableEvent();                        
char* PbClAddEvent(int type, int length, char* data);   
void  PbClientTrapConsole(char* command, int length);   
void  PbClientProcessEvents();                          

 
void  PbServerInitialize();                             
void  PbServerTrapConsole(char* command, int length);   
void  PbServerProcessEvents();                          
void  PbServerForceProcess();                           
char* PbSvAddEvent(int type, int clientIndex, int length, char* data);   
void  PbSvAddStatEvent(int clientIndex, char* first, char* second);      
void  PbServerCompleteCommand(char* text, int length);  
void  PbPassConnectString(char* first, char* second);   
char* PbAuthClient(char* address, int flag, char* keyHash);   
void  PbCaptureConsoleOutput(char* text);               
extern "C" bool isPbSvEnabled();                        
void  EnablePbSv();                                     
void  DisablePbSv();                                    
void* PbServerGlueObject();                             

 
 
char* PB_basepath();                                    
char* PB_homepath();                                    
void  PB_set_cl_punkbuster(int value);                  
void  PB_set_sv_punkbuster(int value);                  
int   PB_maxClients();                                  
int   PB_getPlayerInfo(int index, char* info);          
void  PB_outputText(char* text);                        
void  PB_issueConsoleCommand(char* command);            
void  PB_DropClient(int index, char* reason);           
void  PB_sv_sendToClient(int index, char* data, int length);   
void  PB_cl_sendToServer(char* data, int length);       
void  PB_sendUDPPacket(char* address, unsigned short port, char* data, int length);   
char* PB_getVersion();                                  
int   PB_GlQuery(char*);                                
void  PB_handlePacket(char* data, int length, const char* from);   
char* PB_examineSetting(char* name);                    
bool  PB_get_sv_punkbusterInstalled();                  

#endif

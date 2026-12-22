#line 1 "VoipServer/VoipResult.h"
 
 
 
 
 
 
 

#ifndef BF2_VOIPSERVER_VOIPRESULT_H    
#define BF2_VOIPSERVER_VOIPRESULT_H

namespace VOIP {


#ifndef ENUMDEF_VRESULT
#define ENUMDEF_VRESULT
enum VRESULT
{
    VRESULT_SUCCESS       =  1,    
    VRESULT_FAILURE       = -1,    
    VRESULT_INVALID_STATE = -4,    
    VRESULT_AUTH_FAILED   = -7     
};
#endif


}  

#endif  

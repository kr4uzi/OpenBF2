#line 1 "IO/Network/ProtocolLayer/PResult.h"
 

#ifndef IO_NETWORK_PROTOCOLLAYER_PRESULT_H            
#define IO_NETWORK_PROTOCOLLAYER_PRESULT_H

#include <iosfwd>

namespace dice {
namespace hfe {
namespace io {

 
 

#ifndef ENUMDEF_PResult
#define ENUMDEF_PResult
enum PResult {
    PResult_0  = 0,             
    PResult_1  = 1,             
    PResult_8  = 8,             
    PResult_9  = 9,             
    PResult_6  = 6,             
    PResult_10 = 10,            
                                
    PResult_11 = 11,            
                                
    PResult_13 = 13,            
    PResult_14 = 14             
                                
};
#endif


std::ostream& operator<<(std::ostream&, PResult);

}  
}  
}  

#endif  

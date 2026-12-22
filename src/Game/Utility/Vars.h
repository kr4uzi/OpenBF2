#line 1 "Game/Utility/Vars.h"
 
 
 
 
 

#ifndef GAME_UTILITY_VARS_H      
#define GAME_UTILITY_VARS_H

#include <string>

#include "../../Math/Vec3.h"      

namespace dice {
namespace hfe {

 
class Vars
{
public:
     
     
    static int*         getInt   (const char* name, int defaultValue = 0);
    static float*       getFloat (const char* name, float defaultValue = 0.0f);
    static Vec3*  getVec3  (const char* name, const Vec3& defaultValue);
     
    static const char*  getString(const char* name, const char* defaultValue = 0);

     
    static int                queryInt   (const char* name);    
    static float              queryFloat (const char* name);    
    static const Vec3&  queryVec3  (const char* name);    
    static const char*        queryString(const char* name);    

     
     
    static bool  setValue(const char* name, const char* value);

     
    static std::string  get(std::string name);
    static bool         set(std::string name, std::string value);

     
     
    static std::string  list(const std::string& filter);

     
    static void  enableProfiling(bool enable);
};

}  
}  

#endif  

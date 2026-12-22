#line 1 "Game/Objects/Game/OrderMarker.h"
 
 
 
 
 
 
 

#ifndef GAME_OBJECTS_GAME_ORDERMARKER_H
#define GAME_OBJECTS_GAME_ORDERMARKER_H

#include "../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {

struct SquadOrder;

namespace world {

class IObject;

class OrderMarker
{
public:
    OrderMarker(SquadOrder& order, int markerId);
    ~OrderMarker();

private:
      WeakPtr<IObject> m_object;
      SquadOrder*      m_order;
      int              m_markerId;
};

#if defined(_WIN64) || defined(__LP64__)
 

#else


#endif

}  
}  
}  

#endif  

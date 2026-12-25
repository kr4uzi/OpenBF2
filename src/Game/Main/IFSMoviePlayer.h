#line 1 "Game/Main/IFSMoviePlayer.h"
 
 
#ifndef GAME_MAIN_IFSMOVIEPLAYER_H
#define GAME_MAIN_IFSMOVIEPLAYER_H
#include "../../Core/IBase.h"
#include <string>
#if !DEDICATED
namespace dice { namespace hfe {

class IFSMoviePlayer : public IBase
{
public:
     
     
    virtual bool load(std::string path) = 0;
     
    virtual void releaseAll() = 0;
     
     
    virtual void drawFrame() = 0;
     
     
    virtual bool finished() = 0;
     
};

} }
#endif
#endif

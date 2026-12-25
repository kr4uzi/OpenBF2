#line 1 "Menu/HudWidescreen.h"
 
 
#ifndef MENU_HUDWIDESCREEN_H
#define MENU_HUDWIDESCREEN_H
#include "../Core/BuildConfig.h"
#if !DEDICATED
#include <string>
namespace dice { namespace meme { class System; struct Rect; } }
namespace dice { namespace hfe { namespace hud { namespace widescreen {
 
void configureMod(const std::string& modPath);
 
void attach(meme::System*);
void detach(meme::System*);
bool enabled(meme::System*);
 
void updateViewport(meme::System*, float pixelWidth, float pixelHeight);
float width(meme::System*);
float edgeOffset(meme::System*);

 
const char* parentFor(const std::string& name);
bool makeMovable(const std::string& name);
 
void adjustBounds(meme::System*, const char* name, meme::Rect&);
} } } }
#endif
#endif

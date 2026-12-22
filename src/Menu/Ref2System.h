/* RECON: partial */ #line 1 "Menu/Ref2System.h"
 
#ifndef MENU_REF2SYSTEM_H
#define MENU_REF2SYSTEM_H

#include "../Core/BuildConfig.h"
#if !DEDICATED
#include "../External/BFMeme/System.h"
#include "../IO/Input/GameInput.h"
#include "../Core/IBase.h"
#include "../GeomMisc/MenuRend/IMemeTexture.h"
#include <map>
#include <string>

namespace dice { namespace hfe { namespace menu {
class Font;                                         

 
 
class ILocaleLookup : public IBase
{
public:
    virtual std::wstring lookup(int id) = 0;
};

 
 
class Ref2OutputStream : public meme::OStream
{
public:
    int write(const void* buffer, int count) ;
};

class Ref2System : public meme::System
{
public:
    Ref2System(float width, float height);
    ~Ref2System() ;
    meme::TypeDescriptor* getType() ;
    unsigned int getObjectSize() ;
    bool init() ;                         
    bool close() ;                        
    void setSize(float, float) ;           
    bool update(float delta) ;            
    bool paint() ;
    meme::OStream* getOutputStream() ;
    meme::IStream* createInputStream(const char*) ;  
    meme::OStream* createOutputStream(const char*) ;
     
    bool drawCharacter(int, meme::FontHandle, meme::Quad*) ;
    bool getGlyphMetrics(int, meme::FontHandle, meme::GlyphMetrics*) ;
    float getKerning(int, int, meme::FontHandle) ;
    float getFontHeight(meme::FontHandle) ;  
    meme::FontHandle loadFont(const char*) ;
    const char* getFontName(meme::FontHandle) ;
    bool drawTexture(meme::TextureHandle, meme::Quad*) ;
    meme::TextureHandle loadTexture(const char*, bool) ;  
    void releaseTexture(meme::TextureHandle) ;
    const char* getTextureName(meme::TextureHandle) ;
    float getTextureWidth(meme::TextureHandle) ;
    float getTextureHeight(meme::TextureHandle) ;  
    void beginPaint() ;                    
    void endPaint() ;                      
    bool preUpdate(float delta) ;          
    void sizeChanged(const float* oldSize, const float* newSize) ;  
     
    IBase* getRenderView() /* RECON: unverified */ { return m_renderView; }  
     
    IBase* getPreviousRenderView() /* RECON: unverified */ { return m_previousRenderView; }  
    void setInput(const io::GameInput& input, int user);  
     
    void refreshHudLayout();
     
    std::wstring lookupString(int id)
    /* RECON: unverified */ { return m_field684 ? m_field684->lookup(id) : std::wstring(); }

private:
    friend struct Ref2SystemLocaleFixture;
     
    void prepareRenderView();
    void prepareViewMatrix();

    std::map<std::string, Font*> m_fonts;            
    geom::IMemeTexture* m_textureList;             
    geom::IMemeTexture* m_blankTexture;            
    Ref2OutputStream m_output;                     
    io::GameInput m_inputs[4];                     
    float m_inputStates[4][16];                    
    float m_renderWidth, m_renderHeight;           
    IBase* m_renderView;                           
    IBase* m_previousRenderView;                   
    IBase* m_renderer;                             
    ILocaleLookup* m_field684;                      
    unsigned char m_textureFlags;                 
    uint32_t m_field68c;
};

} } }
#endif
#endif

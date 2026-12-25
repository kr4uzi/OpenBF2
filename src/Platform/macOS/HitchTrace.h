/* RECON: partial */ #line 1 "Platform/macOS/HitchTrace.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#pragma once
#if defined(__APPLE__) || (defined(__linux__) && defined(BF2_GFX_DXVK))
#include <chrono>

namespace bf2hitch {


#ifndef ENUMDEF_Category
#define ENUMDEF_Category
enum Category {
    FxRequest,       
    FxWait,          
    ShaderCreate,    
    MetalLibrary,    
    MetalPipeline,   
    MetalState,      
    TextureCreate,   
    Capture,         
    GpuWait,         
    Drawable,        
    MetalLibraryReady,   
    MetalPipelineReady,  
    CategoryCount
};
#endif


bool enabled();
double seconds();
 
void add(Category category, double ms, const char* detail = 0);
void request(const char* outcome, double ms, const char* key);
void build(double ms, const char* key);
void note(const char* text);
 
void section(int index, double ms);
void frame(bool inGame);

class Scope {
public:
    explicit Scope(Category category, const char* detail = 0)
        : category_(category), detail_(detail), armed_(enabled()) /* RECON: unverified */ {
        if (armed_) start_ = std::chrono::steady_clock::now();
    }
    ~Scope() /* RECON: unverified */ {
        if (armed_) add(category_, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start_).count(), detail_);
    }
    void detail(const char* text) /* RECON: unverified */ { detail_ = text; }
    Scope(const Scope&) ;
    Scope& operator=(const Scope&) ;
private:
    Category category_;
    const char* detail_;
    bool armed_;
    std::chrono::steady_clock::time_point start_;
};

}  
#endif

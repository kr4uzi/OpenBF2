#line 1 "Platform/Gfx/Metal/EffectShaders.h"
 
 
 
#ifndef BF2_METAL_EFFECTSHADERS_H
#define BF2_METAL_EFFECTSHADERS_H
#include <cstddef>
#include <cstdint>
#include <memory>
namespace bf2fx { struct Shader; }
namespace bf2metal {
 
 
 
 
class ShaderOffer {
public:
    explicit ShaderOffer(std::shared_ptr<const bf2fx::Shader> record);
    ~ShaderOffer();
    ShaderOffer(const ShaderOffer&) ;
    ShaderOffer& operator=(const ShaderOffer&) ;
     
    static std::shared_ptr<const bf2fx::Shader> take(const uint32_t* tokens, std::size_t bytes);
};
 
 
 
 
std::shared_ptr<const bf2fx::Shader> translateRuntimeShader(const uint32_t* tokens, std::size_t bytes,
                                                            bool vertex);
 
std::size_t shaderLength(const uint32_t* tokens);
 
 
 
 
void createFinishedEffectShaders();
 
 
 
bool drawTraceEnabled();
void setDrawTraceLabel(const char* label);
const char* drawTraceLabel();
}
#endif

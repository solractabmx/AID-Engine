#pragma once
#include <GLES3/gl3.h>
#include <cstdint>
#include <string>

namespace aid2d::render {
struct GpuCapabilities { int major=3, minor=0, maxTextureSize=0, maxTextureUnits=0, maxVertexAttribs=0, maxVertexUniformVectors=0, maxFragmentUniformVectors=0; bool uintIndices=false, depthTexture=false, halfFloatColor=false, timerQuery=false, anisotropic=false; float maxAnisotropy=1.0f; std::string vendor, renderer, version, extensions; };
struct RenderStatistics { std::uint64_t frame=0, drawCalls=0, triangles=0, vertices=0, visibleObjects=0, culledObjects=0, textureBinds=0, shaderSwitches=0; float cpuFrameMs=0.0f, cpuSubmitMs=0.0f, fps=0.0f; void resetFrame(){drawCalls=triangles=vertices=visibleObjects=culledObjects=textureBinds=shaderSwitches=0;} };
class RenderDevice {
public:
 bool initialize(); void shutdown(); bool isReady() const{return ready_;} bool recover(); const GpuCapabilities& capabilities() const{return caps_;} std::uint64_t contextGeneration() const{return generation_;} void invalidateContext();
private: bool ready_=false; std::uint64_t generation_=0; GpuCapabilities caps_{};
};
class RenderContext {
public: explicit RenderContext(RenderDevice* d=nullptr):device_(d){} void setDevice(RenderDevice* d){device_=d;} bool valid() const{return device_&&device_->isReady();} RenderDevice* device() const{return device_;}
private: RenderDevice* device_=nullptr;
};
class RenderState { public: void beginFrame(); void setDepthTest(bool enabled); void setBlend(bool enabled); void setCull(bool enabled); void apply(); private: bool depth_=true,blend_=false,cull_=true,dirty_=true; };
}

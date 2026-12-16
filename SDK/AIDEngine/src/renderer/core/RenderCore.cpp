#include "RenderCore.h"
#include <cstring>
namespace aid2d::render {
bool RenderDevice::initialize(){ if(ready_) return true; const char* v=reinterpret_cast<const char*>(glGetString(GL_VENDOR)); const char* r=reinterpret_cast<const char*>(glGetString(GL_RENDERER)); const char* ver=reinterpret_cast<const char*>(glGetString(GL_VERSION)); const char* ext=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS)); if(!v||!r||!ver) return false; caps_.vendor=v;caps_.renderer=r;caps_.version=ver;if(ext)caps_.extensions=ext; GLint n=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&n);caps_.maxTextureSize=n;glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&n);caps_.maxTextureUnits=n;glGetIntegerv(GL_MAX_VERTEX_ATTRIBS,&n);caps_.maxVertexAttribs=n;glGetIntegerv(GL_MAX_VERTEX_UNIFORM_VECTORS,&n);caps_.maxVertexUniformVectors=n;glGetIntegerv(GL_MAX_FRAGMENT_UNIFORM_VECTORS,&n);caps_.maxFragmentUniformVectors=n;caps_.uintIndices=true;caps_.depthTexture=true;caps_.halfFloatColor=caps_.extensions.find("EXT_color_buffer_half_float")!=std::string::npos||caps_.extensions.find("EXT_color_buffer_float")!=std::string::npos;caps_.timerQuery=caps_.extensions.find("EXT_disjoint_timer_query")!=std::string::npos;caps_.anisotropic=caps_.extensions.find("EXT_texture_filter_anisotropic")!=std::string::npos;ready_=true;++generation_;return true;}
void RenderDevice::shutdown(){ready_=false;caps_=GpuCapabilities{};}
bool RenderDevice::recover(){shutdown();return initialize();}
void RenderDevice::invalidateContext(){ready_=false;}
void RenderState::beginFrame(){dirty_=true;apply();}
void RenderState::setDepthTest(bool e){if(depth_!=e){depth_=e;dirty_=true;}}
void RenderState::setBlend(bool e){if(blend_!=e){blend_=e;dirty_=true;}}
void RenderState::setCull(bool e){if(cull_!=e){cull_=e;dirty_=true;}}
void RenderState::apply(){if(!dirty_)return;(depth_?glEnable:glDisable)(GL_DEPTH_TEST);(blend_?glEnable:glDisable)(GL_BLEND);(cull_?glEnable:glDisable)(GL_CULL_FACE);dirty_=false;}
}

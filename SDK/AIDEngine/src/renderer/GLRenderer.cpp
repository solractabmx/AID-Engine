#include "../../include/renderer/GLRenderer.h"
#include "../../include/renderer/pipeline/Visibility.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <android/log.h>

namespace aid2d {
namespace {
#define LOG_TAG "Doom3DRenderer"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

struct Vertex { float x,y,z,u,v,nx,ny,nz; };
constexpr float kPi = 3.14159265358979323846f;

void addFace(std::vector<Vertex>& out,
             float ax,float ay,float az,float bx,float by,float bz,
             float cx,float cy,float cz,float dx,float dy,float dz,
             float nx,float ny,float nz) {
    out.push_back({ax,ay,az,0,0,nx,ny,nz}); out.push_back({bx,by,bz,1,0,nx,ny,nz}); out.push_back({cx,cy,cz,1,1,nx,ny,nz});
    out.push_back({ax,ay,az,0,0,nx,ny,nz}); out.push_back({cx,cy,cz,1,1,nx,ny,nz}); out.push_back({dx,dy,dz,0,1,nx,ny,nz});
}
std::vector<Vertex> cubeVertices() {
    std::vector<Vertex> v; v.reserve(36);
    addFace(v,-.5f,-.5f,.5f,.5f,-.5f,.5f,.5f,.5f,.5f,-.5f,.5f,.5f,0,0,1);
    addFace(v,.5f,-.5f,-.5f,-.5f,-.5f,-.5f,-.5f,.5f,-.5f,.5f,.5f,-.5f,0,0,-1);
    addFace(v,-.5f,-.5f,-.5f,-.5f,-.5f,.5f,-.5f,.5f,.5f,-.5f,.5f,-.5f,-1,0,0);
    addFace(v,.5f,-.5f,.5f,.5f,-.5f,-.5f,.5f,.5f,-.5f,.5f,.5f,.5f,1,0,0);
    addFace(v,-.5f,.5f,.5f,.5f,.5f,.5f,.5f,.5f,-.5f,-.5f,.5f,-.5f,0,1,0);
    addFace(v,-.5f,-.5f,-.5f,.5f,-.5f,-.5f,.5f,-.5f,.5f,-.5f,-.5f,.5f,0,-1,0);
    return v;
}
float dot3(float ax,float ay,float az,float bx,float by,float bz) { return ax*bx+ay*by+az*bz; }
void normalize3(float& x,float& y,float& z) { const float n=std::sqrt(x*x+y*y+z*z); if(n>0.00001f){x/=n;y/=n;z/=n;} }
}

GLRenderer::Mat4 GLRenderer::multiply(const Mat4& a,const Mat4& b) const {
    Mat4 r{};
    for(int c=0;c<4;++c) for(int row=0;row<4;++row)
        r.v[c*4+row]=a.v[0*4+row]*b.v[c*4+0]+a.v[1*4+row]*b.v[c*4+1]+a.v[2*4+row]*b.v[c*4+2]+a.v[3*4+row]*b.v[c*4+3];
    return r;
}
GLRenderer::Mat4 GLRenderer::perspective(float fov,float aspect,float n,float f) const {
    Mat4 m{}; const float q=1.0f/std::tan(fov*0.5f);
    m.v[0]=q/aspect; m.v[5]=q; m.v[10]=(f+n)/(n-f); m.v[11]=-1.0f; m.v[14]=(2.0f*f*n)/(n-f); return m;
}
GLRenderer::Mat4 GLRenderer::lookAt(float ex,float ey,float ez,float cx,float cy,float cz) const {
    float fx=cx-ex,fy=cy-ey,fz=cz-ez; normalize3(fx,fy,fz);
    float sx=fy*0.0f-fz*1.0f, sy=fz*0.0f-fx*0.0f, sz=fx*1.0f-fy*0.0f; normalize3(sx,sy,sz);
    float ux=sy*fz-sz*fy, uy=sz*fx-sx*fz, uz=sx*fy-sy*fx;
    Mat4 m{};
    m.v[0]=sx; m.v[1]=ux; m.v[2]=-fx;
    m.v[4]=sy; m.v[5]=uy; m.v[6]=-fy;
    m.v[8]=sz; m.v[9]=uz; m.v[10]=-fz;
    m.v[12]=-dot3(sx,sy,sz,ex,ey,ez); m.v[13]=-dot3(ux,uy,uz,ex,ey,ez); m.v[14]=dot3(fx,fy,fz,ex,ey,ez); m.v[15]=1.0f;
    return m;
}
GLRenderer::Mat4 GLRenderer::model(float x,float y,float z,float sx,float sy,float sz,float ry) const {
    Mat4 m{}; const float c=std::cos(ry),s=std::sin(ry);
    m.v[0]=c*sx; m.v[2]=-s*sx; m.v[5]=sy; m.v[8]=s*sz; m.v[10]=c*sz;
    m.v[12]=x; m.v[13]=y; m.v[14]=z; m.v[15]=1.0f; return m;
}

bool GLRenderer::createProgram() {
    const char* vs = R"GLSL(#version 300 es
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec3 aNormal;
uniform mat4 uMVP; uniform mat4 uModel; uniform mat3 uNormalMatrix; uniform vec2 uUVScale;
out vec2 vUV; out vec3 vNormal; out vec3 vWorldPos;
void main(){
    vec4 world=uModel*vec4(aPos,1.0);
    gl_Position=uMVP*vec4(aPos,1.0);
    vWorldPos=world.xyz; vUV=aUV*uUVScale;
    vNormal=normalize(uNormalMatrix*aNormal);
}
)GLSL";
    const char* fs = R"GLSL(#version 300 es
precision highp float;
precision highp int;
in vec2 vUV; in vec3 vNormal; in vec3 vWorldPos;
uniform sampler2D uTexture;
uniform vec4 uTint;
uniform int uUnlit;
uniform float uMetallic; uniform float uRoughness; uniform float uOcclusion; uniform vec3 uEmissive;
uniform float uAmbient;
uniform int uLightCount;
uniform vec3 uLightPos[16];
uniform vec3 uLightColor[16];
uniform vec2 uLightParams[16];
uniform int uLightType[16];
uniform vec3 uLightDir[16];
uniform vec2 uLightCone[16];
uniform vec3 uCameraPosition;
uniform vec3 uFogColor;
uniform vec4 uFogParams;
uniform vec2 uFogExtra;
uniform vec3 uCameraForward;
uniform float uMuzzle;
uniform float uCeiling;
out vec4 fragColor;

// Smooth windowed falloff: reaches exactly zero at the light range.
float falloff(float d,float range,float k){
    float q=d/range;
    float w=clamp(1.0-q*q*q*q,0.0,1.0);
    return w*w/(1.0+k*d*d);
}
// Narkowicz ACES filmic curve.
vec3 aces(vec3 x){
    return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0);
}

const float PI=3.14159265359;
float distributionGGX(vec3 N,vec3 H,float roughness){
    float a=roughness*roughness; float a2=a*a;
    float NdotH=max(dot(N,H),0.0); float NdotH2=NdotH*NdotH;
    float d=NdotH2*(a2-1.0)+1.0;
    return a2/max(PI*d*d,0.000001);
}
float geometrySchlickGGX(float NdotV,float roughness){
    float r=roughness+1.0; float k=(r*r)/8.0;
    return NdotV/max(NdotV*(1.0-k)+k,0.000001);
}
float geometrySmith(vec3 N,vec3 V,vec3 L,float roughness){
    return geometrySchlickGGX(max(dot(N,V),0.0),roughness)*
           geometrySchlickGGX(max(dot(N,L),0.0),roughness);
}
vec3 fresnelSchlick(float cosTheta,vec3 F0){
    return F0+(1.0-F0)*pow(clamp(1.0-cosTheta,0.0,1.0),5.0);
}
vec3 evaluateLight(vec3 N,vec3 V,vec3 L,vec3 radiance,vec3 albedo,float metallic,float roughness){
    vec3 H=normalize(V+L);
    float NdotL=max(dot(N,L),0.0),NdotV=max(dot(N,V),0.0);
    if(NdotL<=0.0 || NdotV<=0.0)return vec3(0.0);
    vec3 F0=mix(vec3(0.04),albedo,metallic);
    vec3 F=fresnelSchlick(max(dot(H,V),0.0),F0);
    float D=distributionGGX(N,H,roughness);
    float G=geometrySmith(N,V,L,roughness);
    vec3 specular=(D*G*F)/max(4.0*NdotV*NdotL,0.001);
    vec3 kS=F; vec3 kD=(vec3(1.0)-kS)*(1.0-metallic);
    return (kD*albedo/PI+specular)*radiance*NdotL;
}
void main(){
    vec4 tex=texture(uTexture,vUV);
    vec4 base=tex*uTint;
    if(base.a<0.025)discard;
    if(uUnlit==1){fragColor=base;return;}
    vec3 albedo=pow(max(base.rgb,vec3(0.0)),vec3(2.2));
    float metallic=clamp(uMetallic,0.0,1.0);
    float roughness=clamp(uRoughness,0.04,1.0);
    vec3 N=normalize(vNormal);
    // Two-sided opaque room pass: correct the lighting normal on back faces
    // (notably the underside of ceiling slabs).
    if(!gl_FrontFacing) N=-N;
    vec3 V=normalize(uCameraPosition-vWorldPos);
    vec3 Lo=vec3(0.0);
    for(int i=0;i<16;i++){
        if(i>=uLightCount)break;
        vec3 L; float attenuation=1.0;
        if(uLightType[i]==1){
            L=normalize(-uLightDir[i]);
        } else {
            vec3 delta=uLightPos[i]-vWorldPos;
            float distanceToLight=length(delta);
            float range=max(uLightParams[i].y,0.001);
            if(distanceToLight>=range)continue; // skip the BRDF cost
            L=delta/max(distanceToLight,0.0001);
            attenuation=falloff(distanceToLight,range,0.30);
            if(uLightType[i]==2){
                float cone=dot(normalize(vWorldPos-uLightPos[i]),normalize(uLightDir[i]));
                float spot=clamp((cone-uLightCone[i].y)/max(uLightCone[i].x-uLightCone[i].y,0.001),0.0,1.0);
                attenuation*=spot*spot;
            }
        }
        vec3 radiance=uLightColor[i]*uLightParams[i].x*attenuation;
        Lo+=evaluateLight(N,V,L,radiance,albedo,metallic,roughness);
    }
    // Player headlamp: soft cone along the view direction.
    vec3 fromEye=vWorldPos-uCameraPosition;
    float eyeDistance=length(fromEye);
    float cone=smoothstep(0.78,0.97,dot(fromEye/max(eyeDistance,0.0001),uCameraForward));
    vec3 lamp=vec3(1.0,0.95,0.86)*3.2*(0.25+0.75*cone)*falloff(eyeDistance,18.0,0.05);
    Lo+=evaluateLight(N,V,V,lamp,albedo,metallic,roughness);
    // Muzzle flash briefly lights the surroundings.
    if(uMuzzle>0.01){
        vec3 delta=uCameraPosition+uCameraForward*0.9-vWorldPos;
        float d=length(delta);
        vec3 flash=vec3(1.0,0.58,0.22)*14.0*uMuzzle*falloff(d,10.0,0.25);
        Lo+=evaluateLight(N,V,delta/max(d,0.0001),flash,albedo,metallic,roughness);
    }
    // Hemisphere ambient: cool from above, warm bounce from the floor.
    vec3 hemi=mix(vec3(0.42,0.32,0.24),vec3(0.58,0.66,0.85),N.y*0.5+0.5);
    // Cheap contact shading where walls meet floor and ceiling.
    float corner=1.0;
    if(abs(N.y)<0.5){
        corner=mix(0.45,1.0,smoothstep(0.0,0.8,vWorldPos.y))*
               mix(0.60,1.0,smoothstep(0.0,0.7,uCeiling-vWorldPos.y));
    }
    float occlusion=clamp(uOcclusion,0.0,1.0)*corner;
    vec3 ambient=albedo*hemi*(uAmbient*1.3)*occlusion;
    vec3 color=ambient+Lo*mix(1.0,corner,0.6)+uEmissive;
    // Exposure, filmic tone mapping, then sRGB output conversion.
    color=aces(color*1.45);
    color=pow(max(color,vec3(0.0)),vec3(1.0/2.2));
    float distanceToCamera=length(uCameraPosition-vWorldPos);
    float fog=0.0;
    if(uFogParams.x>0.5) {
        if(uFogParams.y<0.5) fog=clamp((distanceToCamera-uFogParams.w)/max(uFogExtra.x-uFogParams.w,0.001),0.0,1.0);
        else if(uFogParams.y<1.5) fog=1.0-exp(-uFogParams.z*distanceToCamera);
        else if(uFogParams.y<2.5) { float d=uFogParams.z*distanceToCamera; fog=1.0-exp(-(d*d)); }
        else { float h=max(0.0,vWorldPos.y-uFogExtra.y); fog=(1.0-exp(-uFogParams.z*distanceToCamera))*exp(-h*0.15); }
    }
    color=mix(color,uFogColor,clamp(fog,0.0,1.0));
    // Screen-door dithering hides banding in dark gradients.
    color+=(fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-0.5)/255.0;
    fragColor=vec4(color,base.a);
}
)GLSL";
    auto compile=[](GLenum type,const char* src)->GLuint {
        GLuint sh=glCreateShader(type);
        if (!sh) { LOGE("glCreateShader failed for stage 0x%x", static_cast<unsigned int>(type)); return 0; }
        glShaderSource(sh,1,&src,nullptr);
        glCompileShader(sh);
        GLint ok=0;
        glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
        if(!ok){
            char log[2048]{};
            glGetShaderInfoLog(sh,sizeof(log),nullptr,log);
            const char* stage = type == GL_VERTEX_SHADER ? "vertex" : "fragment";
            LOGE("%s shader compile failed: %s",stage,log);
            LOGE("%s shader source prefix: %.80s",stage,src);
            glDeleteShader(sh);
            return 0;
        }
        return sh;
    };
    GLuint v=compile(GL_VERTEX_SHADER,vs), f=compile(GL_FRAGMENT_SHADER,fs); if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return false;}
    program_=glCreateProgram(); glAttachShader(program_,v); glAttachShader(program_,f); glLinkProgram(program_); glDeleteShader(v); glDeleteShader(f);
    GLint ok=0; glGetProgramiv(program_,GL_LINK_STATUS,&ok); if(!ok){char log[1024]{};glGetProgramInfoLog(program_,sizeof(log),nullptr,log);LOGE("Program link: %s",log);glDeleteProgram(program_);program_=0;return false;}
    mvpLocation_=glGetUniformLocation(program_,"uMVP");
    tintLocation_=glGetUniformLocation(program_,"uTint");
    uvScaleLocation_=glGetUniformLocation(program_,"uUVScale");
    normalMatrixLocation_=glGetUniformLocation(program_,"uNormalMatrix");
    samplerLocation_=glGetUniformLocation(program_,"uTexture");
    modelLocation_=glGetUniformLocation(program_,"uModel");
    ambientLocation_=glGetUniformLocation(program_,"uAmbient");
    lightCountLocation_=glGetUniformLocation(program_,"uLightCount");
    lightPosLocation_=glGetUniformLocation(program_,"uLightPos[0]");
    lightColorLocation_=glGetUniformLocation(program_,"uLightColor[0]");
    lightParamsLocation_=glGetUniformLocation(program_,"uLightParams[0]");
    lightTypeLocation_=glGetUniformLocation(program_,"uLightType[0]");
    lightDirLocation_=glGetUniformLocation(program_,"uLightDir[0]");
    lightConeLocation_=glGetUniformLocation(program_,"uLightCone[0]");
    cameraPositionLocation_=glGetUniformLocation(program_,"uCameraPosition");
    fogColorLocation_=glGetUniformLocation(program_,"uFogColor");
    fogParamsLocation_=glGetUniformLocation(program_,"uFogParams");
    fogExtraLocation_=glGetUniformLocation(program_,"uFogExtra");
    unlitLocation_=glGetUniformLocation(program_,"uUnlit");
    metallicLocation_=glGetUniformLocation(program_,"uMetallic");
    roughnessLocation_=glGetUniformLocation(program_,"uRoughness");
    occlusionLocation_=glGetUniformLocation(program_,"uOcclusion");
    emissiveLocation_=glGetUniformLocation(program_,"uEmissive");
    cameraForwardLocation_=glGetUniformLocation(program_,"uCameraForward");
    muzzleLocation_=glGetUniformLocation(program_,"uMuzzle");
    ceilingLocation_=glGetUniformLocation(program_,"uCeiling");
    if(mvpLocation_<0 || tintLocation_<0 || uvScaleLocation_<0 || normalMatrixLocation_<0 || samplerLocation_<0 || modelLocation_<0 || ambientLocation_<0 || lightCountLocation_<0 || lightPosLocation_<0 || lightColorLocation_<0 || lightParamsLocation_<0 ||
       lightTypeLocation_<0 || lightDirLocation_<0 || lightConeLocation_<0 ||
       cameraPositionLocation_<0 || fogColorLocation_<0 || fogParamsLocation_<0 || fogExtraLocation_<0 || unlitLocation_<0 || metallicLocation_<0 || roughnessLocation_<0 || occlusionLocation_<0 || emissiveLocation_<0) {
        LOGE("Required shader uniform was optimized out or not found");
        glDeleteProgram(program_); program_=0; return false;
    }
    return true;
}
GLuint GLRenderer::createTexture(const AssetManager& assets,const std::string& path) {
    ImageRGBA image;
    if(!assets.loadPng(path,image) || !image.valid()) {LOGE("Texture load failed or invalid: %s",path.c_str());return 0;}
    GLuint id=0;
    glGenTextures(1,&id);
    if (!id) { LOGE("glGenTextures failed: %s",path.c_str()); return 0; }
    glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    // PNG decoders expose top-to-bottom rows while OpenGL treats the first row as
    // the lower texture row. Flip the enemy sprite so its local +Y remains up.
    if ((path == "textures/enemy_imp.png" || path == "textures/enemy_boss.png" || path == "textures/enemy_skeleton.png" || path == "textures/enemy_brute.png" || path == "textures/soldier_infantry.png" || path == "textures/soldier_guard.png" || path == "textures/soldier_heavy.png" || path == "textures/soldier_officer.png") && image.width > 0 && image.height > 1) {
        const std::size_t rowBytes = static_cast<std::size_t>(image.width) * 4u;
        std::vector<unsigned char> row(rowBytes);
        for (int y = 0; y < image.height / 2; ++y) {
            unsigned char* top = image.pixels.data() + static_cast<std::size_t>(y) * rowBytes;
            unsigned char* bottom = image.pixels.data() + static_cast<std::size_t>(image.height - 1 - y) * rowBytes;
            std::copy(top, top + rowBytes, row.begin());
            std::copy(bottom, bottom + rowBytes, top);
            std::copy(row.begin(), row.end(), bottom);
        }
    }
    // Collision-bearing world materials must never contain transparent texels.
    // Alpha is reserved for sprites and HUD decals only.
    const bool opaqueWorldTexture = path == "textures/wall_stone.png" ||
        path == "textures/pillar_stone.png" || path == "textures/floor_metal.png" ||
        path == "textures/ceiling_panel.png" || path == "textures/door_metal.png" ||
        path == "textures/wall_trim.png";
    if (opaqueWorldTexture) {
        for (std::size_t i = 3; i < image.pixels.size(); i += 4) image.pixels[i] = 255;
    }
    while (glGetError() != GL_NO_ERROR) {}
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,image.width,image.height,0,GL_RGBA,GL_UNSIGNED_BYTE,image.pixels.data());
    const GLenum uploadError = glGetError();
    if (uploadError == GL_NO_ERROR && opaqueWorldTexture) {
        // Mipmaps stop distant tile lines from shimmering (moiré).
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_LINEAR);
    }
    glBindTexture(GL_TEXTURE_2D,0);
    if (uploadError != GL_NO_ERROR) {
        LOGE("Texture upload failed: %s (GL error 0x%x)", path.c_str(), uploadError);
        glDeleteTextures(1,&id);
        return 0;
    }
    return id;
}
GLuint GLRenderer::createCustomTexture(const AssetManager& assets, const std::string& key) {
    const auto cached = customTextures_.find(key);
    if (cached != customTextures_.end()) return cached->second;
    constexpr const char* prefix = "custom:";
    if (key.rfind(prefix, 0) != 0 || customTextureDirectory_.empty()) return 0;
    const std::string filename = key.substr(7);
    if (filename.empty() || filename.find('/') != std::string::npos || filename.find('\\') != std::string::npos || filename.find("..") != std::string::npos) return 0;
    const std::string path = customTextureDirectory_ + "/" + filename;
    ImageRGBA image;
    if (!assets.loadPngFile(path, image) || !image.valid()) {
        LOGE("Custom texture rejected: %s", filename.c_str());
        return 0;
    }
    GLuint id = 0;
    glGenTextures(1, &id);
    if (!id) return 0;
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width, image.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
    const GLenum err = glGetError();
    glBindTexture(GL_TEXTURE_2D, 0);
    if (err != GL_NO_ERROR) { glDeleteTextures(1, &id); return 0; }
    customTextures_[key] = id;
    LOGI("Custom texture uploaded: %s (%dx%d)", filename.c_str(), image.width, image.height);
    return id;
}

bool GLRenderer::createPostProcess() {
    const char* vs = R"GLSL(#version 300 es
precision highp float;
out vec2 vUV;
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    // Oversized triangle (-1,-1), (3,-1), (-1,3): clipping leaves the whole
    // viewport covered with UVs spanning exactly 0..1.
    vUV = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)GLSL";
    const char* fs = R"GLSL(#version 300 es
precision highp float;
in vec2 vUV;
uniform sampler2D uScene;
uniform vec2 uResolution;
uniform float uVignette;
out vec4 fragColor;
void main() {
    vec2 texel = 1.0 / max(uResolution, vec2(1.0));
    vec3 center = texture(uScene, vUV).rgb;
    vec3 north = texture(uScene, vUV + vec2(0.0, texel.y)).rgb;
    vec3 south = texture(uScene, vUV - vec2(0.0, texel.y)).rgb;
    vec3 east  = texture(uScene, vUV + vec2(texel.x, 0.0)).rgb;
    vec3 west  = texture(uScene, vUV - vec2(texel.x, 0.0)).rgb;
    float lumaC = dot(center, vec3(0.299, 0.587, 0.114));
    float lumaN = dot(north, vec3(0.299, 0.587, 0.114));
    float lumaS = dot(south, vec3(0.299, 0.587, 0.114));
    float lumaE = dot(east, vec3(0.299, 0.587, 0.114));
    float lumaW = dot(west, vec3(0.299, 0.587, 0.114));
    float edge = max(max(abs(lumaC-lumaN), abs(lumaC-lumaS)),
                     max(abs(lumaC-lumaE), abs(lumaC-lumaW)));
    vec3 filtered = (center * 4.0 + north + south + east + west) / 8.0;
    vec3 color = mix(center, filtered, smoothstep(0.035, 0.18, edge) * 0.45);
    // Soft bloom around lamps and muzzle flashes (two rings of bright-pass taps).
    vec3 bloom = vec3(0.0);
    for (int i = 0; i < 8; i++) {
        float a = float(i) * 0.785398;
        vec2 dir = vec2(cos(a), sin(a)) * texel;
        bloom += max(texture(uScene, vUV + dir * 5.0).rgb - 0.72, 0.0);
        bloom += max(texture(uScene, vUV + dir * 12.0).rgb - 0.72, 0.0) * 0.6;
    }
    color += bloom * 0.16;
    vec2 centered = vUV * 2.0 - 1.0;
    float vignette = 1.0 - clamp(dot(centered, centered) * 0.12 * uVignette, 0.0, 0.22);
    color *= vignette;
    fragColor = vec4(color, 1.0);
}
)GLSL";
    auto compile = [](GLenum type, const char* source) -> GLuint {
        GLuint shader = glCreateShader(type);
        if (!shader) return 0;
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (ok != GL_TRUE) {
            GLint length = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::vector<char> log(static_cast<std::size_t>(std::max(length, 1)), '\0');
            glGetShaderInfoLog(shader, length, nullptr, log.data());
            LOGE("Post-process shader compile failed: %s", log.data());
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    };
    GLuint vertex = compile(GL_VERTEX_SHADER, vs);
    GLuint fragment = compile(GL_FRAGMENT_SHADER, fs);
    if (!vertex || !fragment) {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return false;
    }
    postProgram_ = glCreateProgram();
    glAttachShader(postProgram_, vertex);
    glAttachShader(postProgram_, fragment);
    glLinkProgram(postProgram_);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = GL_FALSE;
    glGetProgramiv(postProgram_, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(postProgram_, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(std::max(length, 1)), '\0');
        glGetProgramInfoLog(postProgram_, length, nullptr, log.data());
        LOGE("Post-process program link failed: %s", log.data());
        glDeleteProgram(postProgram_);
        postProgram_ = 0;
        return false;
    }
    postSceneLocation_ = glGetUniformLocation(postProgram_, "uScene");
    postResolutionLocation_ = glGetUniformLocation(postProgram_, "uResolution");
    postVignetteLocation_ = glGetUniformLocation(postProgram_, "uVignette");
    if (postSceneLocation_ < 0 || postResolutionLocation_ < 0 || postVignetteLocation_ < 0) {
        glDeleteProgram(postProgram_);
        postProgram_ = 0;
        return false;
    }
    glGenVertexArrays(1, &postVao_);
    if (!postVao_) {
        glDeleteProgram(postProgram_);
        postProgram_ = 0;
        return false;
    }
    return true;
}

void GLRenderer::destroySceneTarget() {
    if (sceneDepthBuffer_) glDeleteRenderbuffers(1, &sceneDepthBuffer_);
    if (sceneColorTexture_) glDeleteTextures(1, &sceneColorTexture_);
    if (sceneFramebuffer_) glDeleteFramebuffers(1, &sceneFramebuffer_);
    sceneDepthBuffer_ = sceneColorTexture_ = sceneFramebuffer_ = 0;
    sceneTargetReady_ = false;
}

bool GLRenderer::resizeSceneTarget() {
    destroySceneTarget();
    if (!postProgram_ || width_ <= 0 || height_ <= 0) return false;
    glGenFramebuffers(1, &sceneFramebuffer_);
    glGenTextures(1, &sceneColorTexture_);
    glGenRenderbuffers(1, &sceneDepthBuffer_);
    if (!sceneFramebuffer_ || !sceneColorTexture_ || !sceneDepthBuffer_) {
        destroySceneTarget();
        return false;
    }
    glBindTexture(GL_TEXTURE_2D, sceneColorTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width_, height_, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindRenderbuffer(GL_RENDERBUFFER, sceneDepthBuffer_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width_, height_);
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebuffer_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneColorTexture_, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, sceneDepthBuffer_);
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        LOGE("Scene framebuffer incomplete: 0x%x; post-processing disabled", status);
        destroySceneTarget();
        return false;
    }
    sceneTargetReady_ = true;
    return true;
}

void GLRenderer::runPostProcess() {
    if (!postProcessEnabled_ || !sceneTargetReady_ || !postProgram_) return;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width_, height_);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glUseProgram(postProgram_);
    glBindVertexArray(postVao_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneColorTexture_);
    glUniform1i(postSceneLocation_, 0);
    glUniform2f(postResolutionLocation_, static_cast<float>(width_), static_cast<float>(height_));
    glUniform1f(postVignetteLocation_, 1.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

bool GLRenderer::initialize(int width,int height,const AssetManager& assets,const std::string& customTextureDirectory) {
    customTextureDirectory_ = customTextureDirectory;
    assetManager_ = &assets;
    width_=std::max(width,1); height_=std::max(height,1);
    if(!renderDevice_.initialize()) { LOGE("RenderDevice capability initialization failed"); return false; }
    renderQueue_.reserve(1024);pendingDraws_.reserve(1024);
    if(!createProgram()) { renderDevice_.shutdown(); return false; }
    const auto verts=cubeVertices();
    glGenVertexArrays(1,&vao_);
    glGenBuffers(1,&vbo_);
    if (!vao_ || !vbo_) {
        LOGE("Failed to allocate world VAO/VBO");
        shutdown();
        return false;
    }
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(verts.size()*sizeof(Vertex)),verts.data(),GL_STATIC_DRAW);
    if (glGetError() != GL_NO_ERROR) {
        LOGE("Failed to upload world cube vertex buffer");
        shutdown();
        return false;
    }
    glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(3*sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(5*sizeof(float)));
    glBindVertexArray(0);
    const char* names[]={"textures/wall_stone.png","textures/floor_metal.png","textures/ceiling_panel.png","textures/door_metal.png","textures/enemy_imp.png","textures/weapon_pistol.png","textures/white.png","textures/control_ring.png","textures/button_disc.png","textures/hp_icon.png","textures/medkit.png","textures/reload_icon.png","textures/pillar_stone.png","textures/enemy_boss.png","textures/ammo_box.png","textures/enemy_skeleton.png","textures/enemy_brute.png","textures/soldier_infantry.png","textures/soldier_guard.png","textures/soldier_heavy.png","textures/soldier_officer.png","textures/weapon_pistol.png","textures/weapon_rifle.png","textures/weapon_smg.png","textures/weapon_shotgun.png","textures/weapon_knife.png"};
    for(int i=0;i<26;++i){textures_[i]=createTexture(assets,names[i]);if(!textures_[i]){shutdown();return false;}}
    GLint depthBits = 0;
    glGetIntegerv(GL_DEPTH_BITS, &depthBits);
    if (depthBits < 16) {
        LOGE("OpenGL context has no usable depth buffer (%d bits); refusing 3D renderer startup", depthBits);
        shutdown();
        return false;
    }
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glDisable(GL_BLEND);
    initialized_=true;
    postProcessEnabled_ = createPostProcess();
    if (postProcessEnabled_) postProcessEnabled_ = resizeSceneTarget();
    if (!postProcessEnabled_) {
        LOGE("Post-processing unavailable; rendering directly to the default framebuffer");
        destroySceneTarget();
    }
    resize(width_,height_);
    LOGI("3D renderer initialized: %dx%d, depth=%d bits, post=%s",width_,height_,depthBits,
         postProcessEnabled_ ? "enabled" : "fallback");
    return true;
}
void GLRenderer::shutdown(){
    destroySceneTarget();
    if (postVao_) { glDeleteVertexArrays(1, &postVao_); postVao_ = 0; }
    if (postProgram_) { glDeleteProgram(postProgram_); postProgram_ = 0; }
    postProcessEnabled_ = false;
    // Release cached model GPU objects while the renderer's GL context is still current.
    for (auto& item : modelMeshes_) item.second.release();
    modelMeshes_.clear();
    modelCpuData_.clear();
    for (auto& item : customTextures_) if (item.second) glDeleteTextures(1, &item.second);
    customTextures_.clear();
    for(GLuint& t:textures_){if(t){glDeleteTextures(1,&t);t=0;}}
    if(vbo_){glDeleteBuffers(1,&vbo_);vbo_=0;} if(vao_){glDeleteVertexArrays(1,&vao_);vao_=0;} if(program_){glDeleteProgram(program_);program_=0;} initialized_=false; renderDevice_.shutdown();
}
void GLRenderer::resize(int width,int height){
    width_=std::max(width,1);height_=std::max(height,1);
    if (postProgram_) {
        postProcessEnabled_ = resizeSceneTarget();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, postProcessEnabled_ ? sceneFramebuffer_ : 0);
    glViewport(0,0,width_,height_);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
}
void GLRenderer::drawBox(const Mat4& vp,float x,float y,float z,float sx,float sy,float sz,GLuint texture,float r,float g,float b,float a,float uvX,float uvY,float rotationY){
    PendingDraw draw{};
    draw.vp=vp;draw.x=x;draw.y=y;draw.z=z;draw.sx=sx;draw.sy=sy;draw.sz=sz;
    draw.texture=texture;draw.r=r;draw.g=g;draw.b=b;draw.a=a;
    draw.uvX=uvX;draw.uvY=uvY;draw.rotationY=rotationY;
    const std::uint32_t id=static_cast<std::uint32_t>(pendingDraws_.size());
    pendingDraws_.push_back(draw);
    const float dx=x-cameraX_,dy=y-cameraY_,dz=z-cameraZ_;
    render::RenderItem item{};
    item.mesh=1;item.material=texture;item.depth=std::sqrt(dx*dx+dy*dy+dz*dz);
    item.bucket=(transparentQueueActive_ || a<0.999f?render::RenderBucket::Transparent:render::RenderBucket::Opaque);
    item.objectId=id;
    renderQueue_.submit(item);
}
void GLRenderer::flushRenderQueue(){
    renderQueue_.sort();
    const auto& items=renderQueue_.items();
    for(const auto& item:items){
        if(item.objectId>=pendingDraws_.size())continue;
        const PendingDraw&d=pendingDraws_[item.objectId];
        if(!d.modelPath.empty()) {
            auto meshIt=modelMeshes_.find(d.modelPath);
            if(meshIt==modelMeshes_.end() || !meshIt->second.valid()) continue;
            const Mat4 modelMatrix=model(d.x,d.y,d.z,d.sx,d.sy,d.sz,d.rotationY);
            const Mat4 modelMvp=multiply(d.vp,modelMatrix);
            const float c=std::cos(d.rotationY),sn=std::sin(d.rotationY);
            const float ix=1.0f/std::max(std::fabs(d.sx),0.0001f),iy=1.0f/std::max(std::fabs(d.sy),0.0001f),iz=1.0f/std::max(std::fabs(d.sz),0.0001f);
            const float normal[9]={c*ix,0,-sn*ix,0,iy,0,sn*iz,0,c*iz};
            glUniformMatrix4fv(modelLocation_,1,GL_FALSE,modelMatrix.v);
            glUniformMatrix4fv(mvpLocation_,1,GL_FALSE,modelMvp.v);
            glUniformMatrix3fv(normalMatrixLocation_,1,GL_FALSE,normal);
            glUniform4f(tintLocation_,d.r,d.g,d.b,d.a);glUniform2f(uvScaleLocation_,1,1);
            glUniform1f(metallicLocation_,d.metallic);glUniform1f(roughnessLocation_,d.roughness);glUniform1f(occlusionLocation_,d.occlusion);
            glUniform3f(emissiveLocation_,d.emissiveR,d.emissiveG,d.emissiveB);glUniform1i(unlitLocation_,d.unlit?1:0);
            glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,textures_[6]);
            meshIt->second.draw();++renderStats_.drawCalls;renderStats_.triangles+=static_cast<std::uint64_t>(meshIt->second.indexCount()/3);renderStats_.vertices+=meshIt->second.indexCount();
            continue;
        }
        const Mat4 m=model(d.x,d.y,d.z,d.sx,d.sy,d.sz,d.rotationY);
        const Mat4 mvp=multiply(d.vp,m);
        glUniformMatrix4fv(modelLocation_,1,GL_FALSE,m.v);
        const float c=std::cos(d.rotationY),sn=std::sin(d.rotationY);
        const float invX=1.0f/std::max(std::fabs(d.sx),0.0001f);
        const float invY=1.0f/std::max(std::fabs(d.sy),0.0001f);
        const float invZ=1.0f/std::max(std::fabs(d.sz),0.0001f);
        const float normalMatrix[9]={c*invX,0.0f,-sn*invX,0.0f,invY,0.0f,sn*invZ,0.0f,c*invZ};
        glUniformMatrix4fv(mvpLocation_,1,GL_FALSE,mvp.v);
        glUniformMatrix3fv(normalMatrixLocation_,1,GL_FALSE,normalMatrix);
        glUniform4f(tintLocation_,d.r,d.g,d.b,d.a);
        glUniform2f(uvScaleLocation_,d.uvX,d.uvY);
        glUniform1f(metallicLocation_,d.metallic);glUniform1f(roughnessLocation_,d.roughness);glUniform1f(occlusionLocation_,d.occlusion);
        glUniform3f(emissiveLocation_,d.emissiveR,d.emissiveG,d.emissiveB);glUniform1i(unlitLocation_,d.unlit?1:0);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,d.texture);
        ++renderStats_.textureBinds;
        glDrawArrays(GL_TRIANGLES,0,36);
        ++renderStats_.drawCalls;renderStats_.triangles+=12;renderStats_.vertices+=36;
    }
    renderQueue_.clear();
    pendingDraws_.clear();
}
bool GLRenderer::ensureObjModel(const std::string& path){
    if(modelMeshes_.find(path)!=modelMeshes_.end())return true;
    if(!assetManager_ || path.empty() || path.find("..")!=std::string::npos || path.front()=='/')return false;
    const auto dot=path.find_last_of('.');
    if(dot==std::string::npos || path.substr(dot)!=".obj") {
        LOGE("Runtime model loader currently accepts OBJ only; glTF/GLB decoder is not integrated: %s",path.c_str());
        return false;
    }
    std::vector<std::uint8_t> bytes;
    if(!assetManager_->readBytes(path,bytes) || bytes.empty())return false;
    const std::string source(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    const render::ObjResult parsed=render::loadObj(source);
    if(!parsed.success){LOGE("OBJ model parse failed (%s): %s",path.c_str(),parsed.error.c_str());return false;}
    render::MeshData cpu=parsed.mesh;
    render::GpuMesh gpu;
    if(!gpu.upload(cpu)){LOGE("OBJ model GPU upload failed: %s",path.c_str());return false;}
    modelCpuData_.emplace(path,std::move(cpu));
    modelMeshes_.emplace(path,std::move(gpu));
    return true;
}
void GLRenderer::drawObjModel(const Mat4& vp,const WorldObject& object){
    if(!ensureObjModel(object.model))return;
    PendingDraw draw{};draw.vp=vp;draw.x=object.position.x;draw.y=object.position.y;draw.z=object.position.z;
    draw.sx=object.scale.x;draw.sy=object.scale.y;draw.sz=object.scale.z;draw.rotationY=object.rotation.y*0.01745329251994329577f;
    draw.r=object.baseColor.x;draw.g=object.baseColor.y;draw.b=object.baseColor.z;draw.a=1.0f;
    draw.metallic=object.metallic;draw.roughness=object.roughness;draw.occlusion=object.occlusion;
    draw.emissiveR=object.emissive.x;draw.emissiveG=object.emissive.y;draw.emissiveB=object.emissive.z;
    draw.unlit=object.materialUnlit;draw.modelPath=object.model;
    const std::uint32_t id=static_cast<std::uint32_t>(pendingDraws_.size());pendingDraws_.push_back(std::move(draw));
    const float dx=object.position.x-cameraX_,dy=object.position.y-cameraY_,dz=object.position.z-cameraZ_;
    render::RenderItem item{};item.mesh=std::hash<std::string>{}(object.model);item.material=0;
    item.depth=std::sqrt(dx*dx+dy*dy+dz*dz);item.bucket=render::RenderBucket::Opaque;item.objectId=id;renderQueue_.submit(item);
}
void GLRenderer::drawHudBox(float x,float y,float w,float h,GLuint texture,float r,float g,float b,float a){
    glUniform1i(unlitLocation_,1);
    glUniform1f(metallicLocation_,0.0f);glUniform1f(roughnessLocation_,1.0f);glUniform1f(occlusionLocation_,1.0f);glUniform3f(emissiveLocation_,0,0,0);
    const Mat4 m=model(x,y,0.0f,w,h,0.015f,0.0f);
    const Mat4 mvp=multiply(hudProjection_,m);
    glUniformMatrix4fv(modelLocation_,1,GL_FALSE,m.v);
    static constexpr float identityNormal[9] = {1,0,0, 0,1,0, 0,0,1};
    glUniformMatrix4fv(mvpLocation_,1,GL_FALSE,mvp.v);
    glUniformMatrix3fv(normalMatrixLocation_,1,GL_FALSE,identityNormal);
    glUniform4f(tintLocation_,r,g,b,a);
    glUniform2f(uvScaleLocation_,1,1);
    glBindTexture(GL_TEXTURE_2D,texture); ++renderStats_.textureBinds;
    glDrawArrays(GL_TRIANGLES,0,36);
    ++renderStats_.drawCalls; renderStats_.triangles += 12; renderStats_.vertices += 36;
}


void GLRenderer::drawScene(const render::RenderScene& scene, const render::FrameMetrics& metrics) {
    if (!initialized_ || scene.world == nullptr) return;
    const LevelDefinition& level = *scene.world;
    renderStats_.resetFrame();
    ++renderStats_.frame;
    renderStats_.fps = metrics.fps;
    renderQueue_.clear();
    pendingDraws_.clear();
    transparentQueueActive_ = false;
    renderState_.beginFrame();
    glBindFramebuffer(GL_FRAMEBUFFER, postProcessEnabled_ ? sceneFramebuffer_ : 0);
    glViewport(0, 0, width_, height_);
    glClearColor(scene.environment.clearColor.x, scene.environment.clearColor.y,
                 scene.environment.clearColor.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program_);
    glUniform1i(samplerLocation_, 0);
    glUniform1i(unlitLocation_, 0);
    glBindVertexArray(vao_);
    render::Camera3D camera;
    camera.setPerspective(scene.camera.verticalFovDegrees,
        static_cast<float>(width_) / static_cast<float>(height_),
        scene.camera.nearPlane, scene.camera.farPlane);
    camera.setPosition({scene.camera.position.x, scene.camera.position.y, scene.camera.position.z});
    camera.setRotation(scene.camera.yawRadians, scene.camera.pitchRadians);
    cameraX_ = scene.camera.position.x;
    cameraY_ = scene.camera.position.y;
    cameraZ_ = scene.camera.position.z;
    const render::Mat4 cameraVP = camera.viewProjection();
    Mat4 vp{};
    for (int i = 0; i < 16; ++i) vp.v[i] = cameraVP.v[i];
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glUniform1f(ambientLocation_, std::clamp(scene.environment.ambientLight, 0.0f, 1.0f));
    glUniform1i(lightCountLocation_, 0);
    glUniform3f(cameraPositionLocation_, cameraX_, cameraY_, cameraZ_);
    glUniform3f(fogColorLocation_, scene.environment.fog.color.x,
                scene.environment.fog.color.y, scene.environment.fog.color.z);
    const float fogEnabled = scene.environment.fog.mode == FogMode::Disabled ? 0.0f : 1.0f;
    glUniform4f(fogParamsLocation_, fogEnabled, 0.0f,
                scene.environment.fog.density, scene.environment.fog.start);
    glUniform2f(fogExtraLocation_, scene.environment.fog.end, scene.environment.fog.height);
    glUniform1f(muzzleLocation_, 0.0f);
    glUniform1f(ceilingLocation_, 0.0f);
    glUniform3f(cameraForwardLocation_, 0.0f, 0.0f, -1.0f);
    auto textureFor = [this](const WorldObject& object) -> GLuint {
        if (object.texture == "floor_metal") return textures_[1];
        if (object.texture == "ceiling_panel") return textures_[2];
        if (object.texture == "door_metal") return textures_[3];
        if (object.texture == "pillar_stone") return textures_[12];
        return textures_[0];
    };
    for (const WorldObject& object : level.objects) {
        if (!object.active || object.type == WorldObjectType::Light ||
            object.type == WorldObjectType::EnemySpawn ||
            object.type == WorldObjectType::PlayerSpawn ||
            object.type == WorldObjectType::Trigger ||
            object.type == WorldObjectType::Pickup) continue;
        if (object.type == WorldObjectType::Model && !object.model.empty()) {
            drawObjModel(vp, object);
            continue;
        }
        const GLuint texture = textureFor(object);
        const float rotationY = object.rotation.y * 0.01745329251994329577f;
        drawBox(vp, object.position.x, object.position.y, object.position.z,
            std::fabs(object.scale.x), std::fabs(object.scale.y), std::fabs(object.scale.z),
            texture, object.baseColor.x, object.baseColor.y, object.baseColor.z, 1.0f,
            1.0f, 1.0f, rotationY);
    }
    flushRenderQueue();
    if (postProcessEnabled_ && sceneTargetReady_) runPostProcess();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

} // namespace aid2d

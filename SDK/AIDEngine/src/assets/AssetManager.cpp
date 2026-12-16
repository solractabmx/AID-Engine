#include "AssetManager.h"

#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <limits>
#include <fstream>
#include <zlib.h>

namespace aid2d {
namespace {
std::uint32_t readBE32(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24U) |
           (static_cast<std::uint32_t>(p[1]) << 16U) |
           (static_cast<std::uint32_t>(p[2]) << 8U) |
           static_cast<std::uint32_t>(p[3]);
}
int paeth(int a, int b, int c) {
    const int p = a + b - c;
    const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    return pa <= pb && pa <= pc ? a : (pb <= pc ? b : c);
}
bool decodePng(const std::vector<std::uint8_t>& bytes, ImageRGBA& out) {
    static constexpr std::uint8_t signature[8] = {137,80,78,71,13,10,26,10};
    if (bytes.size() < 33 || std::memcmp(bytes.data(), signature, 8) != 0) return false;

    std::uint32_t width=0, height=0;
    int bitDepth=0, colorType=-1, interlace=0;
    std::vector<std::uint8_t> compressed;
    std::size_t pos=8;
    bool hasHeader=false, hasEnd=false;
    while (pos + 12 <= bytes.size()) {
        const std::uint32_t len=readBE32(bytes.data()+pos);
        if (len > bytes.size() - pos - 12) return false;
        const std::uint8_t* type=bytes.data()+pos+4;
        const std::uint8_t* data=bytes.data()+pos+8;
        if (std::memcmp(type,"IHDR",4)==0) {
            if (len != 13) return false;
            width=readBE32(data); height=readBE32(data+4);
            bitDepth=data[8]; colorType=data[9]; interlace=data[12];
            hasHeader=true;
        } else if (std::memcmp(type,"IDAT",4)==0) {
            if (compressed.size() > 64U*1024U*1024U-len) return false;
            compressed.insert(compressed.end(),data,data+len);
        } else if (std::memcmp(type,"IEND",4)==0) {
            hasEnd=true; break;
        }
        pos += static_cast<std::size_t>(len)+12U;
    }
    if (!hasHeader || !hasEnd || width==0 || height==0 || bitDepth!=8 || interlace!=0) return false;
    const int channels = colorType==6 ? 4 : colorType==2 ? 3 : colorType==0 ? 1 : colorType==4 ? 2 : 0;
    if (channels==0 || width>8192 || height>8192) return false;
    const std::uint64_t row64=static_cast<std::uint64_t>(width)*channels;
    const std::uint64_t raw64=(row64+1U)*height;
    if (raw64 > 256ULL*1024ULL*1024ULL || row64 > std::numeric_limits<std::size_t>::max()) return false;
    std::vector<std::uint8_t> raw(static_cast<std::size_t>(raw64));
    uLongf rawSize=static_cast<uLongf>(raw.size());
    if (uncompress(raw.data(), &rawSize, compressed.data(),
                   static_cast<uLong>(compressed.size())) != Z_OK || rawSize != raw.size()) return false;

    const std::size_t row=static_cast<std::size_t>(row64);
    std::vector<std::uint8_t> decoded(row*height);
    for (std::uint32_t y=0; y<height; ++y) {
        const std::uint8_t filter=raw[static_cast<std::size_t>(y)*(row+1U)];
        if (filter>4) return false;
        const std::uint8_t* src=raw.data()+static_cast<std::size_t>(y)*(row+1U)+1U;
        std::uint8_t* dst=decoded.data()+static_cast<std::size_t>(y)*row;
        const std::uint8_t* prev=y ? dst-row : nullptr;
        for (std::size_t x=0; x<row; ++x) {
            const int a=x>=static_cast<std::size_t>(channels)?dst[x-channels]:0;
            const int b=prev?prev[x]:0;
            const int c=(prev && x>=static_cast<std::size_t>(channels))?prev[x-channels]:0;
            int value=src[x];
            if (filter==1) value+=a;
            else if (filter==2) value+=b;
            else if (filter==3) value+=(a+b)/2;
            else if (filter==4) value+=paeth(a,b,c);
            dst[x]=static_cast<std::uint8_t>(value & 255);
        }
    }

    out.width=static_cast<int>(width); out.height=static_cast<int>(height);
    out.pixels.resize(static_cast<std::size_t>(width)*height*4U);
    for (std::size_t i=0; i<static_cast<std::size_t>(width)*height; ++i) {
        const auto* s=decoded.data()+i*channels;
        auto* d=out.pixels.data()+i*4U;
        if (colorType==6) { d[0]=s[0]; d[1]=s[1]; d[2]=s[2]; d[3]=s[3]; }
        else if (colorType==2) { d[0]=s[0]; d[1]=s[1]; d[2]=s[2]; d[3]=255; }
        else if (colorType==0) { d[0]=d[1]=d[2]=s[0]; d[3]=255; }
        else { d[0]=d[1]=d[2]=s[0]; d[3]=s[1]; }
    }
    return out.valid();
}
} // namespace

bool AssetManager::readBytes(const std::string& path, std::vector<std::uint8_t>& output) const {
    output.clear();
    if (path.empty() || path.find("..") != std::string::npos || path.front()=='/' || path.find('\\')!=std::string::npos) return false;
    const bool externalModel = path.rfind("editor_models/",0)==0;
    const bool externalMaterial = path.rfind("editor_materials/",0)==0;
    const bool externalSprite = path.rfind("editor_sprites/",0)==0;
    if ((externalModel || externalMaterial || externalSprite) && !externalAssetRoot_.empty()) {
        const std::string fullPath=externalAssetRoot_+"/"+path;
        std::ifstream file(fullPath,std::ios::binary|std::ios::ate);
        if(file){const std::streamsize size=file.tellg();if(size<=0||size>64*1024*1024)return false;output.resize(static_cast<std::size_t>(size));file.seekg(0);if(!file.read(reinterpret_cast<char*>(output.data()),size)){output.clear();return false;}return true;}
    }
    if (!manager_) return false;
    AAsset* asset=AAssetManager_open(manager_, path.c_str(), AASSET_MODE_BUFFER);
    if (!asset) return false;
    const off_t length=AAsset_getLength(asset);
    if (length<=0 || length>64*1024*1024) { AAsset_close(asset); return false; }
    output.resize(static_cast<std::size_t>(length));
    std::size_t offset=0;
    while (offset<output.size()) {
        const int count=AAsset_read(asset, output.data()+offset, output.size()-offset);
        if (count<=0) { AAsset_close(asset); output.clear(); return false; }
        offset+=static_cast<std::size_t>(count);
    }
    AAsset_close(asset);
    return true;
}

bool AssetManager::loadPng(const std::string& path, ImageRGBA& output) const {
    std::vector<std::uint8_t> bytes;
    output=ImageRGBA{};
    return readBytes(path,bytes) && decodePng(bytes,output);
}

bool AssetManager::loadPngFile(const std::string& absolutePath, ImageRGBA& output) const {
    output = ImageRGBA{};
    if (absolutePath.empty() || absolutePath.find("..") != std::string::npos) return false;
    std::ifstream file(absolutePath, std::ios::binary | std::ios::ate);
    if (!file) return false;
    const std::streamsize size = file.tellg();
    if (size <= 0 || size > 1024 * 1024) return false;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), size)) return false;
    if (!decodePng(bytes, output)) return false;
    return (output.width == 32 && output.height == 32) || (output.width == 64 && output.height == 64);
}
} // namespace aid2d

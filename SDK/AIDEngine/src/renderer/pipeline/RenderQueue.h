#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
namespace aid2d::render {
enum class RenderBucket:std::uint8_t{Opaque,Transparent,Overlay};
struct RenderItem {std::uint64_t mesh=0,material=0;float depth=0;RenderBucket bucket=RenderBucket::Opaque;std::uint32_t objectId=0;};
class RenderQueue {public:void clear(){items_.clear();}void reserve(std::size_t n){items_.reserve(n);}void submit(const RenderItem&i){items_.push_back(i);}void sort(){std::stable_sort(items_.begin(),items_.end(),[](const RenderItem&a,const RenderItem&b){if(a.bucket!=b.bucket)return a.bucket<b.bucket;if(a.bucket==RenderBucket::Transparent)return a.depth>b.depth;if(a.material!=b.material)return a.material<b.material;return a.mesh<b.mesh;});}const std::vector<RenderItem>&items()const{return items_;}private:std::vector<RenderItem>items_;};
}

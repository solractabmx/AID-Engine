#pragma once
#include "World.h"
#include "JsonLite.h"
#include "../assets/AssetManager.h"
namespace aid2d {
class LevelLoader {
public:
    bool load(const AssetManager& assets,const std::string& path,LevelDefinition& out,std::string* error=nullptr) const;
    bool loadFromJson(const std::string& json, LevelDefinition& out, std::string* error=nullptr) const;
private:
    bool decode(const JsonValue& root,LevelDefinition& out,std::string* error) const;
};
}

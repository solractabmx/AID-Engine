#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include <utility>

namespace aid2d {
struct JsonMember;
struct JsonValue {
    enum class Type { Null, Boolean, Number, String, Array, Object } type=Type::Null;
    bool boolean=false; double number=0.0; std::string string;
    std::vector<JsonValue> array;
    std::vector<JsonMember> object;
    const JsonValue* get(const char* key) const;
};
struct JsonMember { std::string first; JsonValue second; };
class JsonLite {
public:
    bool parse(const char* data, std::size_t size, JsonValue& out);
    const std::string& error() const { return error_; }
private:
    bool value(JsonValue& out, int depth);
    bool object(JsonValue& out, int depth);
    bool array(JsonValue& out, int depth);
    bool string(std::string& out);
    void whitespace();
    bool consume(char c);
    const char* data_=nullptr; std::size_t size_=0, pos_=0; std::string error_;
};
}

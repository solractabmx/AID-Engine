#include "JsonLite.h"
#include <cstdlib>
#include <cerrno>
#include <cmath>

namespace aid2d {
const JsonValue* JsonValue::get(const char* key) const {
    if(type!=Type::Object || !key) return nullptr;
    for(const auto& entry:object) if(entry.first==key) return &entry.second;
    return nullptr;
}
void JsonLite::whitespace(){ while(pos_<size_ && (data_[pos_]==' '||data_[pos_]=='\n'||data_[pos_]=='\r'||data_[pos_]=='\t')) ++pos_; }
bool JsonLite::consume(char c){ whitespace(); if(pos_>=size_||data_[pos_]!=c)return false; ++pos_; return true; }
bool JsonLite::string(std::string& out){
    whitespace(); if(pos_>=size_||data_[pos_]!='"')return false; ++pos_; out.clear();
    while(pos_<size_){ char c=data_[pos_++]; if(c=='"')return true; if(static_cast<unsigned char>(c)<0x20)return false;
        if(c=='\\'){ if(pos_>=size_)return false; char e=data_[pos_++]; switch(e){case '"':case '\\':case '/':out.push_back(e);break;case 'b':out.push_back('\b');break;case 'f':out.push_back('\f');break;case 'n':out.push_back('\n');break;case 'r':out.push_back('\r');break;case 't':out.push_back('\t');break;default:return false;} }
        else { out.push_back(c); }
        if(out.size()>4096)return false;
    } return false;
}
bool JsonLite::array(JsonValue& out,int depth){ if(depth>32||!consume('['))return false; out.type=JsonValue::Type::Array; whitespace(); if(consume(']'))return true;
    while(out.array.size()<10000){ JsonValue v; if(!value(v,depth+1))return false; out.array.push_back(std::move(v)); whitespace(); if(consume(']'))return true; if(!consume(','))return false; } return false; }
bool JsonLite::object(JsonValue& out,int depth){ if(depth>32||!consume('{'))return false; out.type=JsonValue::Type::Object; whitespace(); if(consume('}'))return true;
    while(out.object.size()<10000){ std::string k; if(!string(k)||!consume(':'))return false; JsonValue v; if(!value(v,depth+1))return false; for(const auto& p:out.object)if(p.first==k)return false; out.object.emplace_back(std::move(k),std::move(v)); whitespace(); if(consume('}'))return true; if(!consume(','))return false; } return false; }
bool JsonLite::value(JsonValue& out,int depth){ whitespace(); if(pos_>=size_||depth>32)return false; char c=data_[pos_];
    if(c=='{') return object(out,depth);
    if(c=='[') return array(out,depth);
    if(c=='"'){out.type=JsonValue::Type::String;return string(out.string);}
    if(size_-pos_>=4 && data_[pos_]=='t'&&data_[pos_+1]=='r'&&data_[pos_+2]=='u'&&data_[pos_+3]=='e'){pos_+=4;out.type=JsonValue::Type::Boolean;out.boolean=true;return true;}
    if(size_-pos_>=5 && data_[pos_]=='f'&&data_[pos_+1]=='a'&&data_[pos_+2]=='l'&&data_[pos_+3]=='s'&&data_[pos_+4]=='e'){pos_+=5;out.type=JsonValue::Type::Boolean;out.boolean=false;return true;}
    if(size_-pos_>=4 && data_[pos_]=='n'&&data_[pos_+1]=='u'&&data_[pos_+2]=='l'&&data_[pos_+3]=='l'){pos_+=4;out.type=JsonValue::Type::Null;return true;}
    const std::size_t start=pos_; if(c=='-')++pos_; while(pos_<size_&&data_[pos_]>='0'&&data_[pos_]<='9')++pos_; if(pos_<size_&&data_[pos_]=='.'){++pos_;while(pos_<size_&&data_[pos_]>='0'&&data_[pos_]<='9')++pos_;} if(pos_<size_&&(data_[pos_]=='e'||data_[pos_]=='E')){++pos_;if(pos_<size_&&(data_[pos_]=='+'||data_[pos_]=='-'))++pos_;while(pos_<size_&&data_[pos_]>='0'&&data_[pos_]<='9')++pos_;}
    if(pos_==start)return false;
    std::string n(data_+start,pos_-start); char* end=nullptr; errno=0;
    double d=std::strtod(n.c_str(),&end);
    if(errno||!end||*end||!std::isfinite(d))return false;
    out.type=JsonValue::Type::Number;out.number=d;return true;
}
bool JsonLite::parse(const char* data,std::size_t size,JsonValue& out){data_=data;size_=size;pos_=0;error_.clear();out=JsonValue{}; if(!data||size==0||size>1024U*1024U){error_="empty or oversized JSON";return false;} if(!value(out,0)){error_="invalid JSON at byte "+std::to_string(pos_);return false;} whitespace(); if(pos_!=size_){error_="trailing JSON data";return false;} return true;}
}

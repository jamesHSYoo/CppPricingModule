// 최소 JSON 파서/직렬화 (헤더 전용, 외부 라이브러리 없음).
//
// 상품 모듈이 Rust 서버에서 받는 요청 {"product": "...", "params": {...}} 을 읽고
// 결과 JSON 을 만드는 용도. 범용 JSON 라이브러리가 아님 (\uXXXX 는 UTF-8 로 변환, 서로게이트 쌍 지원).
#pragma once

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cppmodule::json {

class Value {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Value() = default;
    explicit Value(bool b) : type_(Type::Bool), bool_(b) {}
    explicit Value(double n) : type_(Type::Number), num_(n) {}
    explicit Value(std::string s) : type_(Type::String), str_(std::move(s)) {}
    static Value array() { Value v; v.type_ = Type::Array; return v; }
    static Value object() { Value v; v.type_ = Type::Object; return v; }

    Type type() const { return type_; }
    bool is_null() const { return type_ == Type::Null; }
    bool is_object() const { return type_ == Type::Object; }

    bool as_bool(const char* name) const {
        if (type_ != Type::Bool) throw std::invalid_argument(std::string(name) + " must be a boolean");
        return bool_;
    }
    double as_number(const char* name) const {
        if (type_ != Type::Number) throw std::invalid_argument(std::string(name) + " must be a number");
        return num_;
    }
    const std::string& as_string(const char* name) const {
        if (type_ != Type::String) throw std::invalid_argument(std::string(name) + " must be a string");
        return str_;
    }
    const std::vector<Value>& items() const { return arr_; }
    const std::map<std::string, Value>& members() const { return obj_; }

    // 객체 키 조회. 없으면 nullptr
    const Value* find(const std::string& key) const {
        if (type_ != Type::Object) return nullptr;
        auto it = obj_.find(key);
        return it == obj_.end() ? nullptr : &it->second;
    }
    // 필수 키
    const Value& at(const std::string& key) const {
        const Value* v = find(key);
        if (!v) throw std::invalid_argument("missing field: " + key);
        return *v;
    }
    // 선택 숫자 키 (없거나 null 이면 기본값)
    double number_or(const std::string& key, double fallback) const {
        const Value* v = find(key);
        return (v && !v->is_null()) ? v->as_number(key.c_str()) : fallback;
    }

    void push(Value v) { arr_.push_back(std::move(v)); }
    Value& set(const std::string& key, Value v) { return obj_[key] = std::move(v); }
    Value& set(const std::string& key, double n) { return set(key, Value(n)); }

    std::string dump() const {
        std::string out;
        write(out);
        return out;
    }

private:
    Type type_ = Type::Null;
    bool bool_ = false;
    double num_ = 0.0;
    std::string str_;
    std::vector<Value> arr_;
    std::map<std::string, Value> obj_;

    static void write_string(std::string& out, const std::string& s) {
        out += '"';
        for (unsigned char c : s) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (c < 0x20) {
                        char buf[8];
                        std::snprintf(buf, sizeof buf, "\\u%04x", c);
                        out += buf;
                    } else {
                        out += static_cast<char>(c);
                    }
            }
        }
        out += '"';
    }

    void write(std::string& out) const {
        switch (type_) {
            case Type::Null: out += "null"; break;
            case Type::Bool: out += bool_ ? "true" : "false"; break;
            case Type::Number: {
                // JSON 은 NaN/Inf 를 표현할 수 없음 → 계산 오류로 처리
                if (!std::isfinite(num_)) throw std::runtime_error("result contains non-finite number");
                char buf[32];
                std::snprintf(buf, sizeof buf, "%.17g", num_);
                out += buf;
                break;
            }
            case Type::String: write_string(out, str_); break;
            case Type::Array: {
                out += '[';
                for (size_t i = 0; i < arr_.size(); ++i) {
                    if (i) out += ',';
                    arr_[i].write(out);
                }
                out += ']';
                break;
            }
            case Type::Object: {
                out += '{';
                bool first = true;
                for (const auto& [k, v] : obj_) {
                    if (!first) out += ',';
                    first = false;
                    write_string(out, k);
                    out += ':';
                    v.write(out);
                }
                out += '}';
                break;
            }
        }
    }

    friend class Parser;
};

class Parser {
public:
    explicit Parser(const std::string& text) : s_(text) {}

    Value parse_document() {
        Value v = parse_value(0);
        skip_ws();
        if (pos_ != s_.size()) fail("trailing characters");
        return v;
    }

private:
    static constexpr int kMaxDepth = 64;
    const std::string& s_;
    size_t pos_ = 0;

    [[noreturn]] void fail(const std::string& msg) const {
        throw std::invalid_argument("invalid JSON at offset " + std::to_string(pos_) + ": " + msg);
    }
    void skip_ws() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t' || s_[pos_] == '\n' || s_[pos_] == '\r')) ++pos_;
    }
    char peek() {
        skip_ws();
        if (pos_ >= s_.size()) fail("unexpected end");
        return s_[pos_];
    }
    void expect(const char* lit) {
        for (const char* p = lit; *p; ++p, ++pos_) {
            if (pos_ >= s_.size() || s_[pos_] != *p) fail(std::string("expected ") + lit);
        }
    }

    Value parse_value(int depth) {
        if (depth > kMaxDepth) fail("nesting too deep");
        char c = peek();
        switch (c) {
            case '{': return parse_object(depth);
            case '[': return parse_array(depth);
            case '"': return Value(parse_string());
            case 't': expect("true"); return Value(true);
            case 'f': expect("false"); return Value(false);
            case 'n': expect("null"); return Value();
            default:
                if (c == '-' || (c >= '0' && c <= '9')) return parse_number();
                fail(std::string("unexpected character '") + c + "'");
        }
    }

    Value parse_object(int depth) {
        Value obj = Value::object();
        ++pos_;  // {
        if (peek() == '}') { ++pos_; return obj; }
        while (true) {
            if (peek() != '"') fail("expected object key");
            std::string key = parse_string();
            if (peek() != ':') fail("expected ':'");
            ++pos_;
            obj.obj_[key] = parse_value(depth + 1);
            char c = peek();
            ++pos_;
            if (c == '}') return obj;
            if (c != ',') fail("expected ',' or '}'");
        }
    }

    Value parse_array(int depth) {
        Value arr = Value::array();
        ++pos_;  // [
        if (peek() == ']') { ++pos_; return arr; }
        while (true) {
            arr.arr_.push_back(parse_value(depth + 1));
            char c = peek();
            ++pos_;
            if (c == ']') return arr;
            if (c != ',') fail("expected ',' or ']'");
        }
    }

    Value parse_number() {
        size_t start = pos_;
        if (s_[pos_] == '-') ++pos_;
        while (pos_ < s_.size() && std::strchr("0123456789.eE+-", s_[pos_])) ++pos_;
        std::string token = s_.substr(start, pos_ - start);
        char* end = nullptr;
        double v = std::strtod(token.c_str(), &end);
        if (end == token.c_str() || *end != '\0') fail("invalid number '" + token + "'");
        return Value(v);
    }

    unsigned hex4() {
        if (pos_ + 4 > s_.size()) fail("bad \\u escape");
        unsigned v = 0;
        for (int i = 0; i < 4; ++i) {
            char c = s_[pos_++];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= c - '0';
            else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
            else fail("bad \\u escape");
        }
        return v;
    }

    static void append_utf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += static_cast<char>(cp);
        else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }

    std::string parse_string() {
        ++pos_;  // "
        std::string out;
        while (true) {
            if (pos_ >= s_.size()) fail("unterminated string");
            char c = s_[pos_++];
            if (c == '"') return out;
            if (c != '\\') { out += c; continue; }
            if (pos_ >= s_.size()) fail("unterminated escape");
            char e = s_[pos_++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned cp = hex4();
                    if (cp >= 0xD800 && cp <= 0xDBFF && pos_ + 6 <= s_.size() && s_[pos_] == '\\' && s_[pos_ + 1] == 'u') {
                        pos_ += 2;
                        unsigned lo = hex4();
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    append_utf8(out, cp);
                    break;
                }
                default: fail("bad escape");
            }
        }
    }
};

inline Value parse(const std::string& text) { return Parser(text).parse_document(); }

}  // namespace cppmodule::json

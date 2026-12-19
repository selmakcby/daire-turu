#include "json.h"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace motor::json {

namespace {

class Parser {
public:
    explicit Parser(const std::string& text) : text_(text) {}

    Value parseDocument()
    {
        Value v = parseValue();
        skipSpace();
        if (pos_ != text_.size()) {
            fail("belgenin sonunda fazladan karakter");
        }
        return v;
    }

private:
    [[noreturn]] void fail(const std::string& what) const
    {
        int line = 1;
        for (std::size_t i = 0; i < pos_ && i < text_.size(); ++i) {
            line += text_[i] == '\n' ? 1 : 0;
        }
        throw std::runtime_error("JSON hatasi, satir " + std::to_string(line) + ": " + what);
    }

    void skipSpace()
    {
        while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) {
            ++pos_;
        }
    }

    char peek()
    {
        skipSpace();
        if (pos_ >= text_.size()) {
            fail("beklenmedik belge sonu");
        }
        return text_[pos_];
    }

    void expect(char c)
    {
        if (peek() != c) {
            fail(std::string("'") + c + "' bekleniyordu");
        }
        ++pos_;
    }

    bool consumeWord(const char* word)
    {
        const std::string w(word);
        if (text_.compare(pos_, w.size(), w) == 0) {
            pos_ += w.size();
            return true;
        }
        return false;
    }

    Value parseValue()
    {
        const char c = peek();
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return Value::makeString(parseString());
        if (consumeWord("true")) return Value::makeBool(true);
        if (consumeWord("false")) return Value::makeBool(false);
        if (consumeWord("null")) return Value();
        return parseNumber();
    }

    Value parseNumber()
    {
        const char* start = text_.c_str() + pos_;
        char* end = nullptr;
        const double n = std::strtod(start, &end);
        if (end == start) {
            fail("gecersiz deger");
        }
        pos_ += static_cast<std::size_t>(end - start);
        return Value::makeNumber(n);
    }

    std::string parseString()
    {
        expect('"');
        std::string out;
        while (pos_ < text_.size() && text_[pos_] != '"') {
            const char c = text_[pos_++];
            if (c != '\\') {
                out += c;
                continue;
            }
            out += parseEscape();
        }
        expect('"');
        return out;
    }

    std::string parseEscape()
    {
        if (pos_ >= text_.size()) {
            fail("yarim kacis dizisi");
        }
        const char e = text_[pos_++];
        switch (e) {
            case 'n': return "\n";
            case 't': return "\t";
            case 'r': return "\r";
            case 'b': return "\b";
            case 'f': return "\f";
            case 'u': return parseUnicode();
            default: return std::string(1, e);  // \" \\ \/
        }
    }

    // \uXXXX -> UTF-8 (temel duzlem yeterli).
    std::string parseUnicode()
    {
        if (pos_ + 4 > text_.size()) {
            fail("yarim \\u kacisi");
        }
        const unsigned code = static_cast<unsigned>(std::stoul(text_.substr(pos_, 4), nullptr, 16));
        pos_ += 4;
        std::string out;
        if (code < 0x80) {
            out += static_cast<char>(code);
        } else if (code < 0x800) {
            out += static_cast<char>(0xC0 | (code >> 6));
            out += static_cast<char>(0x80 | (code & 0x3F));
        } else {
            out += static_cast<char>(0xE0 | (code >> 12));
            out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (code & 0x3F));
        }
        return out;
    }

    Value parseArray()
    {
        expect('[');
        std::vector<Value> items;
        if (peek() == ']') {
            ++pos_;
            return Value::makeArray(std::move(items));
        }
        while (true) {
            items.push_back(parseValue());
            if (peek() == ']') {
                ++pos_;
                return Value::makeArray(std::move(items));
            }
            expect(',');
        }
    }

    Value parseObject()
    {
        expect('{');
        std::vector<std::string> keys;
        std::vector<Value> values;
        if (peek() == '}') {
            ++pos_;
            return Value::makeObject(std::move(keys), std::move(values));
        }
        while (true) {
            if (peek() != '"') {
                fail("anahtar bekleniyordu");
            }
            keys.push_back(parseString());
            expect(':');
            values.push_back(parseValue());
            if (peek() == '}') {
                ++pos_;
                return Value::makeObject(std::move(keys), std::move(values));
            }
            expect(',');
        }
    }

    const std::string& text_;
    std::size_t pos_ = 0;
};

}  // namespace

Value Value::makeBool(bool b)
{
    Value v;
    v.type_ = Type::Bool;
    v.bool_ = b;
    return v;
}

Value Value::makeNumber(double n)
{
    Value v;
    v.type_ = Type::Number;
    v.number_ = n;
    return v;
}

Value Value::makeString(std::string s)
{
    Value v;
    v.type_ = Type::String;
    v.string_ = std::move(s);
    return v;
}

Value Value::makeArray(std::vector<Value> items)
{
    Value v;
    v.type_ = Type::Array;
    v.items_ = std::move(items);
    return v;
}

Value Value::makeObject(std::vector<std::string> keys, std::vector<Value> values)
{
    Value v;
    v.type_ = Type::Object;
    v.keys_ = std::move(keys);
    v.items_ = std::move(values);
    return v;
}

double Value::number() const
{
    if (type_ != Type::Number) {
        throw std::runtime_error("sayi bekleniyordu");
    }
    return number_;
}

bool Value::boolean() const
{
    if (type_ != Type::Bool) {
        throw std::runtime_error("true/false bekleniyordu");
    }
    return bool_;
}

const std::string& Value::string() const
{
    if (type_ != Type::String) {
        throw std::runtime_error("metin bekleniyordu");
    }
    return string_;
}

const std::vector<Value>& Value::array() const
{
    if (type_ != Type::Array) {
        throw std::runtime_error("dizi bekleniyordu");
    }
    return items_;
}

const Value* Value::find(const std::string& key) const
{
    if (type_ != Type::Object) {
        throw std::runtime_error("nesne bekleniyordu ('" + key + "' aranirken)");
    }
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        if (keys_[i] == key) {
            return &items_[i];
        }
    }
    return nullptr;
}

bool Value::has(const std::string& key) const { return find(key) != nullptr; }

const Value& Value::operator[](const std::string& key) const
{
    const Value* v = find(key);
    if (v == nullptr) {
        throw std::runtime_error("eksik alan: '" + key + "'");
    }
    return *v;
}

double Value::numberOr(const std::string& key, double fallback) const
{
    const Value* v = find(key);
    return v != nullptr ? v->number() : fallback;
}

bool Value::boolOr(const std::string& key, bool fallback) const
{
    const Value* v = find(key);
    return v != nullptr ? v->boolean() : fallback;
}

Value parse(const std::string& text) { return Parser(text).parseDocument(); }

Value parseFile(const std::string& path)
{
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("dosya acilamadi: " + path);
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    return parse(buffer.str());
}

}  // namespace motor::json

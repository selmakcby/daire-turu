// Kucuk, bagimliliksiz JSON okuyucu (yalniz okuma). Hatalar std::runtime_error atar.
#pragma once

#include <string>
#include <vector>

namespace motor::json {

class Value {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    static Value makeBool(bool b);
    static Value makeNumber(double n);
    static Value makeString(std::string s);
    static Value makeArray(std::vector<Value> items);
    static Value makeObject(std::vector<std::string> keys, std::vector<Value> values);

    Type type() const { return type_; }
    double number() const;
    bool boolean() const;
    const std::string& string() const;
    const std::vector<Value>& array() const;

    bool has(const std::string& key) const;
    const Value& operator[](const std::string& key) const;  // yoksa hata
    double numberOr(const std::string& key, double fallback) const;
    bool boolOr(const std::string& key, bool fallback) const;

private:
    const Value* find(const std::string& key) const;

    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    std::vector<std::string> keys_;  // nesne anahtarlari
    std::vector<Value> items_;       // dizi ogeleri ya da nesne degerleri
};

Value parse(const std::string& text);
Value parseFile(const std::string& path);

}  // namespace motor::json

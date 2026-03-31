#pragma once

#include <cstddef>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue();
    explicit JsonValue(bool value);
    explicit JsonValue(double value);
    explicit JsonValue(const std::string &value);
    explicit JsonValue(const char *value);
    explicit JsonValue(const std::vector<JsonValue> &value);
    explicit JsonValue(const std::unordered_map<std::string, JsonValue> &value);

    static JsonValue array();
    static JsonValue object();

    Type type() const;
    bool isNull() const;
    bool isBool() const;
    bool isNumber() const;
    bool isString() const;
    bool isArray() const;
    bool isObject() const;

    bool asBool() const;
    double asNumber() const;
    int asInt() const;
    const std::string &asString() const;
    const std::vector<JsonValue> &asArray() const;
    const std::unordered_map<std::string, JsonValue> &asObject() const;

    std::vector<JsonValue> &arrayItems();
    std::unordered_map<std::string, JsonValue> &objectItems();

    JsonValue &operator[](const std::string &key);
    const JsonValue &operator[](const std::string &key) const;
    JsonValue &operator[](std::size_t index);
    const JsonValue &operator[](std::size_t index) const;

    bool contains(const std::string &key) const;

    std::string dump(int indent = 0) const;

private:
    Type type_;
    bool boolValue_;
    double numberValue_;
    std::string stringValue_;
    std::vector<JsonValue> arrayValue_;
    std::unordered_map<std::string, JsonValue> objectValue_;
};

class JsonParser {
public:
    explicit JsonParser(const std::string &source);
    JsonValue parse();

private:
    JsonValue parseValue();
    JsonValue parseObject();
    JsonValue parseArray();
    JsonValue parseString();
    JsonValue parseNumber();
    JsonValue parseLiteral(const std::string &literal, const JsonValue &value);

    void skipWhitespace();
    char peek() const;
    char advance();
    bool match(char expected);
    [[noreturn]] void fail(const std::string &message) const;

    std::string source_;
    std::size_t pos_;
};

JsonValue parseJson(const std::string &source);
JsonValue parseJsonFile(const std::string &path);
void writeJsonFile(const std::string &path, const JsonValue &value);

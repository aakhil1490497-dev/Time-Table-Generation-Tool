#include "json.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>

JsonValue::JsonValue() : type_(Type::Null), boolValue_(false), numberValue_(0.0) {}
JsonValue::JsonValue(bool value) : type_(Type::Bool), boolValue_(value), numberValue_(0.0) {}
JsonValue::JsonValue(double value) : type_(Type::Number), boolValue_(false), numberValue_(value) {}
JsonValue::JsonValue(const std::string &value)
    : type_(Type::String), boolValue_(false), numberValue_(0.0), stringValue_(value) {}
JsonValue::JsonValue(const char *value) : JsonValue(std::string(value)) {}
JsonValue::JsonValue(const std::vector<JsonValue> &value)
    : type_(Type::Array), boolValue_(false), numberValue_(0.0), arrayValue_(value) {}
JsonValue::JsonValue(const std::unordered_map<std::string, JsonValue> &value)
    : type_(Type::Object), boolValue_(false), numberValue_(0.0), objectValue_(value) {}

JsonValue JsonValue::array() { return JsonValue(std::vector<JsonValue>{}); }
JsonValue JsonValue::object() { return JsonValue(std::unordered_map<std::string, JsonValue>{}); }

JsonValue::Type JsonValue::type() const { return type_; }
bool JsonValue::isNull() const { return type_ == Type::Null; }
bool JsonValue::isBool() const { return type_ == Type::Bool; }
bool JsonValue::isNumber() const { return type_ == Type::Number; }
bool JsonValue::isString() const { return type_ == Type::String; }
bool JsonValue::isArray() const { return type_ == Type::Array; }
bool JsonValue::isObject() const { return type_ == Type::Object; }

bool JsonValue::asBool() const {
    if (!isBool()) {
        throw std::runtime_error("JSON value is not a bool");
    }
    return boolValue_;
}

double JsonValue::asNumber() const {
    if (!isNumber()) {
        throw std::runtime_error("JSON value is not a number");
    }
    return numberValue_;
}

int JsonValue::asInt() const { return static_cast<int>(asNumber()); }

const std::string &JsonValue::asString() const {
    if (!isString()) {
        throw std::runtime_error("JSON value is not a string");
    }
    return stringValue_;
}

const std::vector<JsonValue> &JsonValue::asArray() const {
    if (!isArray()) {
        throw std::runtime_error("JSON value is not an array");
    }
    return arrayValue_;
}

const std::unordered_map<std::string, JsonValue> &JsonValue::asObject() const {
    if (!isObject()) {
        throw std::runtime_error("JSON value is not an object");
    }
    return objectValue_;
}

std::vector<JsonValue> &JsonValue::arrayItems() {
    if (!isArray()) {
        throw std::runtime_error("JSON value is not an array");
    }
    return arrayValue_;
}

std::unordered_map<std::string, JsonValue> &JsonValue::objectItems() {
    if (!isObject()) {
        throw std::runtime_error("JSON value is not an object");
    }
    return objectValue_;
}

JsonValue &JsonValue::operator[](const std::string &key) {
    if (!isObject()) {
        throw std::runtime_error("JSON value is not an object");
    }
    return objectValue_[key];
}

const JsonValue &JsonValue::operator[](const std::string &key) const {
    if (!isObject()) {
        throw std::runtime_error("JSON value is not an object");
    }
    auto it = objectValue_.find(key);
    if (it == objectValue_.end()) {
        throw std::runtime_error("Missing JSON key: " + key);
    }
    return it->second;
}

JsonValue &JsonValue::operator[](std::size_t index) {
    if (!isArray()) {
        throw std::runtime_error("JSON value is not an array");
    }
    return arrayValue_.at(index);
}

const JsonValue &JsonValue::operator[](std::size_t index) const {
    if (!isArray()) {
        throw std::runtime_error("JSON value is not an array");
    }
    return arrayValue_.at(index);
}

bool JsonValue::contains(const std::string &key) const {
    return isObject() && objectValue_.find(key) != objectValue_.end();
}

static std::string escapeString(const std::string &value) {
    std::ostringstream oss;
    for (char ch : value) {
        switch (ch) {
        case '\\':
            oss << "\\\\";
            break;
        case '"':
            oss << "\\\"";
            break;
        case '\n':
            oss << "\\n";
            break;
        case '\r':
            oss << "\\r";
            break;
        case '\t':
            oss << "\\t";
            break;
        default:
            oss << ch;
        }
    }
    return oss.str();
}

static std::string indentSpaces(int indent) { return std::string(indent, ' '); }

std::string JsonValue::dump(int indent) const {
    std::ostringstream oss;
    switch (type_) {
    case Type::Null:
        oss << "null";
        break;
    case Type::Bool:
        oss << (boolValue_ ? "true" : "false");
        break;
    case Type::Number:
        oss << std::setprecision(15) << numberValue_;
        break;
    case Type::String:
        oss << '"' << escapeString(stringValue_) << '"';
        break;
    case Type::Array: {
        oss << "[";
        if (!arrayValue_.empty()) {
            if (indent > 0) {
                oss << "\n";
            }
            for (std::size_t i = 0; i < arrayValue_.size(); ++i) {
                if (indent > 0) {
                    oss << indentSpaces(indent);
                }
                oss << arrayValue_[i].dump(indent > 0 ? indent + 2 : 0);
                if (i + 1 < arrayValue_.size()) {
                    oss << ",";
                }
                if (indent > 0) {
                    oss << "\n";
                }
            }
            if (indent > 0) {
                oss << indentSpaces(indent - 2);
            }
        }
        oss << "]";
        break;
    }
    case Type::Object: {
        oss << "{";
        if (!objectValue_.empty()) {
            if (indent > 0) {
                oss << "\n";
            }
            std::size_t seen = 0;
            for (const auto &entry : objectValue_) {
                if (indent > 0) {
                    oss << indentSpaces(indent);
                }
                oss << '"' << escapeString(entry.first) << "\": "
                    << entry.second.dump(indent > 0 ? indent + 2 : 0);
                if (++seen < objectValue_.size()) {
                    oss << ",";
                }
                if (indent > 0) {
                    oss << "\n";
                }
            }
            if (indent > 0) {
                oss << indentSpaces(indent - 2);
            }
        }
        oss << "}";
        break;
    }
    }
    return oss.str();
}

JsonParser::JsonParser(const std::string &source) : source_(source), pos_(0) {}

JsonValue JsonParser::parse() {
    JsonValue value = parseValue();
    skipWhitespace();
    if (pos_ != source_.size()) {
        fail("Unexpected trailing characters");
    }
    return value;
}

JsonValue JsonParser::parseValue() {
    skipWhitespace();
    if (pos_ >= source_.size()) {
        fail("Unexpected end of input");
    }

    char ch = peek();
    if (ch == '{') {
        return parseObject();
    }
    if (ch == '[') {
        return parseArray();
    }
    if (ch == '"') {
        return parseString();
    }
    if (std::isdigit(static_cast<unsigned char>(ch)) || ch == '-') {
        return parseNumber();
    }
    if (ch == 't') {
        return parseLiteral("true", JsonValue(true));
    }
    if (ch == 'f') {
        return parseLiteral("false", JsonValue(false));
    }
    if (ch == 'n') {
        return parseLiteral("null", JsonValue());
    }
    fail("Invalid JSON token");
}

JsonValue JsonParser::parseObject() {
    advance();
    JsonValue result = JsonValue::object();
    skipWhitespace();
    if (match('}')) {
        return result;
    }
    while (true) {
        skipWhitespace();
        if (peek() != '"') {
            fail("Expected object key");
        }
        std::string key = parseString().asString();
        skipWhitespace();
        if (!match(':')) {
            fail("Expected ':' after key");
        }
        result[key] = parseValue();
        skipWhitespace();
        if (match('}')) {
            break;
        }
        if (!match(',')) {
            fail("Expected ',' or '}' in object");
        }
    }
    return result;
}

JsonValue JsonParser::parseArray() {
    advance();
    JsonValue result = JsonValue::array();
    skipWhitespace();
    if (match(']')) {
        return result;
    }
    while (true) {
        result.arrayItems().push_back(parseValue());
        skipWhitespace();
        if (match(']')) {
            break;
        }
        if (!match(',')) {
            fail("Expected ',' or ']' in array");
        }
    }
    return result;
}

JsonValue JsonParser::parseString() {
    if (!match('"')) {
        fail("Expected string");
    }
    std::ostringstream oss;
    while (pos_ < source_.size()) {
        char ch = advance();
        if (ch == '"') {
            return JsonValue(oss.str());
        }
        if (ch == '\\') {
            if (pos_ >= source_.size()) {
                fail("Invalid escape");
            }
            char escaped = advance();
            switch (escaped) {
            case '"':
            case '\\':
            case '/':
                oss << escaped;
                break;
            case 'n':
                oss << '\n';
                break;
            case 'r':
                oss << '\r';
                break;
            case 't':
                oss << '\t';
                break;
            default:
                fail("Unsupported escape sequence");
            }
        } else {
            oss << ch;
        }
    }
    fail("Unterminated string");
}

JsonValue JsonParser::parseNumber() {
    std::size_t start = pos_;
    if (peek() == '-') {
        advance();
    }
    while (pos_ < source_.size() && std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }
    if (pos_ < source_.size() && peek() == '.') {
        advance();
        while (pos_ < source_.size() && std::isdigit(static_cast<unsigned char>(peek()))) {
            advance();
        }
    }
    return JsonValue(std::stod(source_.substr(start, pos_ - start)));
}

JsonValue JsonParser::parseLiteral(const std::string &literal, const JsonValue &value) {
    if (source_.substr(pos_, literal.size()) != literal) {
        fail("Invalid literal");
    }
    pos_ += literal.size();
    return value;
}

void JsonParser::skipWhitespace() {
    while (pos_ < source_.size() && std::isspace(static_cast<unsigned char>(source_[pos_]))) {
        ++pos_;
    }
}

char JsonParser::peek() const { return source_[pos_]; }

char JsonParser::advance() { return source_[pos_++]; }

bool JsonParser::match(char expected) {
    if (pos_ < source_.size() && source_[pos_] == expected) {
        ++pos_;
        return true;
    }
    return false;
}

[[noreturn]] void JsonParser::fail(const std::string &message) const {
    throw std::runtime_error(message + " at position " + std::to_string(pos_));
}

JsonValue parseJson(const std::string &source) {
    JsonParser parser(source);
    return parser.parse();
}

JsonValue parseJsonFile(const std::string &path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Unable to open JSON file: " + path);
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return parseJson(buffer.str());
}

void writeJsonFile(const std::string &path, const JsonValue &value) {
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Unable to write JSON file: " + path);
    }
    output << value.dump(2) << "\n";
}

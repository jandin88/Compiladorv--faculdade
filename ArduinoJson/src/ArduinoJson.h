#pragma once
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cmath>
#include <map>
#include <memory>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../SerialMock.h"

class JsonArray;
class JsonObject;
class JsonVariant;

namespace detail {
inline std::string escapeString(const std::string& input) {
    std::ostringstream oss;
    oss << '"';
    for (char ch : input) {
        switch (ch) {
        case '\\': oss << "\\\\"; break;
        case '\"': oss << "\\\""; break;
        case '\n': oss << "\\n"; break;
        case '\r': oss << "\\r"; break;
        case '\t': oss << "\\t"; break;
        default:
            if (static_cast<unsigned char>(ch) < 0x20) {
                oss << "\\u";
                const char* hex = "0123456789ABCDEF";
                oss << hex[(ch >> 12) & 0xF] << hex[(ch >> 8) & 0xF]
                    << hex[(ch >> 4) & 0xF] << hex[ch & 0xF];
            } else {
                oss << ch;
            }
            break;
        }
    }
    oss << '"';
    return oss.str();
}
} // namespace detail

class JsonArray {
public:
    using Storage = std::vector<JsonVariant>;

    JsonArray();
    JsonArray(const JsonArray& other) = default;
    JsonArray& operator=(const JsonArray& other) = default;

    JsonVariant& operator[](std::size_t index);
    const JsonVariant& operator[](std::size_t index) const;

    template <typename T>
    void add(const T& value);

    template <typename T>
    void set(std::size_t index, const T& value);

    void remove(std::size_t index);
    void clear();
    std::size_t size() const;

    using iterator = Storage::iterator;
    using const_iterator = Storage::const_iterator;

    iterator begin();
    iterator end();
    const_iterator begin() const;
    const_iterator end() const;

    const Storage& storage() const;
    Storage& storage();

private:
    explicit JsonArray(std::shared_ptr<Storage> storage);

    std::shared_ptr<Storage> storage_;

    friend class JsonVariant;
    friend class JsonObject;
    friend std::string serializeToString(const JsonVariant& value);
};

class JsonObject {
public:
    using Storage = std::map<std::string, JsonVariant>;

    JsonObject();
    JsonObject(const JsonObject& other) = default;
    JsonObject& operator=(const JsonObject& other) = default;

    JsonVariant& operator[](const std::string& key);
    JsonVariant& operator[](const char* key);
    const JsonVariant& operator[](const std::string& key) const;
    const JsonVariant& operator[](const char* key) const;

    bool containsKey(const std::string& key) const;
    bool containsKey(const char* key) const;

    void remove(const std::string& key);
    void remove(const char* key);

    void clear();
    std::size_t size() const;

    using iterator = Storage::iterator;
    using const_iterator = Storage::const_iterator;

    iterator begin();
    iterator end();
    const_iterator begin() const;
    const_iterator end() const;

    JsonArray createNestedArray(const std::string& key);
    JsonArray createNestedArray(const char* key);

    JsonObject createNestedObject(const std::string& key);
    JsonObject createNestedObject(const char* key);

    template <typename T>
    void set(const std::string& key, const T& value);
    template <typename T>
    void set(const char* key, const T& value);

    template <typename T>
    T get(const std::string& key) const;
    template <typename T>
    T get(const char* key) const;

    const Storage& storage() const;
    Storage& storage();

private:
    explicit JsonObject(std::shared_ptr<Storage> storage);

    std::shared_ptr<Storage> storage_;

    friend class JsonVariant;
    friend std::string serializeToString(const JsonVariant& value);
};

class JsonVariant {
public:
    enum class Type {
        Null,
        Number,
        String,
        Object,
        Array,
        Boolean
    };

    JsonVariant();
    JsonVariant(double value);
    JsonVariant(int value);
    JsonVariant(long value);
    JsonVariant(long long value);
    JsonVariant(unsigned long value);
    JsonVariant(unsigned long long value);
    JsonVariant(const char* value);
    JsonVariant(const std::string& value);
    JsonVariant(bool value);
    JsonVariant(const JsonObject& value);
    JsonVariant(const JsonArray& value);

    JsonVariant& operator=(double value);
    JsonVariant& operator=(int value);
    JsonVariant& operator=(long value);
    JsonVariant& operator=(long long value);
    JsonVariant& operator=(unsigned long value);
    JsonVariant& operator=(unsigned long long value);
    JsonVariant& operator=(const char* value);
    JsonVariant& operator=(const std::string& value);
    JsonVariant& operator=(bool value);
    JsonVariant& operator=(const JsonObject& value);
    JsonVariant& operator=(const JsonArray& value);

    JsonVariant& operator[](const std::string& key);
    JsonVariant& operator[](const char* key);
    JsonVariant& operator[](std::size_t index);
    JsonVariant& operator[](int index);
    const JsonVariant& operator[](const std::string& key) const;
    const JsonVariant& operator[](const char* key) const;
    const JsonVariant& operator[](std::size_t index) const;
    const JsonVariant& operator[](int index) const;

    template <typename T>
    T to();

    template <typename T>
    T as() const;

    Type type() const;

    const std::string& asString() const;
    double asDouble() const;
    bool asBool() const;
    const JsonObject& asObject() const;
    const JsonArray& asArray() const;

private:
    void ensureObject();
    void ensureArray();

    Type type_;
    double number_;
    bool bool_;
    std::string string_;
    JsonObject object_;
    JsonArray array_;

    friend std::string serializeToString(const JsonVariant& value);
};

class JsonDocument : public JsonObject {
public:
    JsonDocument();
    explicit JsonDocument(std::size_t capacity);
};

class DynamicJsonDocument : public JsonDocument {
public:
    explicit DynamicJsonDocument(std::size_t capacity = 0);
};

class StaticJsonDocument : public JsonDocument {
public:
    explicit StaticJsonDocument(std::size_t capacity = 0);
};

std::string serializeToString(const JsonVariant& value);
std::string serializeToString(const JsonObject& value);
std::string serializeToString(const JsonArray& value);

void serializeJson(const JsonDocument& doc, SerialMock& serial);
void serializeJson(const JsonObject& obj, SerialMock& serial);
void serializeJson(const JsonArray& arr, SerialMock& serial);

void serializeJson(const JsonDocument& doc, std::ostream& os);
void serializeJson(const JsonObject& obj, std::ostream& os);
void serializeJson(const JsonArray& arr, std::ostream& os);

inline void serializeJson(const JsonDocument& doc, std::string& out) {
    out = serializeToString(static_cast<const JsonObject&>(doc));
}

inline void serializeJson(const JsonObject& obj, std::string& out) {
    out = serializeToString(obj);
}

inline void serializeJson(const JsonArray& arr, std::string& out) {
    out = serializeToString(arr);
}

void serializeJsonPretty(const JsonDocument& doc, SerialMock& serial, unsigned indentWidth = 2);

int deserializeJson(JsonDocument& doc, const std::string& json);
int deserializeJson(JsonDocument& doc, const char* json);

// Implementation details below

inline JsonArray::JsonArray()
    : storage_(std::make_shared<Storage>()) {}

inline JsonArray::JsonArray(std::shared_ptr<Storage> storage)
    : storage_(std::move(storage)) {}

inline JsonVariant& JsonArray::operator[](std::size_t index) {
    if (index >= storage_->size()) {
        storage_->resize(index + 1);
    }
    return (*storage_)[index];
}

inline const JsonVariant& JsonArray::operator[](std::size_t index) const {
    if (index >= storage_->size()) {
        throw std::out_of_range("JsonArray index out of range");
    }
    return (*storage_)[index];
}

template <typename T>
inline void JsonArray::add(const T& value) {
    storage_->emplace_back(value);
}

template <typename T>
inline void JsonArray::set(std::size_t index, const T& value) {
    (*this)[index] = value;
}

inline void JsonArray::remove(std::size_t index) {
    if (index < storage_->size()) {
        storage_->erase(storage_->begin() + static_cast<std::ptrdiff_t>(index));
    }
}

inline void JsonArray::clear() {
    storage_->clear();
}

inline std::size_t JsonArray::size() const {
    return storage_->size();
}

inline JsonArray::iterator JsonArray::begin() {
    return storage_->begin();
}

inline JsonArray::iterator JsonArray::end() {
    return storage_->end();
}

inline JsonArray::const_iterator JsonArray::begin() const {
    return storage_->begin();
}

inline JsonArray::const_iterator JsonArray::end() const {
    return storage_->end();
}

inline const JsonArray::Storage& JsonArray::storage() const {
    return *storage_;
}

inline JsonArray::Storage& JsonArray::storage() {
    return *storage_;
}

inline JsonObject::JsonObject()
    : storage_(std::make_shared<Storage>()) {}

inline JsonObject::JsonObject(std::shared_ptr<Storage> storage)
    : storage_(std::move(storage)) {}

inline JsonVariant& JsonObject::operator[](const std::string& key) {
    return (*storage_)[key];
}

inline JsonVariant& JsonObject::operator[](const char* key) {
    return (*this)[std::string(key)];
}

inline const JsonVariant& JsonObject::operator[](const std::string& key) const {
    auto it = storage_->find(key);
    if (it == storage_->end()) {
        static JsonVariant nullVariant;
        return nullVariant;
    }
    return it->second;
}

inline const JsonVariant& JsonObject::operator[](const char* key) const {
    return (*this)[std::string(key)];
}

inline bool JsonObject::containsKey(const std::string& key) const {
    return storage_->find(key) != storage_->end();
}

inline bool JsonObject::containsKey(const char* key) const {
    return containsKey(std::string(key));
}

inline void JsonObject::remove(const std::string& key) {
    storage_->erase(key);
}

inline void JsonObject::remove(const char* key) {
    remove(std::string(key));
}

inline void JsonObject::clear() {
    storage_->clear();
}

inline std::size_t JsonObject::size() const {
    return storage_->size();
}

inline JsonObject::iterator JsonObject::begin() {
    return storage_->begin();
}

inline JsonObject::iterator JsonObject::end() {
    return storage_->end();
}

inline JsonObject::const_iterator JsonObject::begin() const {
    return storage_->begin();
}

inline JsonObject::const_iterator JsonObject::end() const {
    return storage_->end();
}

inline JsonArray JsonObject::createNestedArray(const std::string& key) {
    JsonArray arr;
    (*storage_)[key] = arr;
    return JsonArray(arr);
}

inline JsonArray JsonObject::createNestedArray(const char* key) {
    return createNestedArray(std::string(key));
}

inline JsonObject JsonObject::createNestedObject(const std::string& key) {
    JsonObject obj;
    (*storage_)[key] = obj;
    return JsonObject(obj);
}

inline JsonObject JsonObject::createNestedObject(const char* key) {
    return createNestedObject(std::string(key));
}

template <typename T>
inline void JsonObject::set(const std::string& key, const T& value) {
    (*this)[key] = value;
}

template <typename T>
inline void JsonObject::set(const char* key, const T& value) {
    set(std::string(key), value);
}

template <typename T>
inline T JsonObject::get(const std::string& key) const {
    auto it = storage_->find(key);
    if (it == storage_->end()) {
        return T();
    }
    return it->second.template as<T>();
}

template <typename T>
inline T JsonObject::get(const char* key) const {
    return get<T>(std::string(key));
}

inline const JsonObject::Storage& JsonObject::storage() const {
    return *storage_;
}

inline JsonObject::Storage& JsonObject::storage() {
    return *storage_;
}

inline JsonVariant::JsonVariant()
    : type_(Type::Null), number_(0.0), bool_(false), string_(), object_(), array_() {}

inline JsonVariant::JsonVariant(double value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(int value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(long value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(long long value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(unsigned long value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(unsigned long long value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(const char* value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(const std::string& value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(bool value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(const JsonObject& value) : JsonVariant() { *this = value; }
inline JsonVariant::JsonVariant(const JsonArray& value) : JsonVariant() { *this = value; }

inline JsonVariant& JsonVariant::operator=(double value) {
    type_ = Type::Number;
    number_ = value;
    return *this;
}

inline JsonVariant& JsonVariant::operator=(int value) {
    return (*this = static_cast<double>(value));
}

inline JsonVariant& JsonVariant::operator=(long value) {
    return (*this = static_cast<double>(value));
}

inline JsonVariant& JsonVariant::operator=(long long value) {
    return (*this = static_cast<double>(value));
}

inline JsonVariant& JsonVariant::operator=(unsigned long value) {
    return (*this = static_cast<double>(value));
}

inline JsonVariant& JsonVariant::operator=(unsigned long long value) {
    return (*this = static_cast<double>(value));
}

inline JsonVariant& JsonVariant::operator=(const char* value) {
    type_ = Type::String;
    string_ = value ? std::string(value) : std::string();
    return *this;
}

inline JsonVariant& JsonVariant::operator=(const std::string& value) {
    type_ = Type::String;
    string_ = value;
    return *this;
}

inline JsonVariant& JsonVariant::operator=(bool value) {
    type_ = Type::Boolean;
    bool_ = value;
    return *this;
}

inline JsonVariant& JsonVariant::operator=(const JsonObject& value) {
    type_ = Type::Object;
    object_ = value;
    return *this;
}

inline JsonVariant& JsonVariant::operator=(const JsonArray& value) {
    type_ = Type::Array;
    array_ = value;
    return *this;
}

inline void JsonVariant::ensureObject() {
    if (type_ != Type::Object) {
        object_ = JsonObject();
        type_ = Type::Object;
    }
}

inline void JsonVariant::ensureArray() {
    if (type_ != Type::Array) {
        array_ = JsonArray();
        type_ = Type::Array;
    }
}

inline JsonVariant& JsonVariant::operator[](const std::string& key) {
    ensureObject();
    return object_[key];
}

inline JsonVariant& JsonVariant::operator[](const char* key) {
    return (*this)[std::string(key)];
}

inline JsonVariant& JsonVariant::operator[](std::size_t index) {
    ensureArray();
    return array_[index];
}

inline JsonVariant& JsonVariant::operator[](int index) {
    if (index < 0) {
        throw std::out_of_range("Negative index not allowed");
    }
    return (*this)[static_cast<std::size_t>(index)];
}

inline const JsonVariant& JsonVariant::operator[](const std::string& key) const {
    if (type_ != Type::Object) {
        static JsonVariant nullVariant;
        return nullVariant;
    }
    return object_[key];
}

inline const JsonVariant& JsonVariant::operator[](const char* key) const {
    return (*this)[std::string(key)];
}

inline const JsonVariant& JsonVariant::operator[](std::size_t index) const {
    if (type_ != Type::Array) {
        static JsonVariant nullVariant;
        return nullVariant;
    }
    return array_[index];
}

inline const JsonVariant& JsonVariant::operator[](int index) const {
    if (index < 0) {
        static JsonVariant nullVariant;
        return nullVariant;
    }
    return (*this)[static_cast<std::size_t>(index)];
}

inline JsonVariant::Type JsonVariant::type() const {
    return type_;
}

inline const std::string& JsonVariant::asString() const {
    return string_;
}

inline double JsonVariant::asDouble() const {
    return number_;
}

inline bool JsonVariant::asBool() const {
    return bool_;
}

inline const JsonObject& JsonVariant::asObject() const {
    return object_;
}

inline const JsonArray& JsonVariant::asArray() const {
    return array_;
}

template <>
inline JsonArray JsonVariant::to<JsonArray>() {
    ensureArray();
    return array_;
}

template <>
inline JsonObject JsonVariant::to<JsonObject>() {
    ensureObject();
    return object_;
}

template <>
inline const char* JsonVariant::as<const char*>() const {
    return string_.c_str();
}

template <>
inline std::string JsonVariant::as<std::string>() const {
    return string_;
}

template <>
inline double JsonVariant::as<double>() const {
    return number_;
}

template <>
inline int JsonVariant::as<int>() const {
    return static_cast<int>(number_);
}

template <>
inline bool JsonVariant::as<bool>() const {
    return bool_;
}

template <>
inline JsonObject JsonVariant::as<JsonObject>() const {
    return object_;
}

template <>
inline JsonArray JsonVariant::as<JsonArray>() const {
    return array_;
}

inline JsonDocument::JsonDocument() : JsonObject() {}
inline JsonDocument::JsonDocument(std::size_t) : JsonObject() {}
inline DynamicJsonDocument::DynamicJsonDocument(std::size_t capacity) : JsonDocument(capacity) { (void)capacity; }
inline StaticJsonDocument::StaticJsonDocument(std::size_t capacity) : JsonDocument(capacity) { (void)capacity; }

inline std::string serializeToString(const JsonArray& value) {
    std::ostringstream oss;
    oss << '[';
    for (std::size_t i = 0; i < value.storage().size(); ++i) {
        if (i > 0) {
            oss << ',';
        }
        oss << serializeToString(value.storage()[i]);
    }
    oss << ']';
    return oss.str();
}

inline std::string serializeToString(const JsonObject& value) {
    std::ostringstream oss;
    oss << '{';
    bool first = true;
    for (const auto& kv : value.storage()) {
        if (!first) {
            oss << ',';
        }
        first = false;
        oss << detail::escapeString(kv.first) << ':' << serializeToString(kv.second);
    }
    oss << '}';
    return oss.str();
}

inline std::string serializeToString(const JsonVariant& value) {
    switch (value.type_) {
    case JsonVariant::Type::Null:
        return "null";
    case JsonVariant::Type::Number: {
        std::ostringstream oss;
        oss << value.number_;
        return oss.str();
    }
    case JsonVariant::Type::String:
        return detail::escapeString(value.string_);
    case JsonVariant::Type::Boolean:
        return value.bool_ ? "true" : "false";
    case JsonVariant::Type::Object:
        return serializeToString(value.object_);
    case JsonVariant::Type::Array:
        return serializeToString(value.array_);
    default:
        return "null";
    }
}

inline void serializeJson(const JsonDocument& doc, SerialMock& serial) {
    serial.print(serializeToString(static_cast<const JsonObject&>(doc)));
}

inline void serializeJson(const JsonObject& obj, SerialMock& serial) {
    serial.print(serializeToString(obj));
}

inline void serializeJson(const JsonArray& arr, SerialMock& serial) {
    serial.print(serializeToString(arr));
}

inline void serializeJson(const JsonDocument& doc, std::ostream& os) {
    os << serializeToString(static_cast<const JsonObject&>(doc));
}

inline void serializeJson(const JsonObject& obj, std::ostream& os) {
    os << serializeToString(obj);
}

inline void serializeJson(const JsonArray& arr, std::ostream& os) {
    os << serializeToString(arr);
}

inline void indentPretty(const JsonVariant& value, std::ostream& os, unsigned indentWidth, unsigned level) {
    const std::string indent(indentWidth * level, ' ');
    const std::string indentNext(indentWidth * (level + 1), ' ');

    switch (value.type()) {
    case JsonVariant::Type::Null:
        os << "null";
        break;
    case JsonVariant::Type::Number:
        os << value.asDouble();
        break;
    case JsonVariant::Type::String:
        os << detail::escapeString(value.asString());
        break;
    case JsonVariant::Type::Boolean:
        os << (value.asBool() ? "true" : "false");
        break;
    case JsonVariant::Type::Object: {
        os << "{\n";
        bool first = true;
        for (const auto& kv : value.asObject().storage()) {
            if (!first) {
                os << ",\n";
            }
            first = false;
            os << indentNext << detail::escapeString(kv.first) << ": ";
            indentPretty(kv.second, os, indentWidth, level + 1);
        }
        os << "\n" << indent << "}";
        break;
    }
    case JsonVariant::Type::Array: {
        os << "[\n";
        const auto& arr = value.asArray().storage();
        for (std::size_t i = 0; i < arr.size(); ++i) {
            if (i > 0) {
                os << ",\n";
            }
            os << indentNext;
            indentPretty(arr[i], os, indentWidth, level + 1);
        }
        os << "\n" << indent << "]";
        break;
    }
    }
}

inline void serializeJsonPretty(const JsonDocument& doc, SerialMock& serial, unsigned indentWidth) {
    std::ostringstream oss;
    JsonVariant wrapper(static_cast<const JsonObject&>(doc));
    indentPretty(wrapper, oss, indentWidth, 0);
    serial.print(oss.str());
}

inline void skipWhitespace(const std::string& json, std::size_t& i) {
    while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) {
        ++i;
    }
}

inline std::string parseString(const std::string& json, std::size_t& i) {
    if (json[i] != '"') {
        throw std::runtime_error("Expected string");
    }
    ++i;
    std::ostringstream oss;
    while (i < json.size()) {
        char ch = json[i++];
        if (ch == '"') {
            break;
        }
        if (ch == '\\') {
            if (i >= json.size()) {
                throw std::runtime_error("Invalid escape");
            }
            char esc = json[i++];
            switch (esc) {
            case '"': oss << '"'; break;
            case '\\': oss << '\\'; break;
            case '/': oss << '/'; break;
            case 'b': oss << '\b'; break;
            case 'f': oss << '\f'; break;
            case 'n': oss << '\n'; break;
            case 'r': oss << '\r'; break;
            case 't': oss << '\t'; break;
            default:
                throw std::runtime_error("Unsupported escape");
            }
        } else {
            oss << ch;
        }
    }
    if (i == 0 || json[i - 1] != '"') {
        throw std::runtime_error("Unterminated string");
    }
    return oss.str();
}

inline double parseNumber(const std::string& json, std::size_t& i) {
    std::size_t start = i;
    while (i < json.size() && (std::isdigit(static_cast<unsigned char>(json[i])) || json[i] == '-' || json[i] == '+' || json[i] == '.' || json[i] == 'e' || json[i] == 'E')) {
        ++i;
    }
    return std::stod(json.substr(start, i - start));
}

inline JsonVariant parseValue(const std::string& json, std::size_t& i);

inline JsonObject parseObject(const std::string& json, std::size_t& i) {
    JsonObject obj;
    ++i; // skip {
    skipWhitespace(json, i);
    if (i >= json.size()) {
        throw std::runtime_error("Unexpected end of JSON object");
    }
    if (json[i] == '}') {
        ++i;
        return obj;
    }
    while (i < json.size()) {
        skipWhitespace(json, i);
        if (i >= json.size()) {
            throw std::runtime_error("Unexpected end of JSON object");
        }
        std::string key = parseString(json, i);
        skipWhitespace(json, i);
        if (json[i] != ':') {
            throw std::runtime_error("Expected colon");
        }
        ++i;
        skipWhitespace(json, i);
        obj[key] = parseValue(json, i);
        skipWhitespace(json, i);
        if (i >= json.size()) {
            throw std::runtime_error("Unexpected end of JSON object");
        }
        if (json[i] == '}') {
            ++i;
            break;
        }
        if (json[i] != ',') {
            throw std::runtime_error("Expected comma");
        }
        ++i;
    }
    return obj;
}

inline JsonArray parseArray(const std::string& json, std::size_t& i) {
    JsonArray arr;
    ++i; // skip [
    skipWhitespace(json, i);
    if (i >= json.size()) {
        throw std::runtime_error("Unexpected end of JSON array");
    }
    if (json[i] == ']') {
        ++i;
        return arr;
    }
    while (i < json.size()) {
        skipWhitespace(json, i);
        if (i >= json.size()) {
            throw std::runtime_error("Unexpected end of JSON array");
        }
        arr.add(parseValue(json, i));
        skipWhitespace(json, i);
        if (i >= json.size()) {
            throw std::runtime_error("Unexpected end of JSON array");
        }
        if (json[i] == ']') {
            ++i;
            break;
        }
        if (json[i] != ',') {
            throw std::runtime_error("Expected comma");
        }
        ++i;
    }
    return arr;
}

inline JsonVariant parseValue(const std::string& json, std::size_t& i) {
    skipWhitespace(json, i);
    if (i >= json.size()) {
        throw std::runtime_error("Unexpected end of JSON");
    }
    char ch = json[i];
    if (ch == '"') {
        return JsonVariant(parseString(json, i));
    }
    if (ch == '{') {
        return JsonVariant(parseObject(json, i));
    }
    if (ch == '[') {
        return JsonVariant(parseArray(json, i));
    }
    if (std::isdigit(static_cast<unsigned char>(ch)) || ch == '-' || ch == '+') {
        return JsonVariant(parseNumber(json, i));
    }
    if (json.compare(i, 4, "true") == 0) {
        i += 4;
        return JsonVariant(true);
    }
    if (json.compare(i, 5, "false") == 0) {
        i += 5;
        return JsonVariant(false);
    }
    if (json.compare(i, 4, "null") == 0) {
        i += 4;
        return JsonVariant();
    }
    throw std::runtime_error("Invalid JSON value");
}

inline int deserializeJson(JsonDocument& doc, const std::string& json) {
    std::size_t i = 0;
    try {
        JsonVariant root = parseValue(json, i);
        doc.clear();
        if (root.type() == JsonVariant::Type::Object) {
            for (const auto& kv : root.asObject().storage()) {
                doc[kv.first] = kv.second;
            }
        } else {
            doc["value"] = root;
        }
        return 0;
    } catch (...) {
        return 1;
    }
}

inline int deserializeJson(JsonDocument& doc, const char* json) {
    return deserializeJson(doc, std::string(json ? json : ""));
}


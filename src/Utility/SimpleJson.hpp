#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace SimpleJson
{
class Value
{
public:
    enum class Type
    {
        Null,
        Boolean,
        Number,
        String,
        Array,
        Object
    };

    using Array = std::vector<Value>;
    using Object = std::map<std::string, Value>;

    Value();
    explicit Value(std::nullptr_t);
    explicit Value(bool value);
    explicit Value(double value);
    explicit Value(std::string value);
    explicit Value(Array value);
    explicit Value(Object value);

    [[nodiscard]] Type type() const;
    [[nodiscard]] bool isNull() const;
    [[nodiscard]] bool isBool() const;
    [[nodiscard]] bool isNumber() const;
    [[nodiscard]] bool isString() const;
    [[nodiscard]] bool isArray() const;
    [[nodiscard]] bool isObject() const;

    [[nodiscard]] bool asBool(bool fallback = false) const;
    [[nodiscard]] int asInt(int fallback = 0) const;
    [[nodiscard]] double asDouble(double fallback = 0.0) const;
    [[nodiscard]] const std::string& asString() const;
    [[nodiscard]] std::string asStringOr(std::string fallback) const;
    [[nodiscard]] const Array& asArray() const;
    [[nodiscard]] const Object& asObject() const;

    [[nodiscard]] bool contains(const std::string& key) const;
    [[nodiscard]] const Value& get(const std::string& key) const;

private:
    Type m_type = Type::Null;
    bool m_bool = false;
    double m_number = 0.0;
    std::string m_string;
    Array m_array;
    Object m_object;
};

class Parser
{
public:
    [[nodiscard]] bool parse(const std::string& text, Value& outValue, std::string& outError);

private:
    [[nodiscard]] bool parseValue(Value& outValue);
    [[nodiscard]] bool parseObject(Value& outValue);
    [[nodiscard]] bool parseArray(Value& outValue);
    [[nodiscard]] bool parseString(std::string& outValue);
    [[nodiscard]] bool parseNumber(Value& outValue);
    [[nodiscard]] bool parseLiteral(const char* literal, Value value, Value& outValue);

    void skipWhitespace();
    [[nodiscard]] bool consume(char expected);
    [[nodiscard]] bool eof() const;
    [[nodiscard]] char peek() const;
    char advance();
    void fail(const std::string& message);

    const std::string* m_text = nullptr;
    std::size_t m_pos = 0;
    std::string* m_error = nullptr;
};

[[nodiscard]] bool parseFile(const std::filesystem::path& path, Value& outValue, std::string& outError);
}

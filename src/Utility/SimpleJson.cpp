#include "SimpleJson.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>

namespace
{
const std::string emptyString;
const SimpleJson::Value::Array emptyArray;
const SimpleJson::Value::Object emptyObject;

int hexValue(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }

    if (c >= 'a' && c <= 'f')
    {
        return 10 + c - 'a';
    }

    if (c >= 'A' && c <= 'F')
    {
        return 10 + c - 'A';
    }

    return -1;
}

void appendUtf8(std::string& out, unsigned int codepoint)
{
    if (codepoint <= 0x7F)
    {
        out.push_back(static_cast<char>(codepoint));
    }
    else if (codepoint <= 0x7FF)
    {
        out.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    else if (codepoint <= 0xFFFF)
    {
        out.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    else
    {
        out.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}
}

namespace SimpleJson
{
Value::Value() = default;
Value::Value(std::nullptr_t) {}
Value::Value(bool value) : m_type(Type::Boolean), m_bool(value) {}
Value::Value(double value) : m_type(Type::Number), m_number(value) {}
Value::Value(std::string value) : m_type(Type::String), m_string(std::move(value)) {}
Value::Value(Array value) : m_type(Type::Array), m_array(std::move(value)) {}
Value::Value(Object value) : m_type(Type::Object), m_object(std::move(value)) {}

Value::Type Value::type() const
{
    return m_type;
}

bool Value::isNull() const
{
    return m_type == Type::Null;
}

bool Value::isBool() const
{
    return m_type == Type::Boolean;
}

bool Value::isNumber() const
{
    return m_type == Type::Number;
}

bool Value::isString() const
{
    return m_type == Type::String;
}

bool Value::isArray() const
{
    return m_type == Type::Array;
}

bool Value::isObject() const
{
    return m_type == Type::Object;
}

bool Value::asBool(bool fallback) const
{
    return isBool() ? m_bool : fallback;
}

int Value::asInt(int fallback) const
{
    return isNumber() ? static_cast<int>(m_number) : fallback;
}

double Value::asDouble(double fallback) const
{
    return isNumber() ? m_number : fallback;
}

const std::string& Value::asString() const
{
    return isString() ? m_string : emptyString;
}

std::string Value::asStringOr(std::string fallback) const
{
    return isString() ? m_string : fallback;
}

const Value::Array& Value::asArray() const
{
    return isArray() ? m_array : emptyArray;
}

const Value::Object& Value::asObject() const
{
    return isObject() ? m_object : emptyObject;
}

bool Value::contains(const std::string& key) const
{
    return isObject() && m_object.find(key) != m_object.end();
}

const Value& Value::get(const std::string& key) const
{
    static const Value nullValue;

    if (!isObject())
    {
        return nullValue;
    }

    const auto found = m_object.find(key);
    return found != m_object.end() ? found->second : nullValue;
}

bool Parser::parse(const std::string& text, Value& outValue, std::string& outError)
{
    m_text = &text;
    m_pos = 0;
    m_error = &outError;
    outError.clear();

    skipWhitespace();
    if (!parseValue(outValue))
    {
        return false;
    }

    skipWhitespace();
    if (!eof())
    {
        fail("Unexpected trailing characters");
        return false;
    }

    return true;
}

bool Parser::parseValue(Value& outValue)
{
    skipWhitespace();
    if (eof())
    {
        fail("Unexpected end of JSON");
        return false;
    }

    const char c = peek();
    if (c == '{')
    {
        return parseObject(outValue);
    }
    if (c == '[')
    {
        return parseArray(outValue);
    }
    if (c == '"')
    {
        std::string text;
        if (!parseString(text))
        {
            return false;
        }
        outValue = Value(std::move(text));
        return true;
    }
    if (c == 't')
    {
        return parseLiteral("true", Value(true), outValue);
    }
    if (c == 'f')
    {
        return parseLiteral("false", Value(false), outValue);
    }
    if (c == 'n')
    {
        return parseLiteral("null", Value(nullptr), outValue);
    }
    if (c == '-' || std::isdigit(static_cast<unsigned char>(c)))
    {
        return parseNumber(outValue);
    }

    fail("Unexpected token");
    return false;
}

bool Parser::parseObject(Value& outValue)
{
    if (!consume('{'))
    {
        return false;
    }

    Value::Object object;
    skipWhitespace();
    if (!eof() && peek() == '}')
    {
        advance();
        outValue = Value(std::move(object));
        return true;
    }

    while (true)
    {
        skipWhitespace();
        std::string key;
        if (!parseString(key))
        {
            return false;
        }

        skipWhitespace();
        if (!consume(':'))
        {
            return false;
        }

        Value value;
        if (!parseValue(value))
        {
            return false;
        }

        object.emplace(std::move(key), std::move(value));
        skipWhitespace();

        if (!eof() && peek() == '}')
        {
            advance();
            outValue = Value(std::move(object));
            return true;
        }

        if (!consume(','))
        {
            return false;
        }
    }
}

bool Parser::parseArray(Value& outValue)
{
    if (!consume('['))
    {
        return false;
    }

    Value::Array array;
    skipWhitespace();
    if (!eof() && peek() == ']')
    {
        advance();
        outValue = Value(std::move(array));
        return true;
    }

    while (true)
    {
        Value value;
        if (!parseValue(value))
        {
            return false;
        }

        array.push_back(std::move(value));
        skipWhitespace();

        if (!eof() && peek() == ']')
        {
            advance();
            outValue = Value(std::move(array));
            return true;
        }

        if (!consume(','))
        {
            return false;
        }
    }
}

bool Parser::parseString(std::string& outValue)
{
    if (!consume('"'))
    {
        return false;
    }

    outValue.clear();
    while (!eof())
    {
        const char c = advance();
        if (c == '"')
        {
            return true;
        }

        if (c != '\\')
        {
            outValue.push_back(c);
            continue;
        }

        if (eof())
        {
            fail("Incomplete string escape");
            return false;
        }

        const char escaped = advance();
        switch (escaped)
        {
        case '"':
        case '\\':
        case '/':
            outValue.push_back(escaped);
            break;
        case 'b':
            outValue.push_back('\b');
            break;
        case 'f':
            outValue.push_back('\f');
            break;
        case 'n':
            outValue.push_back('\n');
            break;
        case 'r':
            outValue.push_back('\r');
            break;
        case 't':
            outValue.push_back('\t');
            break;
        case 'u':
        {
            unsigned int codepoint = 0;
            for (int i = 0; i < 4; ++i)
            {
                if (eof())
                {
                    fail("Incomplete unicode escape");
                    return false;
                }
                const int value = hexValue(advance());
                if (value < 0)
                {
                    fail("Invalid unicode escape");
                    return false;
                }
                codepoint = (codepoint << 4) | static_cast<unsigned int>(value);
            }
            appendUtf8(outValue, codepoint);
            break;
        }
        default:
            fail("Unknown string escape");
            return false;
        }
    }

    fail("Unterminated string");
    return false;
}

bool Parser::parseNumber(Value& outValue)
{
    const std::size_t start = m_pos;

    if (peek() == '-')
    {
        advance();
    }

    if (eof())
    {
        fail("Incomplete number");
        return false;
    }

    if (peek() == '0')
    {
        advance();
    }
    else if (std::isdigit(static_cast<unsigned char>(peek())))
    {
        while (!eof() && std::isdigit(static_cast<unsigned char>(peek())))
        {
            advance();
        }
    }
    else
    {
        fail("Invalid number");
        return false;
    }

    if (!eof() && peek() == '.')
    {
        advance();
        if (eof() || !std::isdigit(static_cast<unsigned char>(peek())))
        {
            fail("Invalid decimal number");
            return false;
        }
        while (!eof() && std::isdigit(static_cast<unsigned char>(peek())))
        {
            advance();
        }
    }

    if (!eof() && (peek() == 'e' || peek() == 'E'))
    {
        advance();
        if (!eof() && (peek() == '+' || peek() == '-'))
        {
            advance();
        }
        if (eof() || !std::isdigit(static_cast<unsigned char>(peek())))
        {
            fail("Invalid number exponent");
            return false;
        }
        while (!eof() && std::isdigit(static_cast<unsigned char>(peek())))
        {
            advance();
        }
    }

    try
    {
        outValue = Value(std::stod(m_text->substr(start, m_pos - start)));
        return true;
    }
    catch (...)
    {
        fail("Number is out of range");
        return false;
    }
}

bool Parser::parseLiteral(const char* literal, Value value, Value& outValue)
{
    for (const char* cursor = literal; *cursor != '\0'; ++cursor)
    {
        if (eof() || advance() != *cursor)
        {
            fail("Invalid literal");
            return false;
        }
    }

    outValue = std::move(value);
    return true;
}

void Parser::skipWhitespace()
{
    while (!eof() && std::isspace(static_cast<unsigned char>(peek())))
    {
        advance();
    }
}

bool Parser::consume(char expected)
{
    if (eof() || peek() != expected)
    {
        std::string message = "Expected '";
        message.push_back(expected);
        message.push_back('\'');
        fail(message);
        return false;
    }

    advance();
    return true;
}

bool Parser::eof() const
{
    return !m_text || m_pos >= m_text->size();
}

char Parser::peek() const
{
    return (*m_text)[m_pos];
}

char Parser::advance()
{
    return (*m_text)[m_pos++];
}

void Parser::fail(const std::string& message)
{
    if (m_error && m_error->empty())
    {
        std::ostringstream stream;
        stream << message << " at byte " << m_pos;
        *m_error = stream.str();
    }
}

bool parseFile(const std::filesystem::path& path, Value& outValue, std::string& outError)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        outError = "Could not open JSON file: " + path.string();
        return false;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();

    Parser parser;
    return parser.parse(buffer.str(), outValue, outError);
}
}

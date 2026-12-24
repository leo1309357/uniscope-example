#include "game/model/Json.h"

#include <cctype>
#include <cstdlib>
#include <cstdint>
#include <utility>

namespace uniscope::game::json {

namespace {

constexpr int kMaxDepth = 64;

class Parser {
public:
    explicit Parser(const std::string& text) : text_(text) {}

    bool parseDocument(Value* out, std::string* error) {
        // Tolerate a UTF-8 BOM at the start of the file.
        if (text_.size() >= 3
            && static_cast<unsigned char>(text_[0]) == 0xEF
            && static_cast<unsigned char>(text_[1]) == 0xBB
            && static_cast<unsigned char>(text_[2]) == 0xBF) {
            pos_ = 3;
        }
        skipWhitespace();
        if (!parseValue(out, 0)) {
            if (error != nullptr) {
                *error = error_;
            }
            return false;
        }
        skipWhitespace();
        if (pos_ != text_.size()) {
            fail("unexpected trailing characters");
            if (error != nullptr) {
                *error = error_;
            }
            return false;
        }
        return true;
    }

private:
    bool fail(const std::string& message) {
        if (error_.empty()) {
            std::size_t line = 1;
            std::size_t column = 1;
            const std::size_t end = pos_ < text_.size() ? pos_ : text_.size();
            for (std::size_t i = 0; i < end; ++i) {
                if (text_[i] == '\n') {
                    ++line;
                    column = 1;
                } else {
                    ++column;
                }
            }
            error_ = message + " at line " + std::to_string(line)
                + ", column " + std::to_string(column);
        }
        return false;
    }

    bool atEnd() const { return pos_ >= text_.size(); }
    char peek() const { return text_[pos_]; }

    void skipWhitespace() {
        while (!atEnd()) {
            const char ch = text_[pos_];
            if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    bool consumeLiteral(const char* literal) {
        const std::size_t start = pos_;
        for (std::size_t i = 0; literal[i] != '\0'; ++i) {
            if (atEnd() || text_[pos_] != literal[i]) {
                pos_ = start;
                return false;
            }
            ++pos_;
        }
        return true;
    }

    bool parseValue(Value* out, int depth) {
        if (depth > kMaxDepth) {
            return fail("maximum nesting depth exceeded");
        }
        skipWhitespace();
        if (atEnd()) {
            return fail("unexpected end of input");
        }
        const char ch = peek();
        switch (ch) {
        case '{':
            return parseObject(out, depth);
        case '[':
            return parseArray(out, depth);
        case '"': {
            std::string string;
            if (!parseString(&string)) {
                return false;
            }
            *out = Value(std::move(string));
            return true;
        }
        case 't':
            if (!consumeLiteral("true")) {
                return fail("invalid literal");
            }
            *out = Value(true);
            return true;
        case 'f':
            if (!consumeLiteral("false")) {
                return fail("invalid literal");
            }
            *out = Value(false);
            return true;
        case 'n':
            if (!consumeLiteral("null")) {
                return fail("invalid literal");
            }
            *out = Value();
            return true;
        default:
            if (ch == '-' || (ch >= '0' && ch <= '9')) {
                return parseNumber(out);
            }
            return fail("unexpected character");
        }
    }

    bool parseObject(Value* out, int depth) {
        ++pos_; // '{'
        Value::Object members;
        skipWhitespace();
        if (!atEnd() && peek() == '}') {
            ++pos_;
            *out = Value(std::move(members));
            return true;
        }
        while (true) {
            skipWhitespace();
            if (atEnd() || peek() != '"') {
                return fail("expected object key string");
            }
            std::string key;
            if (!parseString(&key)) {
                return false;
            }
            skipWhitespace();
            if (atEnd() || peek() != ':') {
                return fail("expected ':' after object key");
            }
            ++pos_;
            Value value;
            if (!parseValue(&value, depth + 1)) {
                return false;
            }
            members.emplace_back(std::move(key), std::move(value));
            skipWhitespace();
            if (atEnd()) {
                return fail("unterminated object");
            }
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            if (peek() == '}') {
                ++pos_;
                *out = Value(std::move(members));
                return true;
            }
            return fail("expected ',' or '}' in object");
        }
    }

    bool parseArray(Value* out, int depth) {
        ++pos_; // '['
        Value::Array items;
        skipWhitespace();
        if (!atEnd() && peek() == ']') {
            ++pos_;
            *out = Value(std::move(items));
            return true;
        }
        while (true) {
            Value item;
            if (!parseValue(&item, depth + 1)) {
                return false;
            }
            items.push_back(std::move(item));
            skipWhitespace();
            if (atEnd()) {
                return fail("unterminated array");
            }
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            if (peek() == ']') {
                ++pos_;
                *out = Value(std::move(items));
                return true;
            }
            return fail("expected ',' or ']' in array");
        }
    }

    static void appendUtf8(std::string* out, std::uint32_t codePoint) {
        if (codePoint <= 0x7Fu) {
            out->push_back(static_cast<char>(codePoint));
        } else if (codePoint <= 0x7FFu) {
            out->push_back(static_cast<char>(0xC0u | (codePoint >> 6)));
            out->push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
        } else if (codePoint <= 0xFFFFu) {
            out->push_back(static_cast<char>(0xE0u | (codePoint >> 12)));
            out->push_back(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
            out->push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
        } else {
            out->push_back(static_cast<char>(0xF0u | (codePoint >> 18)));
            out->push_back(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
            out->push_back(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
            out->push_back(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
        }
    }

    bool parseHex4(std::uint32_t* out) {
        if (pos_ + 4 > text_.size()) {
            return fail("truncated unicode escape");
        }
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i) {
            const char ch = text_[pos_++];
            value <<= 4;
            if (ch >= '0' && ch <= '9') {
                value |= static_cast<std::uint32_t>(ch - '0');
            } else if (ch >= 'a' && ch <= 'f') {
                value |= static_cast<std::uint32_t>(ch - 'a' + 10);
            } else if (ch >= 'A' && ch <= 'F') {
                value |= static_cast<std::uint32_t>(ch - 'A' + 10);
            } else {
                return fail("invalid unicode escape");
            }
        }
        *out = value;
        return true;
    }

    bool parseString(std::string* out) {
        if (atEnd() || peek() != '"') {
            return fail("expected string");
        }
        ++pos_;
        std::string result;
        while (true) {
            if (atEnd()) {
                return fail("unterminated string");
            }
            const unsigned char ch = static_cast<unsigned char>(text_[pos_++]);
            if (ch == '"') {
                out->swap(result);
                return true;
            }
            if (ch < 0x20u) {
                return fail("unescaped control character in string");
            }
            if (ch != '\\') {
                result.push_back(static_cast<char>(ch));
                continue;
            }
            if (atEnd()) {
                return fail("unterminated escape sequence");
            }
            const char escaped = text_[pos_++];
            switch (escaped) {
            case '"': result.push_back('"'); break;
            case '\\': result.push_back('\\'); break;
            case '/': result.push_back('/'); break;
            case 'b': result.push_back('\b'); break;
            case 'f': result.push_back('\f'); break;
            case 'n': result.push_back('\n'); break;
            case 'r': result.push_back('\r'); break;
            case 't': result.push_back('\t'); break;
            case 'u': {
                std::uint32_t codePoint = 0;
                if (!parseHex4(&codePoint)) {
                    return false;
                }
                // Combine a UTF-16 surrogate pair into one code point.
                if (codePoint >= 0xD800u && codePoint <= 0xDBFFu
                    && pos_ + 1 < text_.size()
                    && text_[pos_] == '\\' && text_[pos_ + 1] == 'u') {
                    const std::size_t saved = pos_;
                    pos_ += 2;
                    std::uint32_t low = 0;
                    if (!parseHex4(&low)) {
                        return false;
                    }
                    if (low >= 0xDC00u && low <= 0xDFFFu) {
                        codePoint = 0x10000u
                            + ((codePoint - 0xD800u) << 10)
                            + (low - 0xDC00u);
                    } else {
                        pos_ = saved;
                    }
                }
                appendUtf8(&result, codePoint);
                break;
            }
            default:
                return fail("invalid escape sequence in string");
            }
        }
    }

    bool parseNumber(Value* out) {
        const std::size_t start = pos_;
        if (!atEnd() && peek() == '-') {
            ++pos_;
        }
        if (atEnd()) {
            return fail("invalid number");
        }
        if (peek() == '0') {
            ++pos_;
        } else if (peek() >= '1' && peek() <= '9') {
            while (!atEnd() && peek() >= '0' && peek() <= '9') {
                ++pos_;
            }
        } else {
            return fail("invalid number");
        }
        if (!atEnd() && peek() == '.') {
            ++pos_;
            if (atEnd() || peek() < '0' || peek() > '9') {
                return fail("invalid number fraction");
            }
            while (!atEnd() && peek() >= '0' && peek() <= '9') {
                ++pos_;
            }
        }
        if (!atEnd() && (peek() == 'e' || peek() == 'E')) {
            ++pos_;
            if (!atEnd() && (peek() == '+' || peek() == '-')) {
                ++pos_;
            }
            if (atEnd() || peek() < '0' || peek() > '9') {
                return fail("invalid number exponent");
            }
            while (!atEnd() && peek() >= '0' && peek() <= '9') {
                ++pos_;
            }
        }
        const std::string token = text_.substr(start, pos_ - start);
        char* end = nullptr;
        const double value = std::strtod(token.c_str(), &end);
        if (end == token.c_str() || *end != '\0') {
            return fail("invalid number");
        }
        *out = Value(value);
        return true;
    }

    const std::string& text_;
    std::size_t pos_ = 0;
    std::string error_;
};

} // namespace

bool parse(const std::string& text, Value* out, std::string* error) {
    if (out == nullptr) {
        if (error != nullptr) {
            *error = "json output value must not be null";
        }
        return false;
    }
    Parser parser(text);
    return parser.parseDocument(out, error);
}

} // namespace uniscope::game::json
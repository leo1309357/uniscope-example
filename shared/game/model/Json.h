#ifndef UNISCOPE_EXAMPLE_GAME_JSON_H
#define UNISCOPE_EXAMPLE_GAME_JSON_H

#include <string>
#include <utility>
#include <vector>

namespace uniscope::game::json {

// 轻量 JSON DOM（项目内自带的解析器，桌面与 Android 共用，无第三方依赖）。
class Value {
public:
    enum class Type {
        Null,
        Bool,
        Number,
        String,
        Array,
        Object,
    };

    using Array = std::vector<Value>;
    using Member = std::pair<std::string, Value>;
    using Object = std::vector<Member>;

    Value() = default;
    explicit Value(bool value) : type_(Type::Bool), boolValue_(value) {}
    explicit Value(double value) : type_(Type::Number), numberValue_(value) {}
    explicit Value(std::string value)
        : type_(Type::String), stringValue_(std::move(value)) {}
    explicit Value(Array value) : type_(Type::Array), arrayValue_(std::move(value)) {}
    explicit Value(Object value) : type_(Type::Object), objectValue_(std::move(value)) {}

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    bool asBool(bool fallback = false) const {
        return type_ == Type::Bool ? boolValue_ : fallback;
    }

    double asNumber(double fallback = 0.0) const {
        return type_ == Type::Number ? numberValue_ : fallback;
    }

    const std::string& asString() const {
        static const std::string kEmpty;
        return type_ == Type::String ? stringValue_ : kEmpty;
    }

    const Array& asArray() const {
        static const Array kEmpty;
        return type_ == Type::Array ? arrayValue_ : kEmpty;
    }

    const Object& asObject() const {
        static const Object kEmpty;
        return type_ == Type::Object ? objectValue_ : kEmpty;
    }

    // Object member lookup; nullptr when this is not an object or key is absent.
    const Value* find(const std::string& key) const {
        if (type_ != Type::Object) {
            return nullptr;
        }
        for (const Member& member : objectValue_) {
            if (member.first == key) {
                return &member.second;
            }
        }
        return nullptr;
    }

private:
    Type type_ = Type::Null;
    bool boolValue_ = false;
    double numberValue_ = 0.0;
    std::string stringValue_;
    Array arrayValue_;
    Object objectValue_;
};

// Parses a complete JSON document. On failure returns false and fills `error`
// with a message that includes the line and column.
bool parse(const std::string& text, Value* out, std::string* error = nullptr);

} // namespace uniscope::game::json

#endif
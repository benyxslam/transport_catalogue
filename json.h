#pragma once

#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <variant>
#include <cstddef>

namespace json {

class Node;
// Сохраните объявления Dict и Array без изменения
using Dict = std::map<std::string, Node>;
using Array = std::vector<Node>;
using JsonValue = std::variant<std::nullptr_t, Dict, Array, bool, std::string, double, int>;

// Эта ошибка должна выбрасываться при ошибках парсинга JSON
class ParsingError : public std::runtime_error {
public:
    using runtime_error::runtime_error;
};

class Node {
public:
    Node() = default;
    Node(std::nullptr_t) : value_(JsonValue{}) {}
    Node(bool value) : value_(value) {}
    Node(std::string value) : value_(std::move(value)) {}
    Node(double value) : value_(value) {}
    Node(int value) : value_(value) {}
    Node(Array value) : value_(std::move(value)) {}
    Node(Dict value) : value_(std::move(value)) {}
    
    const JsonValue& GetValue() const;
    JsonValue& GetValue();

    bool IsInt() const { return std::holds_alternative<int>(value_); }
    bool IsPureDouble() const { return std::holds_alternative<double>(value_); }
    bool IsDouble() const { return IsInt() || IsPureDouble(); }
    bool IsBool() const { return std::holds_alternative<bool>(value_); }
    bool IsString() const { return std::holds_alternative<std::string>(value_); }
    bool IsNull() const { return std::holds_alternative<std::nullptr_t>(value_); }
    bool IsArray() const { return std::holds_alternative<Array>(value_); }
    bool IsMap() const { return std::holds_alternative<Dict>(value_); }

    int AsInt() const;
    int& AsInt();
    bool AsBool() const;
    bool& AsBool();
    double AsDouble() const;
    double& AsDouble();
    const std::string& AsString() const;
    std::string& AsString();
    const Array& AsArray() const;
    Array& AsArray();
    const Dict& AsMap() const;
    Dict& AsMap();
    
private:
    JsonValue value_;
};

class Document {
public:
    explicit Document(Node root);

    const Node& GetRoot() const;

private:
    Node root_;
};

Document Load(std::istream& input);

void Print(const Document& doc, std::ostream& output);

bool operator==(const Node& lhs, const Node& rhs);
bool operator!=(const Node& lhs, const Node& rhs);
bool operator==(const Document& lhs, const Document& rhs);
bool operator!=(const Document& lhs, const Document& rhs);

}  // namespace json
#include "json.h"

using namespace std;

namespace json {

namespace {


Node LoadNode(istream& input);

void skipWhitespace(istream& input) {
    while (isspace(input.peek())) {
        input.get();
    }
}

Node LoadNumber(istream& input) {
    string numberStr;
    while (isdigit(input.peek()) || input.peek() == '.' || input.peek() == '-' || input.peek() == '+' || input.peek() == 'E' || input.peek() == 'e') {
        numberStr += input.get();
    }

    try {
        if (numberStr.find('.') != string::npos) {
            return Node(stod(numberStr));
        }
        if (numberStr.find('E') != string::npos) {
            return Node(stod(numberStr));
        }
        if (numberStr.find('e') != string::npos) {
            return Node(stod(numberStr));
        }
        return Node(stoi(numberStr));
    }
    catch (...) {
        throw ParsingError("Invalid number format");
    }
}

Node LoadTrue(istream& input) {
    static constexpr char expected[] = "true";
    for (size_t i = 0; i < 4; ++i) {
        if (input.get() != expected[i]) {
            throw ParsingError("Expected true");
        }
    }

    char next = input.peek();
    if (next != EOF && !std::isspace(next) && next != ',' && next != ']' && next != '}' && next != ')') {
        throw ParsingError("Expected separator after true");
    }

    return Node(true);
}

Node LoadFalse(istream& input) {
    static constexpr char expected[] = "false";
    for (size_t i = 0; i < 5; ++i) {
        if (input.get() != expected[i]) {
            throw ParsingError("Expected false");
        }
    }

    char next = input.peek();
    if (next != EOF && !std::isspace(next) && next != ',' && next != ']' && next != '}' && next != ')') {
        throw ParsingError("Expected separator after false");
    }
    return Node(false);
}

Node LoadNull(istream& input) {
    static constexpr char expected[] = "null";
    for (size_t i = 0; i < 4; ++i) {
        if (input.get() != expected[i]) {
            throw ParsingError("Expected null");
        }
    }

    char next = input.peek();
    if (next != EOF && !std::isspace(next) && next != ',' && next != ']' && next != '}' && next != ')') {
        throw ParsingError("Expected separator after null");
    }
    return Node(std::nullptr_t{});
}

Node LoadArray(istream& input) {
    Array result;

    for (char c; input >> c;) {
        if (c == ']') {
            return Node(std::move(result));
        }
        if (c != ',') {
            input.putback(c);
        }
        result.push_back(LoadNode(input));
        skipWhitespace(input);
    }

    throw ParsingError("Expected ]");
}

Node LoadString(std::istream& input) {
    using namespace std::literals;

    auto it = std::istreambuf_iterator<char>(input);
    auto end = std::istreambuf_iterator<char>();
    std::string s;
    while (true) {
        if (it == end) {
            // Поток закончился до того, как встретили закрывающую кавычку?
            throw ParsingError("String parsing error");
        }
        const char ch = *it;
        if (ch == '"') {
            // Встретили закрывающую кавычку
            ++it;
            break;
        }
        else if (ch == '\\') {
            // Встретили начало escape-последовательности
            ++it;
            if (it == end) {
                // Поток завершился сразу после символа обратной косой черты
                throw ParsingError("String parsing error");
            }
            const char escaped_char = *(it);
            // Обрабатываем одну из последовательностей: \\, \n, \t, \r, \"
            switch (escaped_char) {
            case 'n':
                s.push_back('\n');
                break;
            case 't':
                s.push_back('\t');
                break;
            case 'r':
                s.push_back('\r');
                break;
            case '"':
                s.push_back('"');
                break;
            case '\\':
                s.push_back('\\');
                break;
            default:
                // Встретили неизвестную escape-последовательность
                throw ParsingError("Unrecognized escape sequence \\"s + escaped_char);
            }
        }
        else if (ch == '\n' || ch == '\r') {
            // Строковый литерал внутри- JSON не может прерываться символами \r или \n
            throw ParsingError("Unexpected end of line"s);
        }
        else {
            // Просто считываем очередной символ и помещаем его в результирующую строку
            s.push_back(ch);
        }
        ++it;
    }

    return s;
}

Node LoadDict(istream& input) {
    Dict result;

    for (char c; input >> c;) {
        if (c == '}') {
            return Node(std::move(result));
        }
        if (c == ',') {
            input >> c;
        }

        string key = LoadString(input).AsString();
        input >> c;
        result.insert({move(key), LoadNode(input)});
        skipWhitespace(input);
    }

    throw ParsingError("Expected }");
}


Node LoadNode(istream& input) {
    skipWhitespace(input);

    char c;
    input >> c;

    switch (c) {
    case '[': return LoadArray(input);
    case '{': return LoadDict(input);
    case '"': return LoadString(input);
    case 't': input.putback(c); return LoadTrue(input);
    case 'f': input.putback(c); return LoadFalse(input);
    case 'n': input.putback(c); return LoadNull(input);
    default:
        input.putback(c);
        return LoadNumber(input);
    }
}


}  // namespace

//---------- Node ---------------

const JsonValue& Node::GetValue() const {
    return value_;
}

inline JsonValue& Node::GetValue() {
    return value_;
}

int Node::AsInt() const {
    if (IsInt()) {
        return std::get<int>(value_);
    }
    throw std::logic_error("Value is not an integer");
}

int& Node::AsInt() {
    if (IsInt()) {
        return std::get<int>(value_);
    }
    throw std::logic_error("Value is not an integer");
}

bool Node::AsBool() const {
    if (IsBool()) {
        return std::get<bool>(value_);
    }
    throw std::logic_error("Value is not a boolean");
}

bool& Node::AsBool() {
    if (IsBool()) {
        return std::get<bool>(value_);
    }
    throw std::logic_error("Value is not a boolean");
}

double Node::AsDouble() const {
    if (IsDouble()) {
        if (IsInt()) {
            return static_cast<double>(std::get<int>(value_));
        }
        return std::get<double>(value_);
    }
    throw std::logic_error("Value is not a number");
}

double& Node::AsDouble() {
    if (IsDouble()) {
        if (IsInt()) {
            auto& int_val = std::get<int>(value_);
            value_ = static_cast<double>(int_val);
            return std::get<double>(value_);
        }
        return std::get<double>(value_);
    }
    throw std::logic_error("Value is not a number");
}

const std::string& Node::AsString() const {
    if (IsString()) {
        return std::get<std::string>(value_);
    }
    throw std::logic_error("Value is not a string");
}

std::string& Node::AsString() {
    if (IsString()) {
        return std::get<std::string>(value_);
    }
    throw std::logic_error("Value is not a string");
}

const Array& Node::AsArray() const {
    if (IsArray()) {
        return std::get<Array>(value_);
    }
    throw std::logic_error("Value is not an array");
}

Array& Node::AsArray() {
    if (IsArray()) {
        return std::get<Array>(value_);
    }
    throw std::logic_error("Value is not an array");
}

const Dict& Node::AsMap() const {
    if (IsMap()) {
        return std::get<Dict>(value_);
    }
    throw std::logic_error("Value is not an map");
}

Dict& Node::AsMap() {
    if (IsMap()) {
        return std::get<Dict>(value_);
    }
    throw std::logic_error("Value is not a map");
}

//---------- Document ---------------

Document::Document(Node root)
    : root_(move(root)) {
}

const Node& Document::GetRoot() const {
    return root_;
}

Document Load(istream& input) {
    return Document{LoadNode(input)};
}

void PrintIndent(ostream& out, int indent) {
    for (int i = 0; i < indent; ++i) {
        out << "  ";
    }
}

void Print(const Node& node, ostream& output, int indent) {
    if (node.IsNull()) {
        output << "null";
        return;
    }

    if (node.IsBool()) {
        output << (node.AsBool() ? "true" : "false");
        return;
    }

    if (node.IsString()) {
        output << '"';

        const std::string& s = std::get<std::string>(node.GetValue());
        for (char ch : s) {
            switch (ch) {
            case '"':  output << "\\\""; break;
            case '\\': output << "\\\\"; break;
            case '\n': output << "\\n";  break;
            case '\r': output << "\\r";  break;
            case '\t': output << "\\t";  break;
            case '\b': output << "\\b";  break;  // backspace
            case '\f': output << "\\f";  break;  // form feed
            default:
                output << ch;
                break;
            }
        }

        output << '"';
    }

    if (node.IsDouble()) {
        output << node.AsDouble();
        return;
    }

    if (node.IsArray()) {
        const Array& array = node.AsArray();
        output << "[\n";
        PrintIndent(output, indent + 1);

        bool first = true;
        for (const auto& item : array) {
            if (!first) {
                output << ",\n";
                PrintIndent(output, indent + 1);
            }
            Print(item, output, indent + 1);
            first = false;
        }

        output << "\n";
        PrintIndent(output, indent);
        output << "]";
        return;
    }

    if (node.IsMap()) {
        const Dict& dict = node.AsMap();
        output << "{\n";
        PrintIndent(output, indent + 1);

        bool first = true;
        for (const auto& [key, value] : dict) {
            if (!first) {
                output << ",\n";
                PrintIndent(output, indent + 1);
            }
            output << '"' << key << "\": ";
            Print(value, output, indent + 1);
            first = false;
        }

        output << "\n";
        PrintIndent(output, indent);
        output << "}";
    }
}

void Print(const Document& doc, ostream& output) {
    Print(doc.GetRoot(), output, 0);
}

bool operator==(const Node& lhs, const Node& rhs) {
        return lhs.GetValue() == rhs.GetValue();
}

bool operator!=(const Node& lhs, const Node& rhs) {
    return !(lhs == rhs);
}

bool operator==(const Document& lhs, const Document& rhs) {
    return lhs.GetRoot() == rhs.GetRoot();
}

bool operator!=(const Document& lhs, const Document& rhs){
    return !(lhs == rhs);
}

}  // namespace json
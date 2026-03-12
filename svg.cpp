#include "svg.h"

namespace svg {

using namespace std::literals;

// ---------- Color out ------------------

struct ColorOut {
    std::ostream& out;

    void operator()(std::monostate) const {
        out << "none"sv;
    }
    void operator()(const std::string& color) const {
        out << color;
    }
    void operator()(const Rgb& color) const {
        out << "rgb("sv
            << static_cast<int>(color.red) << ","sv
            << static_cast<int>(color.green) << ","sv
            << static_cast<int>(color.blue) << ")"sv;
    }
    void operator()(const Rgba& color) const {
        out << "rgba("sv
            << static_cast<int>(color.red) << ","sv
            << static_cast<int>(color.green) << ","sv
            << static_cast<int>(color.blue) << ","sv
            << color.opacity << ")"sv;
    }
};

std::ostream& operator<<(std::ostream& out, const Color& color) {
    std::visit(ColorOut{ out }, color);
    return out;
}

// ---------- ENUM out ------------------

std::ostream& operator<<(std::ostream& out, StrokeLineCap cap) {
    switch (cap) {
    case StrokeLineCap::BUTT:
        out << "butt";
        break;
    case StrokeLineCap::ROUND:
        out << "round";
        break;
    case StrokeLineCap::SQUARE:
        out << "square";
        break;
    }
    return out;
}

std::ostream& operator<<(std::ostream& out, StrokeLineJoin join) {
    switch (join) {
    case StrokeLineJoin::ARCS:
        out << "arcs";
        break;
    case StrokeLineJoin::BEVEL:
        out << "bevel";
        break;
    case StrokeLineJoin::MITER:
        out << "miter";
        break;
    case StrokeLineJoin::MITER_CLIP:
        out << "miter-clip";
        break;
    case StrokeLineJoin::ROUND:
        out << "round";
        break;
    }
    return out;
}

// ---------- Object ------------------

void Object::Render(const RenderContext& context) const {
    context.RenderIndent();

    // Делегируем вывод тега своим подклассам
    RenderObject(context);

    context.out << std::endl;
}

// ---------- Circle ------------------

Circle& Circle::SetCenter(Point center)  {
    center_ = center;
    return *this;
}

Circle& Circle::SetRadius(double radius)  {
    radius_ = radius;
    return *this;
}

void Circle::RenderObject(const RenderContext& context) const {
    auto& out = context.out;
    out << "<circle cx=\""sv << center_.x << "\" cy=\""sv << center_.y << "\" "sv;
    out << "r=\""sv << radius_ << "\""sv;
    RenderAttrs(out);
    out << "/>"sv;
}

// ---------- Polyline ------------------

Polyline& Polyline::AddPoint(Point point) {
    points_.push_back(point);
    return *this;
}

void Polyline::RenderObject(const RenderContext& context) const {
    auto& out = context.out;
    out << "<polyline points=\""sv;
    for (size_t i = 0; i < points_.size(); ++i) {
        if (i > 0) {
            out << " "sv;
        }
        out << points_[i].x << ","sv << points_[i].y;
    }
    out << "\"";
    RenderAttrs(out);
    out << "/>"sv;
}

// ---------- Text ------------------

std::string ScreeningText(const std::string& str) {
    std::string result;
    result.reserve(str.size() * 2);
    for (char c : str) {
        switch (c) {
            case '<':  result += "&lt;";   break;
            case '>':  result += "&gt;";   break;
            case '&':  result += "&amp;";  break;
            case '"':  result += "&quot;"; break;
            case '\'': result += "&apos;"; break;
            default:   result += c;
        }
    }
    return result;
}

Text& Text::SetPosition(Point pos) {
    position_ = pos;
    return *this;
}

Text& Text::SetOffset(Point offset) {
    offset_ = offset;
    return *this;
}

Text& Text::SetFontSize(uint32_t size) {
    font_size_ = size;
    return *this;
}

Text& Text::SetFontFamily(std::string font_family) {
    font_family_ = std::move(font_family);
    return *this;
}

Text& Text::SetFontWeight(std::string font_weight) {
    font_weight_ = std::move(font_weight);
    return *this;
}

Text& Text::SetData(std::string data) {
    data_ = std::move(data);
    return *this;
}

void Text::RenderObject(const RenderContext& context) const {
    auto& out = context.out;
    out << "<text";
    RenderAttrs(out);
    out << " x=\"" << position_.x << "\" y=\"" << position_.y
        << "\" dx=\"" << offset_.x << "\" dy=\"" << offset_.y
        << "\" font-size=\"" << font_size_ << "\"";
    if (!font_family_.empty()) {
        out << " font-family=\"" << font_family_ << "\"";
    }
    if (!font_weight_.empty()) {
        out << " font-weight=\"" << font_weight_ << "\"";
    }
    out << ">" << ScreeningText(data_) << "</text>";
}


// ---------- Document ------------------

void Document::AddPtr(std::unique_ptr<Object>&& obj) {
   objects_.push_back(std::move(obj));
}


void Document::Render(std::ostream& out) const {
    RenderContext renderer(out, 2, 2);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n"
        << "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\">\n";
    for (const auto& object : objects_) {
        if (object) {
            object->Render(renderer);
        }
    }
    out << "</svg>";
}

}  // namespace svg
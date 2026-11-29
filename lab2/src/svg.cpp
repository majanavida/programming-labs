#include "svg.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace {
std::string number(double value) {
    if (!std::isfinite(value)) {
        throw "Координаты и параметры геометрии должны быть конечными числами.";
    }

    std::ostringstream output;
    output.precision(15);
    output << value;
    return output.str();
}

std::string pointText(Point point) {
    return number(point.x) + ' ' + number(point.y);
}

std::string attribute(const std::string& name, const std::string& value) {
    std::string result = ' ' + name + "=\"";
    for (char letter : value) {
        switch (letter) {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            default: result += letter;
        }
    }
    return result + '"';
}

std::string attribute(const std::string& name, double value) {
    return attribute(name, number(value));
}

std::string pointAttributes(const std::string& x, const std::string& y, Point point) {
    return attribute(x, point.x) + attribute(y, point.y);
}

std::string gradient(const std::string& tag, const std::string& attributes,
                     const std::vector<GradientStop>& stops) {
    std::string result = "    <" + tag + attributes + ">\n";
    double previousOffset = 0;
    for (const GradientStop& stop : stops) {
        if (!std::isfinite(stop.offset) || stop.offset < previousOffset || stop.offset > 1 ||
            !std::isfinite(stop.opacity) || stop.opacity < 0 || stop.opacity > 1 ||
            !isColor(stop.color) || stop.color == "none") {
            throw "Некорректная остановка градиента.";
        }
        result += "      <stop" + attribute("offset", stop.offset) +
                  attribute("stop-color", stop.color) + attribute("stop-opacity", stop.opacity) + "/>\n";
        previousOffset = stop.offset;
    }
    return result + "    </" + tag + ">\n";
}

bool isRgb(const std::string& color) {
    if (color.compare(0, 4, "rgb(") != 0 || color.back() != ')') {
        return false;
    }

    std::istringstream input(color.substr(4, color.size() - 5));
    bool firstIsPercent = false;
    for (int channel = 0; channel < 3; ++channel) {
        double value;
        if (!(input >> value) || !std::isfinite(value) || value < 0) {
            return false;
        }
        bool percent = input.peek() == '%';
        if (percent) {
            input.get();
        }
        if (channel == 0) {
            firstIsPercent = percent;
        }
        if (percent != firstIsPercent || value > (percent ? 100 : 255)) {
            return false;
        }
        if (channel < 2) {
            char comma;
            if (!(input >> comma) || comma != ',') {
                return false;
            }
        }
    }
    input >> std::ws;
    return input.eof();
}
}

std::string translate(Point shift) {
    return "translate(" + pointText(shift) + ')';
}

std::string rotate(double angle, Point center) {
    return "rotate(" + number(angle) + ' ' + pointText(center) + ')';
}

std::string scale(double x, double y) {
    return "scale(" + pointText({x, y}) + ')';
}

std::optional<std::string> matrix(double a, double b, double c, double d,
                                  double e, double f) {
    for (double value : {a, b, c, d, e, f}) {
        if (!std::isfinite(value)) {
            return std::nullopt;
        }
    }

    // нормируем столбцы, чтобы произведения не переполнялись
    double first = std::max(std::abs(a), std::abs(b));
    double second = std::max(std::abs(c), std::abs(d));
    if (first == 0 || second == 0 ||
        (a / first) * (d / second) == (b / first) * (c / second)) {
        return std::nullopt;
    }

    return "matrix(" + pointText({a, b}) + ' ' + pointText({c, d}) + ' ' + pointText({e, f}) + ')';
}

bool isColor(std::string color) {
    if (color.empty()) {
        return false;
    }
    for (char& letter : color) {
        if (letter >= 'A' && letter <= 'Z') {
            letter += 'a' - 'A';
        }
    }
    if (color.front() == '#') {
        return (color.size() == 4 || color.size() == 7) &&
               color.find_first_not_of("0123456789abcdef", 1) == std::string::npos;
    }
    if (color.compare(0, 4, "rgb(") == 0) {
        return isRgb(color);
    }

    const std::string names =
        " aliceblue antiquewhite aqua aquamarine azure beige bisque black blanchedalmond blue"
        " blueviolet brown burlywood cadetblue chartreuse chocolate coral cornflowerblue cornsilk"
        " crimson cyan darkblue darkcyan darkgoldenrod darkgray darkgreen darkgrey darkkhaki"
        " darkmagenta darkolivegreen darkorange darkorchid darkred darksalmon darkseagreen"
        " darkslateblue darkslategray darkslategrey darkturquoise darkviolet deeppink deepskyblue"
        " dimgray dimgrey dodgerblue firebrick floralwhite forestgreen fuchsia gainsboro ghostwhite"
        " gold goldenrod gray green greenyellow grey honeydew hotpink indianred indigo ivory khaki"
        " lavender lavenderblush lawngreen lemonchiffon lightblue lightcoral lightcyan"
        " lightgoldenrodyellow lightgray lightgreen lightgrey lightpink lightsalmon lightseagreen"
        " lightskyblue lightslategray lightslategrey lightsteelblue lightyellow lime limegreen"
        " linen magenta maroon mediumaquamarine mediumblue mediumorchid mediumpurple mediumseagreen"
        " mediumslateblue mediumspringgreen mediumturquoise mediumvioletred midnightblue mintcream"
        " mistyrose moccasin navajowhite navy none oldlace olive olivedrab orange orangered orchid"
        " palegoldenrod palegreen paleturquoise palevioletred papayawhippuff peachpuff peru pink"
        " plum powderblue purple rebeccapurple red rosybrown royalblue saddlebrown salmon sandybrown"
        " seagreen seashell sienna silver skyblue slateblue slategray slategrey snow springgreen"
        " steelblue tan teal thistle tomato transparent turquoise violet wheat white whitesmoke"
        " yellow yellowgreen ";
    return color.find_first_not_of("abcdefghijklmnopqrstuvwxyz") == std::string::npos &&
           names.find(' ' + color + ' ') != std::string::npos;
}

std::string SVGElement::attributes() const {
    std::string result;
    if (!id.empty()) {
        result += attribute("id", id);
    }
    if (!className.empty()) {
        result += attribute("class", className);
    }
    if (!fill.empty()) {
        result += attribute("fill", fill);
    }
    if (!stroke.empty()) {
        result += attribute("stroke", stroke);
    }
    if (strokeWidth) {
        result += attribute("stroke-width", *strokeWidth);
    }
    if (opacity) {
        result += attribute("opacity", *opacity);
    }
    if (!transform.empty()) {
        result += attribute("transform", transform);
    }
    return result;
}

Rect::Rect(Point position, double width, double height, double rx, double ry)
    : position(position), width(width), height(height), rx(rx), ry(ry) {}

std::string Rect::render(size_t indent) const {
    std::string result = std::string(indent, ' ') + "<rect" + pointAttributes("x", "y", position) +
                         attribute("width", width) + attribute("height", height);
    if (rx != 0 || ry != 0) {
        result += attribute("rx", rx) + attribute("ry", ry);
    }
    return result + attributes() + "/>\n";
}

std::unique_ptr<SVGElement> Rect::clone() const {
    return std::make_unique<Rect>(*this);
}

Circle::Circle(Point center, double radius) : center(center), radius(radius) {}

std::string Circle::render(size_t indent) const {
    return std::string(indent, ' ') + "<circle" + pointAttributes("cx", "cy", center) +
           attribute("r", radius) + attributes() + "/>\n";
}

std::unique_ptr<SVGElement> Circle::clone() const {
    return std::make_unique<Circle>(*this);
}

Line::Line(Point start, Point end) : start(start), end(end) {}

std::string Line::render(size_t indent) const {
    return std::string(indent, ' ') + "<line" + pointAttributes("x1", "y1", start) +
           pointAttributes("x2", "y2", end) + attributes() + "/>\n";
}

std::unique_ptr<SVGElement> Line::clone() const {
    return std::make_unique<Line>(*this);
}

Polyline::Polyline(std::vector<Point> points) : points(std::move(points)) {}

std::string Polyline::render(size_t indent) const {
    std::string pointList;
    for (Point point : points) {
        if (!pointList.empty()) {
            pointList += ' ';
        }
        pointList += number(point.x) + ',' + number(point.y);
    }
    return std::string(indent, ' ') + "<polyline" + attribute("points", pointList) +
           attributes() + "/>\n";
}

std::unique_ptr<SVGElement> Polyline::clone() const {
    return std::make_unique<Polyline>(*this);
}

void Path::addCommand(const std::string& command) {
    if (commands.empty() && command.front() != 'M') {
        throw "Контур должен начинаться с команды M.";
    }
    if (!commands.empty()) {
        commands += ' ';
    }
    commands += command;
}

Path& Path::moveTo(Point point) {
    addCommand("M " + pointText(point));
    return *this;
}

Path& Path::lineTo(Point point) {
    addCommand("L " + pointText(point));
    return *this;
}

Path& Path::cubicTo(Point control1, Point control2, Point end) {
    addCommand("C " + pointText(control1) + ' ' + pointText(control2) + ' ' + pointText(end));
    return *this;
}

Path& Path::quadTo(Point control, Point end) {
    addCommand("Q " + pointText(control) + ' ' + pointText(end));
    return *this;
}

Path& Path::closePath() {
    addCommand("Z");
    return *this;
}

std::string Path::render(size_t indent) const {
    std::string result = std::string(indent, ' ') + "<path" + attribute("d", commands) + attributes();
    if (!dashArray.empty()) {
        result += attribute("stroke-dasharray", dashArray);
    }
    if (!lineCap.empty()) {
        result += attribute("stroke-linecap", lineCap);
    }
    if (!lineJoin.empty()) {
        result += attribute("stroke-linejoin", lineJoin);
    }
    return result + "/>\n";
}

std::unique_ptr<SVGElement> Path::clone() const {
    return std::make_unique<Path>(*this);
}

Group::Group(const Group& other) : SVGElement(other) {
    for (const auto& child : other.children) {
        add(child->clone());
    }
}

void Group::add(std::unique_ptr<SVGElement> element) {
    children.push_back(std::move(element));
}

std::string Group::render(size_t indent) const {
    std::string padding(indent, ' ');
    std::string result = padding + "<g" + attributes() + ">\n";
    for (const auto& child : children) {
        result += child->render(indent + 2);
    }
    return result + padding + "</g>\n";
}

std::unique_ptr<SVGElement> Group::clone() const {
    return std::make_unique<Group>(*this);
}

Use::Use(std::string targetId, Point position) : targetId(std::move(targetId)), position(position) {}

std::string Use::render(size_t indent) const {
    return std::string(indent, ' ') + "<use" + attribute("href", '#' + targetId) +
           pointAttributes("x", "y", position) + attributes() + "/>\n";
}

std::unique_ptr<SVGElement> Use::clone() const {
    return std::make_unique<Use>(*this);
}

std::string SVGDocument::render() const {
    std::string result = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    result += "<svg xmlns=\"http://www.w3.org/2000/svg\"" + attribute("width", width) +
              attribute("height", height) + attribute("viewBox", pointText(viewOrigin) + ' ' +
              pointText({viewWidth, viewHeight})) + ">\n";
    result += "  <defs>\n";
    for (const std::string& definition : definitions) {
        result += definition;
    }
    result += "  </defs>\n";
    for (const auto& element : elements) {
        result += element->render(2);
    }
    return result + "</svg>\n";
}

bool SVGDocument::save(const std::string& fileName) const {
    std::ofstream output(fileName, std::ios::binary);
    if (!output) {
        return false;
    }
    output << render();
    output.close();
    return static_cast<bool>(output);
}

void SVGDocumentBuilder::setSize(double width, double height) {
    document.width = width;
    document.height = height;
}

void SVGDocumentBuilder::setViewBox(Point origin, double width, double height) {
    document.viewOrigin = origin;
    document.viewWidth = width;
    document.viewHeight = height;
}

void SVGDocumentBuilder::addDefinition(const SVGElement& element) {
    document.definitions.push_back(element.render(4));
}

void SVGDocumentBuilder::addLinearGradient(const std::string& id, Point start, Point end,
                                           const std::vector<GradientStop>& stops) {
    document.definitions.push_back(gradient("linearGradient", attribute("id", id) +
        pointAttributes("x1", "y1", start) + pointAttributes("x2", "y2", end), stops));
}

void SVGDocumentBuilder::addRadialGradient(const std::string& id, Point center, Point focus,
                                           double radius, const std::vector<GradientStop>& stops) {
    document.definitions.push_back(gradient("radialGradient", attribute("id", id) +
        pointAttributes("cx", "cy", center) + pointAttributes("fx", "fy", focus) +
        attribute("r", radius), stops));
}

void SVGDocumentBuilder::add(std::unique_ptr<SVGElement> element) {
    document.elements.push_back(std::move(element));
}

SVGDocument SVGDocumentBuilder::build() {
    SVGDocument result = std::move(document);
    document = SVGDocument();
    return result;
}

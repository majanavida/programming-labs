#ifndef SVG_HPP
#define SVG_HPP

#include <memory>
#include <optional>
#include <string>
#include <vector>

struct Point {
    double x;
    double y;
};

std::string translate(Point shift);
std::string rotate(double angle, Point center = {0, 0});
std::string scale(double x, double y);
std::optional<std::string> matrix(double a, double b, double c, double d,
                                  double e, double f);
bool isColor(std::string color);

class SVGElement {
public:
    std::string id;
    std::string className;
    std::string fill;
    std::string stroke;
    std::optional<double> strokeWidth;
    std::optional<double> opacity;
    std::string transform;

    virtual ~SVGElement() = default;
    virtual std::string render(size_t indent = 0) const = 0;
    virtual std::unique_ptr<SVGElement> clone() const = 0;

protected:
    std::string attributes() const;
};

class Rect : public SVGElement {
public:
    Rect(Point position, double width, double height, double rx = 0, double ry = 0);

    std::string render(size_t indent = 0) const override;
    std::unique_ptr<SVGElement> clone() const override;

private:
    Point position;
    double width;
    double height;
    double rx;
    double ry;
};

class Circle : public SVGElement {
public:
    Circle(Point center, double radius);

    std::string render(size_t indent = 0) const override;
    std::unique_ptr<SVGElement> clone() const override;

private:
    Point center;
    double radius;
};

class Line : public SVGElement {
public:
    Line(Point start, Point end);

    std::string render(size_t indent = 0) const override;
    std::unique_ptr<SVGElement> clone() const override;

private:
    Point start;
    Point end;
};

class Polyline : public SVGElement {
public:
    explicit Polyline(std::vector<Point> points);

    std::string render(size_t indent = 0) const override;
    std::unique_ptr<SVGElement> clone() const override;

private:
    std::vector<Point> points;
};

class Path : public SVGElement {
public:
    std::string dashArray;
    std::string lineCap;
    std::string lineJoin;

    Path& moveTo(Point point);
    Path& lineTo(Point point);
    Path& cubicTo(Point control1, Point control2, Point end);
    Path& quadTo(Point control, Point end);
    Path& closePath();

    std::string render(size_t indent = 0) const override;
    std::unique_ptr<SVGElement> clone() const override;

private:
    std::string commands;
    void addCommand(const std::string& command);
};

class Group : public SVGElement {
public:
    Group() = default;
    Group(const Group& other);
    void add(std::unique_ptr<SVGElement> element);

    std::string render(size_t indent = 0) const override;
    std::unique_ptr<SVGElement> clone() const override;

private:
    std::vector<std::unique_ptr<SVGElement>> children;
};

class Use : public SVGElement {
public:
    Use(std::string targetId, Point position);

    std::string render(size_t indent = 0) const override;
    std::unique_ptr<SVGElement> clone() const override;

private:
    std::string targetId;
    Point position;
};

struct GradientStop {
    double offset;
    std::string color;
    double opacity = 1;
};

class SVGDocumentBuilder;

class SVGDocument {
public:
    std::string render() const;
    bool save(const std::string& fileName) const;

private:
    friend class SVGDocumentBuilder;

    SVGDocument() = default;

    double width = 800;
    double height = 600;
    Point viewOrigin{0, 0};
    double viewWidth = 800;
    double viewHeight = 600;
    std::vector<std::string> definitions;
    std::vector<std::unique_ptr<SVGElement>> elements;
};

class SVGDocumentBuilder {
public:
    void setSize(double width, double height);
    void setViewBox(Point origin, double width, double height);
    void addDefinition(const SVGElement& element);
    void addLinearGradient(const std::string& id, Point start, Point end,
                           const std::vector<GradientStop>& stops);
    void addRadialGradient(const std::string& id, Point center, Point focus, double radius,
                           const std::vector<GradientStop>& stops);
    void add(std::unique_ptr<SVGElement> element);
    SVGDocument build();

private:
    SVGDocument document;
};

#endif

#include "NamcoWorksApi/Types/Color.h"
#include "NamcoWorksApi/Math/Vector4.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <cmath>

namespace NamcoWorksApi { namespace Types {

// The named colours, as the library's static initializer makes them
Color Color::WHITE(255, 255, 255);
Color Color::BLACK(0, 0, 0);
Color Color::RED(255, 0, 0);
Color Color::GREEN(0, 255, 0);
Color Color::BLUE(0, 0, 255);
Color Color::YELLOW(255, 255, 0);
Color Color::CYAN(0, 255, 255);
Color Color::CYAN_TRANSPARENT(0, 255, 255, 50);
Color Color::MAGENTA(255, 0, 255);
Color Color::GRAY(128, 128, 128);
Color Color::TRANSPARENCY(0, 0, 0, 0);
Color Color::DARK_SLATE_GRAY(49, 79, 79, 255);
Color Color::DIM_GRAY(105, 105, 105, 255);
Color Color::SLATE_GRAY(112, 138, 144, 255);
Color Color::BROWN(92, 64, 51);
Color Color::ORANGE(255, 127, 0);
Color Color::BURLYWOOD(222, 184, 135);
Color Color::METALLIC_COPPER(-0x478ccd);
Color Color::METALLIC_COOL_COPPER(-0x2678e7);
Color Color::METALLIC_GREEN_COPPER(-0x7a9c9d);
Color Color::METALLIC_BRASS(-0x4a59be);
Color Color::METALLIC_BRONZE(-0x7387ad);
Color Color::METALLIC_BRIGHT_GOLD(-0x2626e7);
Color Color::METALLIC_OLD_GOLD(-0x304ac5);
Color Color::METALLIC_GOLD(-0x3280ce);
Color Color::METALLIC_SILVER(-0x191706);
Color Color::METALLIC_LIGHT_STEEL_BLUE(-0xababac);
Color Color::METALLIC_STEEL_BLUE(-0xdc9472);

// 0x2bf454: 0 to 255 as they are; below 0 gives 0, above 255 gives 255
unsigned char CLAMP255(int value)
{
    if ((value & ~0xff) == 0)
        return (unsigned char)value;
    return (unsigned char)((-value) >> 31);
}

// 0x2d6fac: opaque white
Color::Color() : r(255), g(255), b(255), a(255)
{
}

// 0x2d707c
Color::Color(const Color &other) : r(other.r), g(other.g), b(other.b), a(other.a)
{
}

// 0x2d7088
Color::Color(int argb)
{
    a = (unsigned char)((unsigned int)argb >> 24);
    b = (unsigned char)argb;
    r = (unsigned char)((unsigned int)argb >> 16);
    g = (unsigned char)((unsigned int)argb >> 8);
}

// 0x2d6fe8: opaque
Color::Color(const unsigned char &red, const unsigned char &green, const unsigned char &blue) : r(red), g(green), b(blue), a(255)
{
}

// 0x2d6fc4
Color::Color(const unsigned char &red, const unsigned char &green, const unsigned char &blue, const unsigned char &alpha)
    : r(red), g(green), b(blue), a(alpha)
{
}

// 0x2d7058
Color::Color(const unsigned char *bytes) : r(bytes[0]), g(bytes[1]), b(bytes[2]), a(bytes[3])
{
}

// 0x2d6f3c
void Color::Clamp(int &red, int &green, int &blue, int &alpha) const
{
    red = CLAMP255(red);
    green = CLAMP255(green);
    blue = CLAMP255(blue);
    alpha = CLAMP255(alpha);
}

// 0x2d70a8: each 0 to 1, times 255 and cut to a whole number
void Color::FromFloat(const float &red, const float &green, const float &blue, const float &alpha)
{
    int ir = (int)(red * 255.0f);
    int ia = (int)(alpha * 255.0f);
    int ig = (int)(green * 255.0f);
    int ib = (int)(blue * 255.0f);
    Clamp(ir, ig, ib, ia);
    r = (unsigned char)ir;
    g = (unsigned char)ig;
    b = (unsigned char)ib;
    a = (unsigned char)ia;
}

// 0x2d713c: opaque
void Color::FromFloat(const float &red, const float &green, const float &blue)
{
    float alpha = 1.0f;
    FromFloat(red, green, blue, alpha);
}

// 0x2d7160
void Color::ToFloat(float &red, float &green, float &blue, float &alpha)
{
    red = (float)r / 255.0f;
    green = (float)g / 255.0f;
    blue = (float)b / 255.0f;
    alpha = (float)a / 255.0f;
}

// 0x2d71ac
void Color::SetARGB(int argb)
{
    a = (unsigned char)((unsigned int)argb >> 24);
    b = (unsigned char)argb;
    r = (unsigned char)((unsigned int)argb >> 16);
    g = (unsigned char)((unsigned int)argb >> 8);
}

// 0x2d71cc
unsigned int Color::GetARGB() const
{
    return (unsigned int)r << 16 | (unsigned int)a << 24 | (unsigned int)b | (unsigned int)g << 8;
}

// 0x2d71f0
Color &Color::operator=(const Color &other)
{
    r = other.r;
    g = other.g;
    b = other.b;
    a = other.a;
    return *this;
}

// 0x2d7358: each channel added, at most 255
Color Color::operator+(const Color &other) const
{
    int ir = other.r + r, ig = other.g + g, ib = other.b + b, ia = other.a + a;
    Clamp(ir, ig, ib, ia);
    unsigned char cr = (unsigned char)ir, cg = (unsigned char)ig, cb = (unsigned char)ib, ca = (unsigned char)ia;
    return Color(cr, cg, cb, ca);
}

// 0x2d7638
Color &Color::operator+=(const Color &other)
{
    int ir = other.r + r, ig = other.g + g, ib = other.b + b, ia = other.a + a;
    Clamp(ir, ig, ib, ia);
    r = (unsigned char)ir;
    g = (unsigned char)ig;
    b = (unsigned char)ib;
    a = (unsigned char)ia;
    return *this;
}

// 0x2d7400: each channel multiplied, as fractions of 255 (rounded down)
Color Color::operator*(const Color &other) const
{
    unsigned char cg = (unsigned char)(((unsigned int)other.g * g) / 255);
    unsigned char cb = (unsigned char)(((unsigned int)other.b * b) / 255);
    unsigned char ca = (unsigned char)(((unsigned int)other.a * a) / 255);
    unsigned char cr = (unsigned char)(((unsigned int)other.r * r) / 255);
    return Color(cr, cg, cb, ca);
}

// 0x2d7490: the colour channels scaled, the alpha kept
Color Color::operator*(float factor) const
{
    int ir = (int)((float)r * factor);
    int ig = (int)((float)g * factor);
    int ib = (int)((float)b * factor);
    int ia = a;
    Clamp(ir, ig, ib, ia);
    unsigned char cr = (unsigned char)ir, cg = (unsigned char)ig, cb = (unsigned char)ib, ca = (unsigned char)ia;
    return Color(cr, cg, cb, ca);
}

// 0x2d753c
Color::operator unsigned char *()
{
    return &r;
}

// 0x2d7540
bool Color::operator==(const Color &other) const
{
    return r == other.r && g == other.g && b == other.b && a == other.a;
}

// 0x2d7554
bool Color::operator!=(const Color &other) const
{
    return !(*this == other);
}

// 0x2d76c8: all four channels 255
bool Color::IsWhite()
{
    return r == 255 && g == 255 && b == 255 && a == 255;
}

// 0x2d773c: from + (to - from) * amount per channel, cut to a whole number (no clamping)
Color Color::Interpolate(const Color &from, const Color &to, const float &amount)
{
    float t = amount;
    unsigned char cg = (unsigned char)((int)((float)((int)to.g - (int)from.g) * t) + from.g);
    unsigned char cb = (unsigned char)((int)((float)((int)to.b - (int)from.b) * t) + from.b);
    unsigned char ca = (unsigned char)((int)((float)((int)to.a - (int)from.a) * t) + from.a);
    unsigned char cr = (unsigned char)((int)((float)((int)to.r - (int)from.r) * t) + from.r);
    return Color(cr, cg, cb, ca);
}

// 0x2d77f8: hue, saturation and brightness, each 0 to 1. The largest and smallest channel are found with the game's
// comparisons, which do not always find them (blue is only taken when green is not above it).
void Color::ToHSB(float &hue, float &saturation, float &brightness)
{
    float fr, fg, fb, fa;
    ToFloat(fr, fg, fb, fa);
    float maximum = fr;
    if (fr <= fg)
        maximum = fg;
    if (fg <= fb && maximum <= fb)
        maximum = fb;
    float minimum = fr;
    if (fg <= fr)
        minimum = fg;
    if (fb <= fg && fb <= minimum)
        minimum = fb;
    brightness = maximum;
    if (maximum == 0.0f) {
        saturation = 0.0f;
        hue = 0.0f;
        return;
    }
    float range = maximum - minimum;
    saturation = range / maximum;
    float h;
    if (fr == maximum)
        h = (fg - fb) / range;
    else if (fg == maximum)
        h = (fb - fr) / range + 2.0f;
    else
        h = (fr - fg) / range + 4.0f;
    hue = h;
    h = hue / 6.0f;
    if (h < 0.0f)
        h = h + 1.0f;
    hue = h;
    h = 0.0f;
    if (saturation != 0.0f)
        h = hue;
    hue = h;
}

// 0x2d7964: opaque; a sector outside 0 to 4 (5, or a hue outside 0 to 1) takes the last case
void Color::FromHSB(const float &hue, const float &saturation, const float &brightness)
{
    float s = saturation;
    if (s == 0.0f) {
        FromFloat(brightness, brightness, brightness);
        return;
    }
    float sector = hue * 6.0f;
    int i = (int)std::floor(sector);
    float f = sector - (float)i;
    float v = brightness;
    float p = v * (1.0f - s);
    float q = v * std::fma(-s, f, 1.0f);            // fused, as the game's fmsub
    float t = v * std::fma(-s, 1.0f - f, 1.0f);
    float red = v, green = p, blue = q;
    switch (i) {
    case 0: green = t; blue = p; break;
    case 1: red = q; green = v; blue = p; break;
    case 2: red = p; green = v; blue = t; break;
    case 3: red = p; green = q; blue = v; break;
    case 4: red = t; blue = v; break;
    }
    FromFloat(red, green, blue);
}

// 0x2d792c: the brightness times 255
int Color::Intensity()
{
    float hue, saturation, brightness;
    ToHSB(hue, saturation, brightness);
    return (int)(unsigned int)(brightness * 255.0f);
}

// 0x2d7a58: the alpha is kept
void Color::Saturate(const float &factor)
{
    unsigned char alpha = a;
    float hue, saturation, brightness;
    ToHSB(hue, saturation, brightness);
    saturation = saturation * factor;
    FromHSB(hue, saturation, brightness);
    a = alpha;
}

// 0x2d7ad4: the alpha is kept
void Color::Brighten(const float &factor)
{
    unsigned char alpha = a;
    float hue, saturation, brightness;
    ToHSB(hue, saturation, brightness);
    brightness = brightness * factor;
    FromHSB(hue, saturation, brightness);
    a = alpha;
}

// 0x2d7c10
Color Color::GetWithAlpha(float alpha) const
{
    Color color(*this);
    color.a = (unsigned char)(unsigned int)(alpha * 255.0f);
    return color;
}

// 0x2d7b50: each component over 255
Math::Vector4 Color::ToVec4() const
{
    Math::Vector4 v((float)r, (float)g, (float)b, (float)a);
    v *= 0.003921569f;
    return v;
}

// 0x2d7ba8: a random hue at full saturation and brightness
Color Color::RandomHue()
{
    Color color;
    float hue = (float)(Math::Rand::Gen(100.0f) / 100.0);
    float saturation = 1.0f;
    float brightness = 1.0f;
    color.FromHSB(hue, saturation, brightness);
    return color;
}

} }

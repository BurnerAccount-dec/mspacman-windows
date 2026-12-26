// NamcoWorksApi::Types::Color: four bytes, red, green, blue and alpha
#pragma once

namespace NamcoWorksApi { namespace Math { class Vector4; } }

namespace NamcoWorksApi { namespace Types {

unsigned char CLAMP255(int value);

class Color
{
public:
    unsigned char r, g, b, a;

    static Color WHITE, BLACK, RED, GREEN, BLUE, YELLOW, CYAN, CYAN_TRANSPARENT, MAGENTA, GRAY, TRANSPARENCY,
        DARK_SLATE_GRAY, DIM_GRAY, SLATE_GRAY, BROWN, ORANGE, BURLYWOOD, METALLIC_COPPER, METALLIC_COOL_COPPER,
        METALLIC_GREEN_COPPER, METALLIC_BRASS, METALLIC_BRONZE, METALLIC_BRIGHT_GOLD, METALLIC_OLD_GOLD, METALLIC_GOLD,
        METALLIC_SILVER, METALLIC_LIGHT_STEEL_BLUE, METALLIC_STEEL_BLUE;

    Color();
    Color(const Color &other);
    Color(int argb);
    Color(const unsigned char &red, const unsigned char &green, const unsigned char &blue);
    Color(const unsigned char &red, const unsigned char &green, const unsigned char &blue, const unsigned char &alpha);
    Color(const unsigned char *bytes);

    void Clamp(int &red, int &green, int &blue, int &alpha) const;
    void FromFloat(const float &red, const float &green, const float &blue);
    void FromFloat(const float &red, const float &green, const float &blue, const float &alpha);
    void ToFloat(float &red, float &green, float &blue, float &alpha);
    void SetARGB(int argb);
    unsigned int GetARGB() const;
    Color &operator=(const Color &other);
    Color operator+(const Color &other) const;
    Color &operator+=(const Color &other);
    Color operator*(const Color &other) const;
    Color operator*(float factor) const;
    operator unsigned char *();
    bool operator==(const Color &other) const;
    bool operator!=(const Color &other) const;
    bool IsWhite();
    static Color Interpolate(const Color &from, const Color &to, const float &amount);
    void ToHSB(float &hue, float &saturation, float &brightness);
    void FromHSB(const float &hue, const float &saturation, const float &brightness);
    Math::Vector4 ToVec4() const;
    static Color RandomHue();
    int Intensity();
    void Saturate(const float &factor);
    void Brighten(const float &factor);
    Color GetWithAlpha(float alpha) const;
};

} }

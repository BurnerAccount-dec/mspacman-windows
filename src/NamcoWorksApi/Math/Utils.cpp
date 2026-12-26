#include "NamcoWorksApi/Math/Utils.h"
#include <cmath>
#include <cstdint>

namespace NamcoWorksApi { namespace Math {

// 0x2c0ec0: one over one over the square root, as the game computes it
float Utils::Sqrt(float value)
{
    float root = sqrtf(value);
    return 1.0f / (1.0f / root);
}

// 0x2d1224
bool Utils::CheckEquals(float a, float b)
{
    return std::fabs(a - b) < 1e-05f;
}

// 0x2d1200: rounded half away from zero
int Utils::ClosestInteger(const float &value)
{
    float v = value;
    if (v < 0.0f)
        v = v - 0.5f;
    else
        v = v + 0.5f;
    return (int)v;
}

// 0x2d1120: meant to give the roots of a*x*x + b*x + c (false when there are none). The game multiplies by a where the
// formula divides by 2a, so it gives (sqrt(d) - b) * 0.5 * a and (-b - sqrt(d)) * 0.5 * a, which are right only for a = 1.
bool Utils::SolveEq2(float a, float b, float c, float &root1, float &root2)
{
    if ((double)std::fabs(a) < 1e-06) {
        if ((double)std::fabs(b) < 1e-06)
            return false;
        float root = -c / b;
        root2 = root;
        root1 = root;
        return true;
    }
    float fourAC = a * 4.0f * c;
    float discriminant = std::fma(b, b, -fourAC);  // b*b - 4ac, fused as the game's fnmsub
    if (discriminant < 0.0f)
        return false;
    root1 = (sqrtf(discriminant) - b) * 0.5f * a;
    root2 = (-b - sqrtf(discriminant)) * 0.5f * a;
    return true;
}

// ---------------------------------------------------------------- Rand

Rand Rand::GENERIC;

static uint32_t s_State[624];
static int s_Index = 625;
static const uint32_t s_Mag01[2] = { 0, 0x9908b0df };

// 0x2d07d0: the original MT19937 seeding (Knuth's 69069 generator, two steps a word)
void Rand::Seed(unsigned long seed)
{
    uint32_t x = (uint32_t)seed;
    for (int i = 0; i < 624; i++) {
        s_State[i] = x & 0xffff0000u;
        x = x * 69069u + 1u;
        s_State[i] |= (x & 0xffff0000u) >> 16;
        x = x * 69069u + 1u;
    }
    s_Index = 624;
}

// 0x2d0868: 0 to 1, both ends included; seeded with 4357 when never seeded
double Rand::Gen()
{
    if (623 < s_Index) {
        if (s_Index == 625)
            Seed(4357);
        int k;
        for (k = 0; k < 624 - 397; k++) {
            uint32_t y = (s_State[k] & 0x80000000u) | (s_State[k + 1] & 0x7fffffffu);
            s_State[k] = s_State[k + 397] ^ (y >> 1) ^ s_Mag01[y & 1];
        }
        for (; k < 623; k++) {
            uint32_t y = (s_State[k] & 0x80000000u) | (s_State[k + 1] & 0x7fffffffu);
            s_State[k] = s_State[k + (397 - 624)] ^ (y >> 1) ^ s_Mag01[y & 1];
        }
        uint32_t y = (s_State[623] & 0x80000000u) | (s_State[0] & 0x7fffffffu);
        s_State[623] = s_State[396] ^ (y >> 1) ^ s_Mag01[y & 1];
        s_Index = 0;
    }
    uint32_t y = s_State[s_Index++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680u;
    y ^= (y << 15) & 0xefc60000u;
    y ^= y >> 18;
    return (double)y * 2.3283064365386963e-10;
}

// 0x2d09d0
double Rand::Gen(float maximum)
{
    return Gen() * (double)maximum;
}

// 0x2d09fc
double Rand::Gen2(float minimum, float maximum)
{
    double r = Gen();
    return std::fma(r, (double)(maximum - minimum), (double)minimum);
}

// 0x2d0a34: 0 to count - 1
int Rand::GenInt(int count)
{
    double r = Gen() * (double)count;
    double last = (double)(count - 1);
    if (!(r < last))
        r = last;
    return (int)r;
}

// 0x2d0abc: minimum to maximum
int Rand::GenInt2(int minimum, int maximum)
{
    double r = Gen();
    int value = (int)std::fma(r, (double)(maximum - minimum), (double)minimum);
    if (maximum < value)
        value = maximum;
    return value;
}

} }

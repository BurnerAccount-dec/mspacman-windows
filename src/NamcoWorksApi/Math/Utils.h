// NamcoWorksApi::Math::Utils and Rand
#pragma once

namespace NamcoWorksApi { namespace Math {

class Utils
{
public:
    static float Sqrt(float value);
    static bool CheckEquals(float a, float b);
    static int ClosestInteger(const float &value);
    static bool SolveEq2(float a, float b, float c, float &root1, float &root2);
};

// The Mersenne Twister (MT19937), one generator for the whole game
class Rand
{
public:
    static Rand GENERIC;    // the library's instance; every method is static

    static void Seed(unsigned long seed);
    static double Gen();
    static double Gen(float maximum);
    static double Gen2(float minimum, float maximum);
    static int GenInt(int count);
    static int GenInt2(int minimum, int maximum);
};

} }

// NamcoWorksApi::Types::nwRectT: a rectangle as left, top, right, bottom (the game uses it with int); nwPointT: a
// point, or a size
#pragma once

namespace NamcoWorksApi { namespace Types {

template <class T>
struct nwPointT
{
    T x, y;
};

template <class T>
class nwRectT
{
public:
    T left, top, right, bottom;

    nwRectT() : left(0), top(0), right(0), bottom(0) {}
    nwRectT(const nwRectT &other) : left(other.left), top(other.top), right(other.right), bottom(other.bottom) {}

    // 0x... (int): from a position and a size
    nwRectT(const T &x, const T &y, const T &width, const T &height)
    {
        left = x;
        top = y;
        right = x + width;
        bottom = y + height;
    }

    // no symbol in the game (inlined, 0x2bbcd4): the point is inside or on the edges
    bool Contains(T x, const T &y) const
    {
        bool inside = false;
        if (left <= x && x <= right && top <= y)
            inside = y <= bottom;
        return inside;
    }

    // no symbol in the game (inlined, 0x2bd1c4): moves the rectangle's corner, keeping its size
    void MoveTo(T x, const T &y)
    {
        T oldLeft = left;
        left = x;
        right = x + (right - oldLeft);
        T oldTop = top;
        T newTop = y;
        top = newTop;
        bottom = newTop + (bottom - oldTop);
    }

    // a width or height of 0 or less is empty
    bool IsEmpty() const
    {
        bool empty = true;
        if (0 < right - left)
            empty = bottom - top < 1;
        return empty;
    }

    void Set(const nwRectT &other)
    {
        T r = other.right, b = other.bottom;
        left = other.left;
        top = other.top;
        right = r;
        bottom = b;
    }

    nwRectT &operator=(const nwRectT &other)
    {
        Set(other);
        return *this;
    }

    void Offset(const T &dx, const T &dy)
    {
        left = left + dx;
        right = right + dx;
        top = top + dy;
        bottom = bottom + dy;
    }

    // the smallest rectangle holding both
    void Combine(const nwRectT &a, const nwRectT &b)
    {
        left = a.left < b.left ? a.left : b.left;
        top = a.top < b.top ? a.top : b.top;
        right = b.right < a.right ? a.right : b.right;
        bottom = b.bottom < a.bottom ? a.bottom : b.bottom;
    }

    void Inflate(const T &dx, const T &dy)
    {
        left = left - dx;
        top = top - dy;
        right = right + dx;
        bottom = bottom + dy;
    }

    // all zero when they do not overlap
    void Intersect(const nwRectT &a, const nwRectT &b)
    {
        if (!(b.left < a.right) || !(a.left < b.right) || !(b.top < a.bottom) || !(a.top < b.bottom)) {
            left = 0;
            top = 0;
            right = 0;
            bottom = 0;
            return;
        }
        left = a.left < b.left ? b.left : a.left;
        top = b.top < a.top ? a.top : b.top;
        right = b.right <= a.right ? b.right : a.right;
        bottom = a.bottom <= b.bottom ? a.bottom : b.bottom;
    }

    // a negative factor swaps the edges so the rectangle stays the right way round
    void Scale(float sx, float sy)
    {
        T l = left, r = right;
        left = (T)((float)l * sx);
        right = (T)((float)r * sx);
        if (sx < 0.0f) {
            left = (T)((float)r * sx);
            right = (T)((float)l * sx);
        }
        T t = top, b = bottom;
        top = (T)((float)t * sy);
        bottom = (T)((float)b * sy);
        if (sy < 0.0f) {
            top = (T)((float)b * sy);
            bottom = (T)((float)t * sy);
        }
    }
};

} }

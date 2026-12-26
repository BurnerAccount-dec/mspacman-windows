// NamcoWorksApi::Types::Array<T> (libfmk.so, arm64): a std::vector<T> with its own element count.
// The vector never shrinks: Resize() and Clear() only change the count (Clear() also empties the vector), and Add()
// reuses slots past the count before growing the vector. Sort() keeps a permutation of the original positions
// in m_pSortIndex, swapped alongside the elements.
// Per type the game compiles only the members it uses; the template here has them all.
#pragma once
#include <cstddef>
#include <vector>

namespace NamcoWorksApi { namespace Types {

template <class T>
class Array
{
public:
    std::vector<T> m_Items;     // 0x00
    int m_nSortIndexSize;       // 0x18
    int m_nUnused;              // 0x1c: zeroed by the constructors and copied by the copy constructor, never read
    int m_nCount;               // 0x20
    int *m_pSortIndex;          // 0x28

    Array() : m_nSortIndexSize(0), m_nUnused(0), m_nCount(0), m_pSortIndex(nullptr) {}

    Array(int size) : m_nSortIndexSize(0), m_nUnused(0), m_nCount(0), m_pSortIndex(nullptr)
    {
        Resize((unsigned int)size);
    }

    // the sort index is not copied
    Array(const Array &other) : m_nSortIndexSize(0), m_pSortIndex(nullptr)
    {
        m_Items = other.m_Items;
        m_nUnused = other.m_nUnused;
        m_nCount = other.m_nCount;
    }

    ~Array()
    {
        Clear();
    }

    Array &operator=(const Array &other)
    {
        m_Items = other.m_Items;
        m_nCount = other.m_nCount;
        return *this;
    }

    T &operator[](int index) { return m_Items.data()[index]; }
    const T &operator[](int index) const { return m_Items.data()[index]; }

    int Count() const { return m_nCount; }

    void Clear()
    {
        if (m_pSortIndex != nullptr)
            delete[] m_pSortIndex;
        m_pSortIndex = nullptr;
        m_Items.resize(0, T());
        m_nCount = 0;
    }

    // grows the vector when needed; never shrinks it
    void Resize(unsigned int size)
    {
        if ((unsigned long long)m_Items.size() < (unsigned long long)size)
            m_Items.resize((size_t)size, T());
        m_nCount = (int)size;
    }

    void Add(const T &item)
    {
        int count = m_nCount;
        if ((unsigned long long)(long long)count < (unsigned long long)m_Items.size()) {
            m_nCount = count + 1;
            m_Items.data()[count] = item;
        } else {
            m_Items.insert(m_Items.end(), 1, item);
            m_nCount = (int)m_Items.size();
        }
    }

    void Pop()
    {
        if (0 < m_nCount)
            Resize((unsigned int)(m_nCount - 1));
    }

    int Find(const T &item) const
    {
        for (int i = 0; i < m_nCount; i++) {
            if (m_Items.data()[i] == item)
                return i;
        }
        return -1;
    }

    bool Contains(const T &item) const
    {
        return Find(item) != -1;
    }

    // no symbol in the game (inlined into Remove): moves the items after the removed ones down, then shrinks the count
    void RemoveAt(int index, int count)
    {
        int total = m_nCount;
        if (index < total) {
            int removed = total - index;
            if (index + count < total)
                removed = count;
            for (int i = index + removed; i < m_nCount; i++)
                m_Items.data()[i - removed] = m_Items.data()[i];
            Resize((unsigned int)(m_nCount - removed));
        }
    }

    void Remove(const T &item)
    {
        int index = Find(item);
        if (-1 < index)
            RemoveAt(index, 1);
    }

    // past the end grows the array up to the index; otherwise the items from the index on move up one
    void Insert(const int &index, const T &item)
    {
        if (m_nCount < index) {
            Resize((unsigned int)(index + 1));
            m_Items.data()[index] = item;
        } else {
            Resize((unsigned int)(m_nCount + 1));
            T *items = m_nCount != 0 ? m_Items.data() : nullptr;
            int i = m_nCount - 1;
            while (index < i) {
                items[i] = items[i - 1];
                i--;
            }
            items[index] = item;
        }
    }

    void SetAt(int index, const T &item)
    {
        if (m_nCount <= index)
            Resize((unsigned int)(index + 1));
        m_Items.data()[index] = item;
    }

    void Copy(const T *items, const int &count)
    {
        if (m_nCount < count)
            Resize((unsigned int)count);
        for (long i = 0; (int)i < count; i++)
            m_Items.data()[i] = items[i];
    }

    void Swap(T &first, T &second)
    {
        T kept(first);
        first = second;
        second = kept;
    }

    void Sort(int (*compare)(T &, T &))
    {
        if (m_pSortIndex == nullptr || m_nSortIndexSize < m_nCount) {
            if (m_pSortIndex != nullptr)
                delete[] m_pSortIndex;
            m_pSortIndex = new int[(long)m_nCount];
            m_nSortIndexSize = m_nCount;
        }
        for (long i = 0; (int)i < m_nCount; i++)
            m_pSortIndex[i] = (int)i;
        quicksort(0, m_nCount - 1, compare);
    }

    // the middle item is swapped to the front as the pivot
    void quicksort(int first, int last, int (*compare)(T &, T &))
    {
        T pivot;
        if (first < last) {
            int middle = (first + last) >> 1;
            Swap(m_Items.data()[first], m_Items.data()[middle]);
            SwapIndex(first, middle);
            pivot = m_Items.data()[first];
            int up = first + 1;
            int down = last;
            while (up <= down) {
                while (up <= last && compare(m_Items.data()[up], pivot) <= 0)
                    up++;
                while (first <= down && 0 < compare(m_Items.data()[down], pivot))
                    down--;
                if (up < down) {
                    Swap(m_Items.data()[up], m_Items.data()[down]);
                    SwapIndex(up, down);
                }
            }
            Swap(m_Items.data()[first], m_Items.data()[down]);
            SwapIndex(first, down);
            quicksort(first, down - 1, compare);
            quicksort(down + 1, last, compare);
        }
    }

private:
    void SwapIndex(int first, int second)
    {
        int kept = m_pSortIndex[first];
        m_pSortIndex[first] = m_pSortIndex[second];
        m_pSortIndex[second] = kept;
    }
};

} }

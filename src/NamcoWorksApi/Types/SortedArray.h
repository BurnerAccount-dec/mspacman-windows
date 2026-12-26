// NamcoWorksApi::Types::SortedArray<K, V, Compare> (libfmk.so, arm64): an Array of key and value pairs (0x38 bytes).
// Adding or replacing a pair marks the array unsorted; while it is unsorted keys are looked up one by one, and once
// its owner has sorted it (Array::Sort with CompareFunc, then the mark cleared) by halving the range.
#pragma once
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorksApi { namespace Types {

template <class K, class V>
struct _tSortedArrayNode
{
    K key;
    V value;
};

template <class K, class V, int (*Compare)(K, K)>
class SortedArray : public Array<_tSortedArrayNode<K, V> >
{
public:
    typedef _tSortedArrayNode<K, V> Node;
    int m_bUnsorted;    // 0x30

    SortedArray() : m_bUnsorted(0) {}
    SortedArray(const SortedArray &other) : Array<Node>(other), m_bUnsorted(other.m_bUnsorted) {}

    SortedArray &operator=(const SortedArray &other)
    {
        Array<Node>::operator=(other);
        m_bUnsorted = other.m_bUnsorted;
        return *this;
    }

    static int CompareFunc(Node &first, Node &second)
    {
        return Compare(first.key, second.key);
    }

    void AddPair(K key, V value)
    {
        Node node;
        node.key = key;
        node.value = value;
        this->Add(node);
        m_bUnsorted = 1;
    }

    // Sorted, the range is halved while it holds more than one pair and the last pair left is compared; this reads
    // the first slot of an empty array.
    int GetValueAt(K key, V *value) const
    {
        const Node *items = this->m_Items.data();
        if (m_bUnsorted != 0) {
            for (int i = 0; i < this->m_nCount; i++) {
                if (Compare(key, items[i].key) == 0) {
                    *value = items[i].value;
                    return 1;
                }
            }
            return 0;
        }
        int low = 0, high = this->m_nCount - 1;
        while (low < high) {
            int middle = (low + high) / 2;
            int order = Compare(key, items[middle].key);
            if (order == 0) {
                *value = items[middle].value;
                return 1;
            }
            if (order > 0)
                low = middle + 1;
            else
                high = middle - 1;
        }
        if (Compare(key, items[low].key) != 0)
            return 0;
        *value = items[low].value;
        return 1;
    }

    // always looked up one by one; the old value is deleted, and the array is marked unsorted though no key changed
    void PutValueAt(K key, V value)
    {
        Node *items = this->m_Items.data();
        for (int i = 0; i < this->m_nCount; i++) {
            if (Compare(key, items[i].key) == 0) {
                if (items[i].value != nullptr) {
                    delete items[i].value;
                    items[i].value = nullptr;
                }
                items[i].value = value;
                m_bUnsorted = 1;
                return;
            }
        }
    }
};

} }

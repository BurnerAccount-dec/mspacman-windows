// NamcoWorksApi::Types::HashMap<Key, Value>
// Despite the name it is a red-black tree (libfmk.so, arm64): node = left, right, parent, key, value, red flag.
// insert() keeps the first value for a key and returns false for a duplicate; it never overwrites.
#pragma once

namespace NamcoWorksApi { namespace Types {

template <class Key, class Value>
class HashMap
{
public:
    struct RBTree
    {
        RBTree *left;
        RBTree *right;
        RBTree *parent;
        Key key;
        Value value;
        bool red;

        bool isLeftChild() const
        {
            return parent != nullptr && parent->left == this;
        }
    };

    RBTree *m_pRoot;
    int m_nCount;

    HashMap() : m_pRoot(nullptr), m_nCount(0) {}
    ~HashMap() { clear(); }

    int Count() const { return m_nCount; }

    // post-order walk from the left-most leaf, deleting each node after its children
    void clear()
    {
        RBTree *node = m_pRoot;
        RBTree *next = node;
        do {
            node = next;
            if (node == nullptr)
                break;
            next = node->left;
        } while (node->left != nullptr || (next = node->right) != nullptr);
        while (node != nullptr) {
            bool wasLeft = node->isLeftChild();
            RBTree *parent = node->parent;
            if (wasLeft) {
                RBTree *down = parent->right;
                while (down != nullptr) {
                    do {
                        parent = down;
                        down = parent->left;
                    } while (parent->left != nullptr);
                    down = parent->right;
                }
            }
            delete node;
            node = parent;
        }
        m_pRoot = nullptr;
        m_nCount = 0;
    }

    // The game's ParentLastIterator: a walk that visits each node after its children, starting at the left-most leaf
    static RBTree *ParentLastFirst(RBTree *node)
    {
        while (node != nullptr) {
            if (node->left != nullptr)
                node = node->left;
            else if (node->right != nullptr)
                node = node->right;
            else
                break;
        }
        return node;
    }

    static RBTree *ParentLastNext(RBTree *node)
    {
        if (!node->isLeftChild() || node->parent->right == nullptr)
            return node->parent;
        return ParentLastFirst(node->parent->right);
    }

    RBTree *find(const Key &key) const
    {
        RBTree *node = m_pRoot;
        while (node != nullptr) {
            if (key == node->key)
                return node;
            if (key < node->key)
                node = node->left;
            else
                node = node->right;
        }
        return nullptr;
    }

    bool insert(const Key &key, const Value &value)
    {
        RBTree *node = new RBTree();
        node->left = nullptr;
        node->right = nullptr;
        node->parent = nullptr;
        node->key = key;
        node->value = value;
        node->red = true;
        if (m_pRoot == nullptr) {
            m_pRoot = node;
            node->parent = nullptr;
            m_pRoot->red = false;
            m_nCount = 1;
            return true;
        }
        RBTree *at = m_pRoot;
        bool added = true;
        do {
            RBTree *down;
            if (node->key == at->key) {
                added = false;
                down = nullptr;
            } else if (node->key < at->key) {
                down = at->left;
                if (down == nullptr) {
                    at->left = node;
                    node->parent = at;
                }
            } else {
                down = at->right;
                if (down == nullptr) {
                    at->right = node;
                    node->parent = at;
                }
            }
            at = down;
        } while (at != nullptr);
        if (!added) {
            delete node;
            return false;
        }
        m_nCount++;
        RBTree *parent;
        while ((parent = node->parent) != nullptr && parent->red) {
            if (!parent->isLeftChild()) {
                RBTree *uncle = parent->parent->left;
                if (uncle != nullptr && uncle->red) {
                    parent->red = false;
                    uncle->red = false;
                    node->parent->parent->red = true;
                    node = node->parent->parent;
                    continue;
                }
                if (node->isLeftChild()) {
                    rotateRight(parent);
                    node = parent;
                }
                node->parent->red = false;
                node->parent->parent->red = true;
                rotateLeft(node->parent->parent);
            } else {
                RBTree *uncle = parent->parent->right;
                if (uncle == nullptr || !uncle->red) {
                    if (parent->right == node) {
                        rotateLeft(parent);
                        node = parent;
                    }
                    node->parent->red = false;
                    node->parent->parent->red = true;
                    rotateRight(node->parent->parent);
                } else {
                    parent->red = false;
                    uncle->red = false;
                    node->parent->parent->red = true;
                    node = node->parent->parent;
                }
            }
        }
        m_pRoot->red = false;
        return true;
    }

    void rotateLeft(RBTree *node)
    {
        RBTree *pivot = node->right;
        node->right = pivot->left;
        if (pivot->left != nullptr)
            pivot->left->parent = node;
        if (node->isLeftChild()) {
            node->parent->left = pivot;
            pivot->parent = node->parent;
        } else if (node->parent != nullptr && node->parent->right == node) {
            node->parent->right = pivot;
            pivot->parent = node->parent;
        } else {
            m_pRoot = pivot;
            pivot->parent = nullptr;
            m_pRoot->red = false;
        }
        pivot->left = node;
        node->parent = pivot;
    }

    void rotateRight(RBTree *node)
    {
        RBTree *pivot = node->left;
        node->left = pivot->right;
        if (pivot->right != nullptr)
            pivot->right->parent = node;
        if (node->isLeftChild()) {
            node->parent->left = pivot;
            pivot->parent = node->parent;
        } else if (node->parent != nullptr && node->parent->right == node) {
            node->parent->right = pivot;
            pivot->parent = node->parent;
        } else {
            m_pRoot = pivot;
            pivot->parent = nullptr;
            m_pRoot->red = false;
        }
        pivot->right = node;
        node->parent = pivot;
    }
};

} }

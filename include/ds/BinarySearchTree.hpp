#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>

namespace FlowerShop::DS {

/**
 * @brief شجرة بحث ثنائية (Binary Search Tree) مُنفذة يدوياً لفهرسة المنتجات برقم المعرف (ID)
 * Manual BST indexing products by Product ID for O(log n) average lookup.
 *
 * Complexity:
 * - insert / search / remove: O(log n) average, O(n) worst-case skewed
 * - inorderTraversal: O(n) in ascending Key order
 */
template <typename Key, typename Value>
class BinarySearchTree {
private:
    struct Node {
        Key key;
        Value value;
        Node* left;
        Node* right;

        Node(const Key& k, const Value& v)
            : key(k), value(v), left(nullptr), right(nullptr) {}
    };

public:
    BinarySearchTree() noexcept = default;

    BinarySearchTree(const BinarySearchTree& other)
        : root_(cloneTree(other.root_)), size_(other.size_) {}

    BinarySearchTree(BinarySearchTree&& other) noexcept
        : root_(other.root_), size_(other.size_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    BinarySearchTree& operator=(const BinarySearchTree& other) {
        if (this == &other) {
            return *this;
        }
        BinarySearchTree temp(other);
        swap(temp);
        return *this;
    }

    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        clear();
        root_ = other.root_;
        size_ = other.size_;
        other.root_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    ~BinarySearchTree() {
        clear();
    }

    void swap(BinarySearchTree& other) noexcept {
        std::swap(root_, other.root_);
        std::swap(size_, other.size_);
    }

    // إدراج أو تحديث عنصر بناءً على المفتاح (معرف المنتج)
    bool insert(const Key& key, const Value& value) {
        bool insertedNew = false;
        root_ = insertNode(root_, key, value, insertedNew);
        if (insertedNew) {
            ++size_;
        }
        return insertedNew;
    }

    // البحث عن عنصر بواسطة المفتاح
    Value* search(const Key& key) noexcept {
        Node* curr = root_;
        while (curr) {
            if (key == curr->key) {
                return &(curr->value);
            }
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        return nullptr;
    }

    const Value* search(const Key& key) const noexcept {
        const Node* curr = root_;
        while (curr) {
            if (key == curr->key) {
                return &(curr->value);
            }
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        return nullptr;
    }

    bool contains(const Key& key) const noexcept {
        return search(key) != nullptr;
    }

    // حذف عنصر من الشجرة مع معالجة الحالات الثلاث (ورقة، طفل واحد، طفلان)
    bool remove(const Key& key) {
        bool removed = false;
        root_ = removeNode(root_, key, removed);
        if (removed) {
            --size_;
        }
        return removed;
    }

    // اجتياز الشجرة بالترتيب الوسطي (In-order) لإرجاع المفاتيح مرتبة تصاعدياً
    template <typename Func>
    void inorderTraversal(Func fn) const {
        inorderHelper(root_, fn);
    }

    std::size_t height() const noexcept {
        return treeHeight(root_);
    }

    void clear() noexcept {
        destroyTree(root_);
        root_ = nullptr;
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    bool isEmpty() const noexcept { return size_ == 0; }

private:
    static Node* cloneTree(const Node* node) {
        if (!node) {
            return nullptr;
        }
        Node* copy = new Node(node->key, node->value);
        copy->left = cloneTree(node->left);
        copy->right = cloneTree(node->right);
        return copy;
    }

    static void destroyTree(Node* node) noexcept {
        if (!node) {
            return;
        }
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }

    static Node* insertNode(Node* node, const Key& key, const Value& value, bool& insertedNew) {
        if (!node) {
            insertedNew = true;
            return new Node(key, value);
        }
        if (key < node->key) {
            node->left = insertNode(node->left, key, value, insertedNew);
        } else if (key > node->key) {
            node->right = insertNode(node->right, key, value, insertedNew);
        } else {
            node->value = value;
            insertedNew = false;
        }
        return node;
    }

    static Node* findMinNode(Node* node) noexcept {
        Node* curr = node;
        while (curr && curr->left) {
            curr = curr->left;
        }
        return curr;
    }

    static Node* removeNode(Node* node, const Key& key, bool& removed) {
        if (!node) {
            return nullptr;
        }
        if (key < node->key) {
            node->left = removeNode(node->left, key, removed);
        } else if (key > node->key) {
            node->right = removeNode(node->right, key, removed);
        } else {
            removed = true;
            if (!node->left && !node->right) {
                delete node;
                return nullptr;
            }
            if (!node->left) {
                Node* rightChild = node->right;
                delete node;
                return rightChild;
            }
            if (!node->right) {
                Node* leftChild = node->left;
                delete node;
                return leftChild;
            }
            Node* successor = findMinNode(node->right);
            node->key = successor->key;
            node->value = successor->value;
            bool dummy = false;
            node->right = removeNode(node->right, successor->key, dummy);
        }
        return node;
    }

    template <typename Func>
    static void inorderHelper(const Node* node, Func& fn) {
        if (!node) {
            return;
        }
        inorderHelper(node->left, fn);
        fn(node->key, node->value);
        inorderHelper(node->right, fn);
    }

    static std::size_t treeHeight(const Node* node) noexcept {
        if (!node) {
            return 0;
        }
        const std::size_t lh = treeHeight(node->left);
        const std::size_t rh = treeHeight(node->right);
        return 1 + (lh > rh ? lh : rh);
    }

    Node* root_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace FlowerShop::DS

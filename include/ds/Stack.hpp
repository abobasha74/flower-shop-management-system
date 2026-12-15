#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace FlowerShop::DS {

/**
 * @brief مكدس (Stack - LIFO) مُنفذ يدوياً لإدارة عمليات التراجع وآخر الإجراءات
 * Manual linked-node LIFO Stack used for Undo operations and recent actions history.
 *
 * Complexity:
 * - push / pop / peek: O(1)
 */
template <typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;

        Node(const T& val, Node* nextNode) : data(val), next(nextNode) {}
        Node(T&& val, Node* nextNode) : data(std::move(val)), next(nextNode) {}
    };

public:
    Stack() noexcept = default;

    Stack(const Stack& other) {
        copyFrom(other);
    }

    Stack(Stack&& other) noexcept
        : top_(other.top_), size_(other.size_) {
        other.top_ = nullptr;
        other.size_ = 0;
    }

    Stack& operator=(const Stack& other) {
        if (this == &other) {
            return *this;
        }
        Stack temp(other);
        swap(temp);
        return *this;
    }

    Stack& operator=(Stack&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        clear();
        top_ = other.top_;
        size_ = other.size_;
        other.top_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    ~Stack() {
        clear();
    }

    void swap(Stack& other) noexcept {
        std::swap(top_, other.top_);
        std::swap(size_, other.size_);
    }

    // دفع عملية جديدة إلى قمة المكدس O(1)
    void push(const T& value) {
        top_ = new Node(value, top_);
        ++size_;
    }

    void push(T&& value) {
        top_ = new Node(std::move(value), top_);
        ++size_;
    }

    // سحب آخر عملية من قمة المكدس O(1)
    bool pop(T& outValue) {
        if (!top_) {
            return false;
        }
        Node* node = top_;
        outValue = std::move(node->data);
        top_ = top_->next;
        delete node;
        --size_;
        return true;
    }

    bool pop() {
        if (!top_) {
            return false;
        }
        Node* node = top_;
        top_ = top_->next;
        delete node;
        --size_;
        return true;
    }

    T& peek() {
        if (!top_) {
            throw std::out_of_range("Stack::peek on empty stack");
        }
        return top_->data;
    }

    const T& peek() const {
        if (!top_) {
            throw std::out_of_range("Stack::peek on empty stack");
        }
        return top_->data;
    }

    // استعراض عناصر المكدس من الأحدث إلى الأقدم
    template <typename Func>
    void forEach(Func fn) const {
        const Node* curr = top_;
        while (curr) {
            fn(curr->data);
            curr = curr->next;
        }
    }

    void clear() noexcept {
        Node* curr = top_;
        while (curr) {
            Node* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        top_ = nullptr;
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    bool isEmpty() const noexcept { return size_ == 0; }

private:
    void copyFrom(const Stack& other) {
        if (!other.top_) {
            return;
        }
        // Preserve exact stack order without STL containers
        Node* dummyHead = nullptr;
        Node* tail = nullptr;
        const Node* curr = other.top_;
        while (curr) {
            Node* copyNode = new Node(curr->data, nullptr);
            if (!dummyHead) {
                dummyHead = tail = copyNode;
            } else {
                tail->next = copyNode;
                tail = copyNode;
            }
            curr = curr->next;
        }
        top_ = dummyHead;
        size_ = other.size_;
    }

    Node* top_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace FlowerShop::DS

#pragma once

#include "ds/DynamicArray.hpp"
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace FlowerShop::DS {

/**
 * @brief قائمة مترابطة أحادية مُنفذة يدوياً لإدارة كتالوج المنتجات
 * Manual Singly Linked List used as the primary in-memory container for shop products.
 *
 * Complexity:
 * - pushFront / pushBack: O(1) using head_ and tail_ pointers
 * - search / update / remove: O(n)
 * - traversal: O(n)
 */
template <typename T>
class SinglyLinkedList {
private:
    struct Node {
        T data;
        Node* next;

        explicit Node(const T& value, Node* nextNode = nullptr)
            : data(value), next(nextNode) {}

        explicit Node(T&& value, Node* nextNode = nullptr)
            : data(std::move(value)), next(nextNode) {}
    };

public:
    class Iterator {
    public:
        explicit Iterator(Node* ptr = nullptr) noexcept : current_(ptr) {}
        T& operator*() const { return current_->data; }
        T* operator->() const { return &(current_->data); }
        Iterator& operator++() {
            if (current_) {
                current_ = current_->next;
            }
            return *this;
        }
        bool operator==(const Iterator& other) const noexcept { return current_ == other.current_; }
        bool operator!=(const Iterator& other) const noexcept { return current_ != other.current_; }

    private:
        Node* current_;
    };

    class ConstIterator {
    public:
        explicit ConstIterator(const Node* ptr = nullptr) noexcept : current_(ptr) {}
        const T& operator*() const { return current_->data; }
        const T* operator->() const { return &(current_->data); }
        ConstIterator& operator++() {
            if (current_) {
                current_ = current_->next;
            }
            return *this;
        }
        bool operator==(const ConstIterator& other) const noexcept { return current_ == other.current_; }
        bool operator!=(const ConstIterator& other) const noexcept { return current_ != other.current_; }

    private:
        const Node* current_;
    };

    SinglyLinkedList() noexcept = default;

    SinglyLinkedList(const SinglyLinkedList& other) {
        copyFrom(other);
    }

    SinglyLinkedList(SinglyLinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    SinglyLinkedList& operator=(const SinglyLinkedList& other) {
        if (this == &other) {
            return *this;
        }
        SinglyLinkedList temp(other);
        swap(temp);
        return *this;
    }

    SinglyLinkedList& operator=(SinglyLinkedList&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        clear();
        head_ = other.head_;
        tail_ = other.tail_;
        size_ = other.size_;
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    ~SinglyLinkedList() {
        clear();
    }

    void swap(SinglyLinkedList& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    // إضافة عنصر في بداية القائمة O(1)
    void pushFront(const T& value) {
        Node* node = new Node(value, head_);
        head_ = node;
        if (!tail_) {
            tail_ = head_;
        }
        ++size_;
    }

    void pushFront(T&& value) {
        Node* node = new Node(std::move(value), head_);
        head_ = node;
        if (!tail_) {
            tail_ = head_;
        }
        ++size_;
    }

    // إضافة عنصر في نهاية القائمة O(1)
    void pushBack(const T& value) {
        Node* node = new Node(value, nullptr);
        if (!tail_) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
    }

    void pushBack(T&& value) {
        Node* node = new Node(std::move(value), nullptr);
        if (!tail_) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
    }

    // إدراج عنصر في موضع محدد
    bool insertAt(std::size_t index, const T& value) {
        if (index > size_) {
            return false;
        }
        if (index == 0) {
            pushFront(value);
            return true;
        }
        if (index == size_) {
            pushBack(value);
            return true;
        }
        Node* prev = head_;
        for (std::size_t i = 0; i + 1 < index; ++i) {
            prev = prev->next;
        }
        prev->next = new Node(value, prev->next);
        ++size_;
        return true;
    }

    // حذف عنصر حسب الموضع
    bool removeAt(std::size_t index) {
        if (index >= size_ || !head_) {
            return false;
        }
        if (index == 0) {
            Node* toDelete = head_;
            head_ = head_->next;
            if (!head_) {
                tail_ = nullptr;
            }
            delete toDelete;
            --size_;
            return true;
        }
        Node* prev = head_;
        for (std::size_t i = 0; i + 1 < index; ++i) {
            prev = prev->next;
        }
        Node* toDelete = prev->next;
        prev->next = toDelete->next;
        if (toDelete == tail_) {
            tail_ = prev;
        }
        delete toDelete;
        --size_;
        return true;
    }

    // حذف أول عنصر يحقق شرطاً معيناً
    template <typename Predicate>
    bool removeFirstIf(Predicate pred) {
        Node* prev = nullptr;
        Node* curr = head_;
        while (curr) {
            if (pred(curr->data)) {
                if (!prev) {
                    head_ = curr->next;
                } else {
                    prev->next = curr->next;
                }
                if (curr == tail_) {
                    tail_ = prev;
                }
                delete curr;
                --size_;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    // البحث عن أول عنصر يحقق شرطاً معيناً
    template <typename Predicate>
    T* findIf(Predicate pred) {
        Node* curr = head_;
        while (curr) {
            if (pred(curr->data)) {
                return &(curr->data);
            }
            curr = curr->next;
        }
        return nullptr;
    }

    template <typename Predicate>
    const T* findIf(Predicate pred) const {
        const Node* curr = head_;
        while (curr) {
            if (pred(curr->data)) {
                return &(curr->data);
            }
            curr = curr->next;
        }
        return nullptr;
    }

    // تحديث عنصر في القائمة
    template <typename Predicate, typename Updater>
    bool updateIf(Predicate pred, Updater updater) {
        T* item = findIf(pred);
        if (!item) {
            return false;
        }
        updater(*item);
        return true;
    }

    T& at(std::size_t index) {
        if (index >= size_) {
            throw std::out_of_range("SinglyLinkedList::at index out of range");
        }
        Node* curr = head_;
        for (std::size_t i = 0; i < index; ++i) {
            curr = curr->next;
        }
        return curr->data;
    }

    const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("SinglyLinkedList::at index out of range");
        }
        const Node* curr = head_;
        for (std::size_t i = 0; i < index; ++i) {
            curr = curr->next;
        }
        return curr->data;
    }

    template <typename Func>
    void forEach(Func fn) const {
        const Node* curr = head_;
        while (curr) {
            fn(curr->data);
            curr = curr->next;
        }
    }

    // تحويل القائمة المترابطة إلى مصفوفة ديناميكية لأغراض الفرز والبحث
    DynamicArray<T> toDynamicArray() const {
        DynamicArray<T> result(size_);
        const Node* curr = head_;
        while (curr) {
            result.pushBack(curr->data);
            curr = curr->next;
        }
        return result;
    }

    void clear() noexcept {
        Node* curr = head_;
        while (curr) {
            Node* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    bool isEmpty() const noexcept { return size_ == 0; }

    Iterator begin() noexcept { return Iterator(head_); }
    Iterator end() noexcept { return Iterator(nullptr); }
    ConstIterator begin() const noexcept { return ConstIterator(head_); }
    ConstIterator end() const noexcept { return ConstIterator(nullptr); }
    ConstIterator cbegin() const noexcept { return ConstIterator(head_); }
    ConstIterator cend() const noexcept { return ConstIterator(nullptr); }

private:
    void copyFrom(const SinglyLinkedList& other) {
        const Node* curr = other.head_;
        while (curr) {
            pushBack(curr->data);
            curr = curr->next;
        }
    }

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace FlowerShop::DS

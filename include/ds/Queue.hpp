#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace FlowerShop::DS {

/**
 * @brief طابور (Queue - FIFO) مُنفذ يدوياً لإدارة طلبات العملاء المعلقة
 * Manual linked-node FIFO Queue managing pending customer orders in POS.
 *
 * Complexity:
 * - enqueue / dequeue / peek: O(1)
 */
template <typename T>
class Queue {
private:
    struct Node {
        T data;
        Node* next;

        explicit Node(const T& val) : data(val), next(nullptr) {}
        explicit Node(T&& val) : data(std::move(val)), next(nullptr) {}
    };

public:
    Queue() noexcept = default;

    Queue(const Queue& other) {
        const Node* curr = other.front_;
        while (curr) {
            enqueue(curr->data);
            curr = curr->next;
        }
    }

    Queue(Queue&& other) noexcept
        : front_(other.front_), rear_(other.rear_), size_(other.size_) {
        other.front_ = nullptr;
        other.rear_ = nullptr;
        other.size_ = 0;
    }

    Queue& operator=(const Queue& other) {
        if (this == &other) {
            return *this;
        }
        Queue temp(other);
        swap(temp);
        return *this;
    }

    Queue& operator=(Queue&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        clear();
        front_ = other.front_;
        rear_ = other.rear_;
        size_ = other.size_;
        other.front_ = nullptr;
        other.rear_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    ~Queue() {
        clear();
    }

    void swap(Queue& other) noexcept {
        std::swap(front_, other.front_);
        std::swap(rear_, other.rear_);
        std::swap(size_, other.size_);
    }

    // إضافة طلب جديد إلى نهاية الطابور O(1)
    void enqueue(const T& value) {
        Node* node = new Node(value);
        if (!rear_) {
            front_ = rear_ = node;
        } else {
            rear_->next = node;
            rear_ = node;
        }
        ++size_;
    }

    void enqueue(T&& value) {
        Node* node = new Node(std::move(value));
        if (!rear_) {
            front_ = rear_ = node;
        } else {
            rear_->next = node;
            rear_ = node;
        }
        ++size_;
    }

    // إخراج الطلب الأقدم من مقدمة الطابور O(1)
    bool dequeue(T& outValue) {
        if (!front_) {
            return false;
        }
        Node* node = front_;
        outValue = std::move(node->data);
        front_ = front_->next;
        if (!front_) {
            rear_ = nullptr;
        }
        delete node;
        --size_;
        return true;
    }

    bool dequeue() {
        if (!front_) {
            return false;
        }
        Node* node = front_;
        front_ = front_->next;
        if (!front_) {
            rear_ = nullptr;
        }
        delete node;
        --size_;
        return true;
    }

    // حذف طلب محدد داخل الطابور (عند الإلغاء المباشر)
    template <typename Predicate>
    bool removeFirstIf(Predicate pred) {
        Node* prev = nullptr;
        Node* curr = front_;
        while (curr) {
            if (pred(curr->data)) {
                if (!prev) {
                    front_ = curr->next;
                } else {
                    prev->next = curr->next;
                }
                if (curr == rear_) {
                    rear_ = prev;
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

    T& peek() {
        if (!front_) {
            throw std::out_of_range("Queue::peek on empty queue");
        }
        return front_->data;
    }

    const T& peek() const {
        if (!front_) {
            throw std::out_of_range("Queue::peek on empty queue");
        }
        return front_->data;
    }

    // استعراض عناصر الطابور بالترتيب دون إتلافه
    template <typename Func>
    void forEach(Func fn) const {
        const Node* curr = front_;
        while (curr) {
            fn(curr->data);
            curr = curr->next;
        }
    }

    void clear() noexcept {
        Node* curr = front_;
        while (curr) {
            Node* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        front_ = nullptr;
        rear_ = nullptr;
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    bool isEmpty() const noexcept { return size_ == 0; }

private:
    Node* front_ = nullptr;
    Node* rear_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace FlowerShop::DS

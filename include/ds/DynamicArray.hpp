#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace FlowerShop::DS {

/**
 * @brief مصفوفة ديناميكية مُنفذة يدوياً (بدون استخدام std::vector)
 * Manual dynamic array implementation replacing std::vector inside custom DS modules.
 */
template <typename T>
class DynamicArray {
public:
    DynamicArray() noexcept = default;

    explicit DynamicArray(std::size_t initialCapacity)
        : data_(initialCapacity > 0 ? new T[initialCapacity]() : nullptr),
          size_(0),
          capacity_(initialCapacity) {}

    DynamicArray(const DynamicArray& other)
        : data_(other.capacity_ > 0 ? new T[other.capacity_]() : nullptr),
          size_(other.size_),
          capacity_(other.capacity_) {
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) {
            return *this;
        }
        DynamicArray temp(other);
        swap(temp);
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        return *this;
    }

    ~DynamicArray() {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    void reserve(std::size_t newCapacity) {
        if (newCapacity <= capacity_) {
            return;
        }
        T* newData = new T[newCapacity]();
        for (std::size_t i = 0; i < size_; ++i) {
            newData[i] = std::move(data_[i]);
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    }

    void pushBack(const T& value) {
        ensureCapacityForOneMore();
        data_[size_++] = value;
    }

    void pushBack(T&& value) {
        ensureCapacityForOneMore();
        data_[size_++] = std::move(value);
    }

    void popBack() {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray::popBack on empty array");
        }
        --size_;
    }

    void clear() noexcept {
        size_ = 0;
    }

    T& operator[](std::size_t index) { return data_[index]; }
    const T& operator[](std::size_t index) const { return data_[index]; }

    T& at(std::size_t index) {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray::at index out of range");
        }
        return data_[index];
    }

    const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray::at index out of range");
        }
        return data_[index];
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool isEmpty() const noexcept { return size_ == 0; }

    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }

    T* begin() noexcept { return data_; }
    T* end() noexcept { return data_ + size_; }
    const T* begin() const noexcept { return data_; }
    const T* end() const noexcept { return data_ + size_; }
    const T* cbegin() const noexcept { return data_; }
    const T* cend() const noexcept { return data_ + size_; }

private:
    void ensureCapacityForOneMore() {
        if (size_ < capacity_) {
            return;
        }
        const std::size_t nextCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        reserve(nextCap);
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

} // namespace FlowerShop::DS

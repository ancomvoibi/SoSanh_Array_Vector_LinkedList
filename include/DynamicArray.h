#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <utility>

template <typename T>
class DynamicArray {
private:
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void reallocate(std::size_t newCapacity) {
        T* newData = new T[newCapacity];
        try {
            for (std::size_t i = 0; i < size_; ++i)
                newData[i] = data_[i];
        } catch (...) {
            delete[] newData;
            throw;
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    }

    void ensureCapacity() {
        if (size_ == capacity_) {
            const std::size_t newCapacity = (capacity_ == 0) ? 2 : capacity_ * 2;
            reallocate(newCapacity);
        }
    }

public:
    explicit DynamicArray(std::size_t initialCapacity = 2)
        : capacity_(initialCapacity) {
        if (capacity_ > 0) data_ = new T[capacity_];
    }

    DynamicArray(const DynamicArray& other)
        : data_(other.capacity_ ? new T[other.capacity_] : nullptr),
          size_(other.size_), capacity_(other.capacity_) {
        try {
            for (std::size_t i = 0; i < size_; ++i) data_[i] = other.data_[i];
        } catch (...) {
            delete[] data_;
            throw;
        }
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = other.capacity_ = 0;
    }

    DynamicArray& operator=(DynamicArray other) noexcept {
        swap(other);
        return *this;
    }

    ~DynamicArray() { delete[] data_; }

    void swap(DynamicArray& other) noexcept {
        using std::swap;
        swap(data_, other.data_);
        swap(size_, other.size_);
        swap(capacity_, other.capacity_);
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    bool pushBack(const T& value) {
        T valueCopy = value;
        ensureCapacity();
        data_[size_++] = valueCopy;
        return true;
    }

    bool popBack() {
        if (empty()) return false;
        --size_;
        return true;
    }

    bool insert(std::size_t pos, const T& value) {
        if (pos > size_) return false;
        T valueCopy = value;
        ensureCapacity();
        for (std::size_t i = size_; i > pos; --i)
            data_[i] = data_[i - 1];
        data_[pos] = valueCopy;
        ++size_;
        return true;
    }

    bool erase(std::size_t pos) {
        if (pos >= size_) return false;
        for (std::size_t i = pos; i + 1 < size_; ++i)
            data_[i] = data_[i + 1];
        --size_;
        return true;
    }

    int search(const T& value) const {
        for (std::size_t i = 0; i < size_; ++i)
            if (data_[i] == value) return static_cast<int>(i);
        return -1;
    }

    T& at(std::size_t pos) {
        if (pos >= size_) throw std::out_of_range("DynamicArray: index out of range");
        return data_[pos];
    }

    const T& at(std::size_t pos) const {
        if (pos >= size_) throw std::out_of_range("DynamicArray: index out of range");
        return data_[pos];
    }

    T& operator[](std::size_t pos) { return data_[pos]; }
    const T& operator[](std::size_t pos) const { return data_[pos]; }

    void clear() noexcept { size_ = 0; }

    void display(std::ostream& os = std::cout) const {
        os << "[";
        for (std::size_t i = 0; i < size_; ++i) {
            if (i) os << ", ";
            os << data_[i];
        }
        os << "]";
    }
};

#endif

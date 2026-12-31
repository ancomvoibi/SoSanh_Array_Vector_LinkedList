#ifndef STATIC_ARRAY_H
#define STATIC_ARRAY_H

#include <cstddef>
#include <iostream>
#include <stdexcept>

template <typename T, std::size_t Capacity>
class StaticArray {
private:
    T data_[Capacity == 0 ? 1 : Capacity];
    std::size_t size_ = 0;

public:
    StaticArray() = default;

    std::size_t size() const noexcept { return size_; }
    constexpr std::size_t capacity() const noexcept { return Capacity; }
    bool empty() const noexcept { return size_ == 0; }
    bool full() const noexcept { return size_ == Capacity; }

    bool pushBack(const T& value) {
        if (full()) return false;
        T valueCopy = value;
        data_[size_++] = valueCopy;
        return true;
    }

    bool popBack() {
        if (empty()) return false;
        --size_;
        return true;
    }

    bool insert(std::size_t pos, const T& value) {
        if (pos > size_ || full()) return false;
        T valueCopy = value;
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
        if (pos >= size_) throw std::out_of_range("StaticArray: index out of range");
        return data_[pos];
    }

    const T& at(std::size_t pos) const {
        if (pos >= size_) throw std::out_of_range("StaticArray: index out of range");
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

#ifndef VECTOR_ADAPTER_H
#define VECTOR_ADAPTER_H

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <algorithm>

// Module thao tac voi std::vector, giu giao dien gan voi hai lop tu cai dat.
template <typename T>
class VectorAdapter {
private:
    std::vector<T> data_;

public:
    VectorAdapter() = default;

    std::size_t size() const noexcept { return data_.size(); }
    std::size_t capacity() const noexcept { return data_.capacity(); }
    bool empty() const noexcept { return data_.empty(); }

    bool pushBack(const T& value) {
        data_.push_back(value);
        return true;
    }

    bool insert(std::size_t pos, const T& value) {
        if (pos > data_.size()) return false;
        data_.insert(data_.begin() + static_cast<std::ptrdiff_t>(pos), value);
        return true;
    }

    bool erase(std::size_t pos) {
        if (pos >= data_.size()) return false;
        data_.erase(data_.begin() + static_cast<std::ptrdiff_t>(pos));
        return true;
    }

    bool popBack() {
        if (data_.empty()) return false;
        data_.pop_back();
        return true;
    }

    int search(const T& value) const {
        auto it = std::find(data_.begin(), data_.end(), value);
        if (it == data_.end()) return -1;
        return static_cast<int>(it - data_.begin());
    }

    T& at(std::size_t pos) { return data_.at(pos); }
    const T& at(std::size_t pos) const { return data_.at(pos); }

    T& operator[](std::size_t pos) { return data_[pos]; }
    const T& operator[](std::size_t pos) const { return data_[pos]; }

    void clear() noexcept { data_.clear(); }

    void display(std::ostream& os = std::cout) const {
        os << "[";
        for (std::size_t i = 0; i < data_.size(); ++i) {
            if (i) os << ", ";
            os << data_[i];
        }
        os << "]";
    }
};

#endif

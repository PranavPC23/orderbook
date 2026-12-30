#pragma once

#include <cstddef>
#include <format>
#include <memory>
#include <stdexcept>

// A small std::vector. T needs a default constructor and copy assignment.
// Invariants:
// - size_ <= capacity_
// - data_ is null exactly when capacity_ is 0
// - data_ owns capacity_ objects; the first size_ of them are the actual contents
template <typename T>
class DynArray {
   public:
    // Empty, allocates nothing.
    DynArray() = default;

    // n copies of value.
    explicit DynArray(std::size_t n, const T& value = T{}) {
        if (n == 0) return;
        auto ptr = std::make_unique<T[]>(n);
        for (std::size_t i = 0; i < n; i++) ptr[i] = value;
        data_ = ptr.release();
        size_ = n;
        capacity_ = n;
    }

    ~DynArray() { delete[] data_; }

    // Until Day 15.
    DynArray(const DynArray&) = delete;
    DynArray& operator=(const DynArray&) = delete;

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    // Unchecked.
    T& operator[](std::size_t i) { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }

    // Throws std::out_of_range.
    T& at(std::size_t i) {
        check_index(i);
        return data_[i];
    }
    const T& at(std::size_t i) const {
        check_index(i);
        return data_[i];
    }

    // Amortised O(1). If it throws, the array is unchanged.
    void push_back(const T& value) {
        if (size_ < capacity_) {
            data_[size_] = value;
            size_++;
            return;
        }
        const std::size_t new_capacity = capacity_ == 0 ? 1 : 2 * capacity_;
        auto new_ptr = std::make_unique<T[]>(new_capacity);
        for (std::size_t i = 0; i < size_; i++) new_ptr[i] = data_[i];
        // Before the delete: value may be one of our own elements.
        new_ptr[size_] = value;
        // Nothing below can throw.
        delete[] data_;
        data_ = new_ptr.release();
        size_++;
        capacity_ = new_capacity;
    }

    // Never shrinks, size unchanged. If it throws, the array is unchanged.
    void reserve(std::size_t new_capacity) {
        if (new_capacity <= capacity_) return;
        auto new_ptr = std::make_unique<T[]>(new_capacity);
        for (std::size_t i = 0; i < size_; i++) new_ptr[i] = data_[i];
        // Nothing below can throw.
        delete[] data_;
        data_ = new_ptr.release();
        capacity_ = new_capacity;
    }

    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

   private:
    void check_index(std::size_t i) const {
        if (i >= size_)
            throw std::out_of_range(
                std::format("DynArray: index {} is out of range for size {}", i, size_));
    }

    T* data_{nullptr};
    std::size_t size_{0};
    std::size_t capacity_{0};
};
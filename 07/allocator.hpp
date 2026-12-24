#pragma once

#include <cstddef>
#include <memory>
#include <new>

class Allocator {
public:
    Allocator() {
        this->memory = nullptr;
        this->offset = 0;
        this->capacity = 0;
    }

    ~Allocator() {
        delete[] this->memory;
    }

    Allocator(const Allocator&) = delete;
    Allocator& operator=(const Allocator&) = delete;

    void makeAllocator(std::size_t maxSize) {
        delete[] this->memory;
        this->memory = new char[maxSize];
        this->capacity = maxSize;
        this->offset = 0;
    }

    char* alloc(std::size_t size) {
        if (this->memory == nullptr) {
            return nullptr;
        }
        if (this->offset + size > this->capacity) {
            return nullptr;
        }

        char* result = this->memory + this->offset;
        this->offset += size;
        return result;
    }

    void reset() {
        this->offset = 0;
    }

private:
    char* memory;
    std::size_t offset;
    std::size_t capacity;
};

template <class T>
class MyAllocator {
public:
    using value_type = T;

    static constexpr std::size_t MaxSize = 1024 * 1024;

    MyAllocator() : arena(std::make_shared<Allocator>()) {
        this->arena->makeAllocator(MaxSize);
    }

    MyAllocator(const MyAllocator&) = default;
    MyAllocator& operator=(const MyAllocator&) = default;

    template <class U>
    MyAllocator(const MyAllocator<U>& other) : arena(other.arena) {}

    T* allocate(std::size_t count) {
        std::size_t step = alignof(std::max_align_t);
        std::size_t size = (count * sizeof(T) + step - 1) / step * step;

        char* ptr = this->arena->alloc(size);
        if (ptr == nullptr) {
            throw std::bad_alloc();
        }
        return reinterpret_cast<T*>(ptr);
    }

    void deallocate(T*, std::size_t) {}

    bool operator==(const MyAllocator& other) const {
        return this->arena == other.arena;
    }

private:
    template <class U>
    friend class MyAllocator;

    std::shared_ptr<Allocator> arena;
};

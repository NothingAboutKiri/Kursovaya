 #pragma once
#include <cstddef>
#include <utility>
#include <stdexcept>
using namespace std;

template <typename T>
class Vector {
private:
    T* data;
    size_t sz;
    size_t capacity;

    void Reserve(size_t new_capacity);
    void Swap(Vector& other);

public:
    Vector();
    Vector(size_t size);
    Vector(const Vector& other);
    Vector& operator=(const Vector& other);
    ~Vector();
    size_t Size() const;
    void PushBack(const T& value);
    T& operator[](size_t index);
    const T& operator[](size_t index) const;
};


#include "vector.tpp"
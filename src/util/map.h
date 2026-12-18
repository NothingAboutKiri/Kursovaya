#pragma once
#include <cstddef>

using namespace std;

template <typename Key, typename Value>
class Map {
private:
    enum Color { Red, Black };
    struct Node {
        Key key;
        Value value;
        Color color;
        Node* left;
        Node* right;
        Node* parent;
    };
    Node* root;
    size_t count;

    void RotateLeft(Node* node);
    void RotateRight(Node* node);
    void FixInsert(Node* node);
    Node* Clone(Node* node, Node* parent) const;
    void Destroy(Node* node);

public:
    Map();
    Map(const Map& other);
    Map& operator=(const Map& other);
    ~Map();
    void Set(const Key& key, const Value& value);
    const Value* Find(const Key& key) const;
    size_t Size() const;
};

#include "map.tpp"

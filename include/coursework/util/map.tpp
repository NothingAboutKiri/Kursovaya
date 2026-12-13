template <typename Key, typename Value>
Map<Key, Value>::Map()
    : root(nullptr), count(0) {
}

template <typename Key, typename Value>
Map<Key, Value>::Map(const Map& other)
    : root(Clone(other.root, nullptr)), count(other.count) {
}

template <typename Key, typename Value>
Map<Key, Value>& Map<Key, Value>::operator=(const Map& other) {
    if (this != &other) {
        Destroy(root);
        root = Clone(other.root, nullptr);
        count = other.count;
    }
    return *this;
}

template <typename Key, typename Value>
Map<Key, Value>::~Map() {
    Destroy(root);
}

template <typename Key, typename Value>
typename Map<Key, Value>::Node* Map<Key, Value>::Clone(Node* node, Node* parent) const {
    if (node == nullptr) {
        return nullptr;
    }
    Node* copy = new Node{ node->key, node->value, node->color, nullptr, nullptr, parent };
    copy->left = Clone(node->left, copy);
    copy->right = Clone(node->right, copy);
    return copy;
}

template <typename Key, typename Value>
void Map<Key, Value>::Destroy(Node* node) {
    if (node == nullptr) {
        return;
    }
    Destroy(node->left);
    Destroy(node->right);
    delete node;
}

template <typename Key, typename Value>
void Map<Key, Value>::RotateLeft(Node* node) {
    Node* child = node->right;
    node->right = child->left;
    if (child->left != nullptr) {
        child->left->parent = node;
    }
    child->parent = node->parent;
    if (node->parent == nullptr) {
        root = child;
    } else if (node == node->parent->left) {
        node->parent->left = child;
    } else {
        node->parent->right = child;
    }
    child->left = node;
    node->parent = child;
}

template <typename Key, typename Value>
void Map<Key, Value>::RotateRight(Node* node) {
    Node* child = node->left;
    node->left = child->right;
    if (child->right != nullptr) {
        child->right->parent = node;
    }
    child->parent = node->parent;
    if (node->parent == nullptr) {
        root = child;
    } else if (node == node->parent->right) {
        node->parent->right = child;
    } else {
        node->parent->left = child;
    }
    child->right = node;
    node->parent = child;
}

template <typename Key, typename Value>
void Map<Key, Value>::FixInsert(Node* node) {
    while (node->parent != nullptr && node->parent->color == Red) {
        Node* grand = node->parent->parent;
        if (grand == nullptr) {
            break;
        }
        if (node->parent == grand->left) {
            Node* uncle = grand->right;
            if (uncle != nullptr && uncle->color == Red) {
                node->parent->color = Black;
                uncle->color = Black;
                grand->color = Red;
                node = grand;
            } else {
                if (node == node->parent->right) {
                    node = node->parent;
                    RotateLeft(node);
                }
                node->parent->color = Black;
                grand->color = Red;
                RotateRight(grand);
            }
        } else {
            Node* uncle = grand->left;
            if (uncle != nullptr && uncle->color == Red) {
                node->parent->color = Black;
                uncle->color = Black;
                grand->color = Red;
                node = grand;
            } else {
                if (node == node->parent->left) {
                    node = node->parent;
                    RotateRight(node);
                }
                node->parent->color = Black;
                grand->color = Red;
                RotateLeft(grand);
            }
        }
    }
    root->color = Black;
}

template <typename Key, typename Value>
void Map<Key, Value>::Set(const Key& key, const Value& value) {
    Node* parent = nullptr;
    Node* current = root;
    while (current != nullptr) {
        if (key == current->key) {
            current->value = value;
            return;
        }
        parent = current;
        current = key < current->key ? current->left : current->right;
    }
    Node* fresh = new Node{ key, value, Red, nullptr, nullptr, parent };
    if (parent == nullptr) {
        root = fresh;
    } else if (key < parent->key) {
        parent->left = fresh;
    } else {
        parent->right = fresh;
    }
    ++count;
    FixInsert(fresh);
}

template <typename Key, typename Value>
const Value* Map<Key, Value>::Find(const Key& key) const {
    Node* current = root;
    while (current != nullptr) {
        if (key == current->key) {
            return &current->value;
        }
        current = key < current->key ? current->left : current->right;
    }
    return nullptr;
}

template <typename Key, typename Value>
size_t Map<Key, Value>::Size() const {
    return count;
}

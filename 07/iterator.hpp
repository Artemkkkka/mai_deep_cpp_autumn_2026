#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

struct AvlNodeBase {
    AvlNodeBase* left = nullptr;
    AvlNodeBase* right = nullptr;
    AvlNodeBase* parent = nullptr;
    int height = 1;

    static AvlNodeBase* minimum(AvlNodeBase* node) {
        while (node->left != nullptr) {
            node = node->left;
        }
        return node;
    }

    static AvlNodeBase* maximum(AvlNodeBase* node) {
        while (node->right != nullptr) {
            node = node->right;
        }
        return node;
    }

    static AvlNodeBase* next(AvlNodeBase* node) {
        if (node->right != nullptr) {
            return minimum(node->right);
        }
        while (node == node->parent->right) {
            node = node->parent;
        }
        return node->parent;
    }

    static AvlNodeBase* prev(AvlNodeBase* node) {
        if (node->left != nullptr) {
            return maximum(node->left);
        }
        while (node == node->parent->left) {
            node = node->parent;
        }
        return node->parent;
    }
};

template <class Value>
struct AvlNode : AvlNodeBase {
    Value value;

    template <class... Args>
    explicit AvlNode(Args&&... args) : value(std::forward<Args>(args)...) {}
};

template <class Value, bool IsConst>
class AvlIterator {
public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = Value;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<IsConst, const Value*, Value*>;
    using reference = std::conditional_t<IsConst, const Value&, Value&>;

    AvlIterator() = default;

    explicit AvlIterator(AvlNodeBase* node) : node(node) {}

    template <bool OtherConst>
        requires (IsConst && !OtherConst)
    AvlIterator(const AvlIterator<Value, OtherConst>& other) : node(other.base()) {}

    reference operator*() const {
        return static_cast<AvlNode<Value>*>(this->node)->value;
    }

    pointer operator->() const {
        return &(**this);
    }

    AvlIterator& operator++() {
        this->node = AvlNodeBase::next(this->node);
        return *this;
    }

    AvlIterator operator++(int) {
        AvlIterator old = *this;
        ++(*this);
        return old;
    }

    AvlIterator& operator--() {
        this->node = AvlNodeBase::prev(this->node);
        return *this;
    }

    AvlIterator operator--(int) {
        AvlIterator old = *this;
        --(*this);
        return old;
    }

    template <bool OtherConst>
    bool operator==(const AvlIterator<Value, OtherConst>& other) const {
        return this->node == other.base();
    }

    AvlNodeBase* base() const {
        return this->node;
    }

private:
    AvlNodeBase* node = nullptr;
};

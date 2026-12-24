#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <utility>

#include "iterator.hpp"

template <
    class Key,
    class T,
    class Compare = std::less<Key>,
    class Allocator = std::allocator<std::pair<const Key, T>>
>
class avl {
public:
    using value_type = std::pair<const Key, T>;
    using iterator = AvlIterator<value_type, false>;
    using const_iterator = AvlIterator<value_type, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    avl() = default;

    avl(const avl& other) : avl() {
        for (const value_type& value : other) {
            this->insert(value);
        }
    }

    avl(avl&& other) noexcept {
        this->swap(other);
    }

    ~avl() {
        this->clear();
    }

    avl& operator=(const avl& other) {
        if (this != &other) {
            this->clear();
            for (const value_type& value : other) {
                this->insert(value);
            }
        }
        return *this;
    }

    avl& operator=(avl&& other) noexcept {
        if (this != &other) {
            this->clear();
            this->swap(other);
        }
        return *this;
    }

    iterator begin() { return iterator(AvlNodeBase::minimum(&this->header)); }
    const_iterator begin() const { return const_iterator(AvlNodeBase::minimum(this->endNode())); }

    iterator end() { return iterator(&this->header); }
    const_iterator end() const { return const_iterator(this->endNode()); }

    reverse_iterator rbegin() { return reverse_iterator(this->end()); }
    const_reverse_iterator rbegin() const { return const_reverse_iterator(this->end()); }

    reverse_iterator rend() { return reverse_iterator(this->begin()); }
    const_reverse_iterator rend() const { return const_reverse_iterator(this->begin()); }

    bool empty() const {
        return this->nodes_count == 0;
    }

    std::size_t size() const {
        return this->nodes_count;
    }

    int height() const {
        return heightOf(this->header.left);
    }

    T& operator[](const Key& key) {
        iterator it = this->find(key);
        if (it == this->end()) {
            it = this->insert({key, T()}).first;
        }
        return it->second;
    }

    T& at(const Key& key) {
        iterator it = this->find(key);
        if (it == this->end()) {
            throw std::out_of_range("Ключ не найден");
        }
        return it->second;
    }

    const T& at(const Key& key) const {
        const_iterator it = this->find(key);
        if (it == this->end()) {
            throw std::out_of_range("Ключ не найден");
        }
        return it->second;
    }

    iterator find(const Key& key) {
        return iterator(this->findNode(key));
    }

    const_iterator find(const Key& key) const {
        return const_iterator(this->findNode(key));
    }

    bool contains(const Key& key) const {
        return this->findNode(key) != this->endNode();
    }

    std::pair<iterator, bool> insert(const value_type& value) {
        AvlNodeBase* parent = &this->header;
        AvlNodeBase* current = this->header.left;
        bool to_left = true;

        while (current != nullptr) {
            parent = current;
            if (this->comp(value.first, keyOf(current))) {
                to_left = true;
                current = current->left;
            } else if (this->comp(keyOf(current), value.first)) {
                to_left = false;
                current = current->right;
            } else {
                return {iterator(current), false};
            }
        }

        AvlNodeBase* node = this->createNode(value);
        node->parent = parent;
        if (to_left) {
            parent->left = node;
        } else {
            parent->right = node;
        }
        ++this->nodes_count;
        this->rebalance(parent);
        return {iterator(node), true};
    }

    iterator erase(iterator pos) {
        AvlNodeBase* node = pos.base();
        AvlNodeBase* following = AvlNodeBase::next(node);

        this->unlink(node);
        this->destroyNode(node);
        --this->nodes_count;
        return iterator(following);
    }

    std::size_t erase(const Key& key) {
        iterator it = this->find(key);
        if (it == this->end()) {
            return 0;
        }
        this->erase(it);
        return 1;
    }

    void clear() {
        this->destroyTree(this->header.left);
        this->header.left = nullptr;
        this->nodes_count = 0;
    }

private:
    using Node = AvlNode<value_type>;
    using NodeAllocator = typename std::allocator_traits<Allocator>::template rebind_alloc<Node>;
    using NodeTraits = std::allocator_traits<NodeAllocator>;

    AvlNodeBase* endNode() const {
        return const_cast<AvlNodeBase*>(&this->header);
    }

    void swap(avl& other) noexcept {
        std::swap(this->node_alloc, other.node_alloc);
        std::swap(this->comp, other.comp);
        std::swap(this->header.left, other.header.left);
        std::swap(this->nodes_count, other.nodes_count);

        if (this->header.left != nullptr) {
            this->header.left->parent = &this->header;
        }
        if (other.header.left != nullptr) {
            other.header.left->parent = &other.header;
        }
    }

    static const Key& keyOf(const AvlNodeBase* node) {
        return static_cast<const Node*>(node)->value.first;
    }

    template <class... Args>
    Node* createNode(Args&&... args) {
        Node* node = NodeTraits::allocate(this->node_alloc, 1);
        NodeTraits::construct(this->node_alloc, node, std::forward<Args>(args)...);
        return node;
    }

    void destroyNode(AvlNodeBase* base) {
        Node* node = static_cast<Node*>(base);
        NodeTraits::destroy(this->node_alloc, node);
        NodeTraits::deallocate(this->node_alloc, node, 1);
    }

    void destroyTree(AvlNodeBase* node) {
        if (node == nullptr) {
            return;
        }
        this->destroyTree(node->left);
        this->destroyTree(node->right);
        this->destroyNode(node);
    }

    AvlNodeBase* findNode(const Key& key) const {
        AvlNodeBase* node = this->header.left;
        while (node != nullptr) {
            if (this->comp(key, keyOf(node))) {
                node = node->left;
            } else if (this->comp(keyOf(node), key)) {
                node = node->right;
            } else {
                return node;
            }
        }
        return this->endNode();
    }

    static void replaceChild(AvlNodeBase* parent, AvlNodeBase* old_child, AvlNodeBase* new_child) {
        if (parent->left == old_child) {
            parent->left = new_child;
        } else {
            parent->right = new_child;
        }
        if (new_child != nullptr) {
            new_child->parent = parent;
        }
    }

    void unlink(AvlNodeBase* node) {
        AvlNodeBase* start = node->parent;

        if (node->left == nullptr) {
            replaceChild(node->parent, node, node->right);
        } else if (node->right == nullptr) {
            replaceChild(node->parent, node, node->left);
        } else {
            AvlNodeBase* successor = AvlNodeBase::minimum(node->right);
            start = successor;

            if (successor != node->right) {
                start = successor->parent;
                replaceChild(successor->parent, successor, successor->right);
                successor->right = node->right;
                successor->right->parent = successor;
            }

            successor->left = node->left;
            successor->left->parent = successor;
            successor->height = node->height;
            replaceChild(node->parent, node, successor);
        }

        this->rebalance(start);
    }

    static int heightOf(const AvlNodeBase* node) {
        return node == nullptr ? 0 : node->height;
    }

    static int balanceOf(const AvlNodeBase* node) {
        return heightOf(node->left) - heightOf(node->right);
    }

    static void updateHeight(AvlNodeBase* node) {
        node->height = 1 + std::max(heightOf(node->left), heightOf(node->right));
    }

    static AvlNodeBase* rotateLeft(AvlNodeBase* node) {
        AvlNodeBase* pivot = node->right;

        node->right = pivot->left;
        if (node->right != nullptr) {
            node->right->parent = node;
        }
        replaceChild(node->parent, node, pivot);
        pivot->left = node;
        node->parent = pivot;

        updateHeight(node);
        updateHeight(pivot);
        return pivot;
    }

    static AvlNodeBase* rotateRight(AvlNodeBase* node) {
        AvlNodeBase* pivot = node->left;

        node->left = pivot->right;
        if (node->left != nullptr) {
            node->left->parent = node;
        }
        replaceChild(node->parent, node, pivot);
        pivot->right = node;
        node->parent = pivot;

        updateHeight(node);
        updateHeight(pivot);
        return pivot;
    }

    void rebalance(AvlNodeBase* node) {
        while (node != &this->header) {
            updateHeight(node);
            int balance = balanceOf(node);

            if (balance > 1) {
                if (balanceOf(node->left) < 0) {
                    rotateLeft(node->left);
                }
                node = rotateRight(node);
            } else if (balance < -1) {
                if (balanceOf(node->right) > 0) {
                    rotateRight(node->right);
                }
                node = rotateLeft(node);
            }
            node = node->parent;
        }
    }

    NodeAllocator node_alloc;
    Compare comp;
    AvlNodeBase header;
    std::size_t nodes_count = 0;
};

#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
    struct Node {
        T data;
        Node* left;
        Node* right;
        int npl; // null path length

        Node(const T& d) : data(d), left(nullptr), right(nullptr), npl(1) {}
    };

    Node* root_;
    size_t size_;
    Compare cmp_;

    // Get null path length
    int getNpl(Node* node) const {
        return node ? node->npl : 0;
    }

    // Update npl based on children
    void updateNpl(Node* node) {
        if (node) {
            node->npl = 1 + (getNpl(node->right) < getNpl(node->left) ? getNpl(node->right) : getNpl(node->left));
        }
    }

    // Deep copy a tree
    Node* copyTree(Node* node) const {
        if (!node) return nullptr;
        Node* newNode = new Node(node->data);
        newNode->npl = node->npl;
        newNode->left = copyTree(node->left);
        newNode->right = copyTree(node->right);
        return newNode;
    }

    // Delete a tree
    void deleteTree(Node* node) {
        if (node) {
            deleteTree(node->left);
            deleteTree(node->right);
            delete node;
        }
    }

    // Merge two trees - may throw if cmp_ throws
    // Returns the merged tree
    // This is the basic merge without exception handling
    Node* mergeRaw(Node* a, Node* b) {
        if (!a) return b;
        if (!b) return a;

        // Ensure a is the root with larger or equal value (max-heap)
        if (cmp_(a->data, b->data)) {
            // a < b, so swap
            Node* temp = a;
            a = b;
            b = temp;
        }

        // Merge b with a's right subtree
        a->right = mergeRaw(a->right, b);

        // Maintain leftist property: left npl >= right npl
        if (getNpl(a->left) < getNpl(a->right)) {
            Node* temp = a->left;
            a->left = a->right;
            a->right = temp;
        }

        updateNpl(a);
        return a;
    }

    // Merge with exception handling for push operation
    // If exception occurs, original tree 'a' is preserved
    Node* mergeForPush(Node* a, Node* newNode) {
        if (!a) return newNode;
        if (!newNode) return a;

        bool needSwap = false;
        try {
            needSwap = cmp_(a->data, newNode->data);
        } catch (...) {
            delete newNode;
            throw;
        }

        if (needSwap) {
            Node* temp = a;
            a = newNode;
            newNode = temp;
        }

        try {
            a->right = mergeForPush(a->right, newNode);
        } catch (...) {
            // Restore a->right to nullptr? No, mergeForPush should have restored it
            throw;
        }

        // Maintain leftist property
        if (getNpl(a->left) < getNpl(a->right)) {
            Node* temp = a->left;
            a->left = a->right;
            a->right = temp;
        }

        updateNpl(a);
        return a;
    }

public:
    /**
     * @brief default constructor
     */
    priority_queue() : root_(nullptr), size_(0) {}

    /**
     * @brief copy constructor
     * @param other the priority_queue to be copied
     */
    priority_queue(const priority_queue &other) : root_(copyTree(other.root_)), size_(other.size_) {}

    /**
     * @brief deconstructor
     */
    ~priority_queue() {
        deleteTree(root_);
    }

    /**
     * @brief Assignment operator
     * @param other the priority_queue to be assigned from
     * @return a reference to this priority_queue after assignment
     */
    priority_queue &operator=(const priority_queue &other) {
        if (this == &other) return *this;

        Node* newRoot = copyTree(other.root_);
        deleteTree(root_);
        root_ = newRoot;
        size_ = other.size_;
        return *this;
    }

    /**
     * @brief get the top element of the priority queue.
     * @return a reference of the top element.
     * @throws container_is_empty if empty() returns true
     */
    const T & top() const {
        if (empty()) throw container_is_empty();
        return root_->data;
    }

    /**
     * @brief push new element to the priority queue.
     * @param e the element to be pushed
     */
    void push(const T &e) {
        Node* newNode = new Node(e);

        try {
            root_ = mergeForPush(root_, newNode);
            size_++;
        } catch (...) {
            // mergeForPush should handle cleanup
            throw runtime_error();
        }
    }

    /**
     * @brief delete the top element from the priority queue.
     * @throws container_is_empty if empty() returns true
     */
    void pop() {
        if (empty()) throw container_is_empty();

        Node* oldRoot = root_;
        Node* left = root_->left;
        Node* right = root_->right;

        try {
            root_ = mergeRaw(left, right);
            delete oldRoot;
            size_--;
        } catch (...) {
            // Restore the original tree
            oldRoot->left = left;
            oldRoot->right = right;
            root_ = oldRoot;
            throw runtime_error();
        }
    }

    /**
     * @brief return the number of elements in the priority queue.
     * @return the number of elements.
     */
    size_t size() const {
        return size_;
    }

    /**
     * @brief check if the container is empty.
     * @return true if it is empty, false otherwise.
     */
    bool empty() const {
        return size_ == 0;
    }

    /**
     * @brief merge another priority_queue into this one.
     * The other priority_queue will be cleared after merging.
     * The complexity is at most O(logn).
     * @param other the priority_queue to be merged.
     */
    void merge(priority_queue &other) {
        if (this == &other) return;

        Node* myRoot = root_;
        Node* otherRoot = other.root_;
        size_t mySize = size_;
        size_t otherSize = other.size_;

        try {
            root_ = mergeRaw(root_, other.root_);
            size_ = size_ + other.size_;
            other.root_ = nullptr;
            other.size_ = 0;
        } catch (...) {
            // Restore both queues
            root_ = myRoot;
            other.root_ = otherRoot;
            size_ = mySize;
            other.size_ = otherSize;
            throw runtime_error();
        }
    }
};

}

#endif

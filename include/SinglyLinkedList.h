#ifndef SINGLY_LINKED_LIST_H
#define SINGLY_LINKED_LIST_H

#include <cstddef>
#include <iostream>
#include <stdexcept>

template <typename T>
class SinglyLinkedList {
public:
    struct Node {
        T data;
        Node* next;

        explicit Node(const T& value) : data(value), next(nullptr) {}
    };

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

public:
    SinglyLinkedList() = default;

    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    ~SinglyLinkedList() { clear(); }

    std::size_t size() const noexcept { return size_; }
    bool isEmpty() const noexcept { return head_ == nullptr; }
    bool empty() const noexcept { return head_ == nullptr; }
    static constexpr std::size_t nodeSize() noexcept { return sizeof(Node); }

    Node* head() noexcept { return head_; }
    const Node* head() const noexcept { return head_; }

    Node* nodeAt(std::size_t pos) {
        if (pos >= size_) return nullptr;
        Node* current = head_;
        for (std::size_t i = 0; i < pos; ++i) current = current->next;
        return current;
    }

    const Node* nodeAt(std::size_t pos) const {
        if (pos >= size_) return nullptr;
        const Node* current = head_;
        for (std::size_t i = 0; i < pos; ++i) current = current->next;
        return current;
    }

    bool insertAfter(Node* previous, const T& value) {
        if (previous == nullptr) return false;
        Node* node = new Node(value);
        node->next = previous->next;
        previous->next = node;
        if (previous == tail_) tail_ = node;
        ++size_;
        return true;
    }

    bool eraseAfter(Node* previous) {
        if (previous == nullptr || previous->next == nullptr) return false;
        Node* target = previous->next;
        previous->next = target->next;
        if (target == tail_) tail_ = previous;
        delete target;
        --size_;
        return true;
    }

    bool pushFront(const T& value) {
        Node* node = new Node(value);
        node->next = head_;
        head_ = node;
        if (tail_ == nullptr) tail_ = node;
        ++size_;
        return true;
    }

    bool pushBack(const T& value) {
        Node* node = new Node(value);
        if (tail_ == nullptr) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
        return true;
    }

    bool insertAt(std::size_t pos, const T& value) {
        if (pos > size_) return false;
        if (pos == 0) return pushFront(value);
        if (pos == size_) return pushBack(value);

        Node* previous = head_;
        for (std::size_t i = 0; i < pos - 1; ++i)
            previous = previous->next;

        Node* node = new Node(value);
        node->next = previous->next;
        previous->next = node;
        ++size_;
        return true;
    }

    bool popFront() {
        if (isEmpty()) return false;
        Node* oldHead = head_;
        head_ = head_->next;
        delete oldHead;
        --size_;
        if (head_ == nullptr) tail_ = nullptr;
        return true;
    }

    bool popBack() {
        if (isEmpty()) return false;
        if (head_ == tail_) {
            delete head_;
            head_ = tail_ = nullptr;
            size_ = 0;
            return true;
        }

        Node* previous = head_;
        while (previous->next != tail_)
            previous = previous->next;

        delete tail_;
        tail_ = previous;
        tail_->next = nullptr;
        --size_;
        return true;
    }

    bool eraseAt(std::size_t pos) {
        if (pos >= size_) return false;
        if (pos == 0) return popFront();
        if (pos == size_ - 1) return popBack();

        Node* previous = head_;
        for (std::size_t i = 0; i < pos - 1; ++i)
            previous = previous->next;

        Node* target = previous->next;
        previous->next = target->next;
        delete target;
        --size_;
        return true;
    }

    int search(const T& value) const {
        Node* current = head_;
        std::size_t index = 0;
        while (current != nullptr) {
            if (current->data == value) return static_cast<int>(index);
            current = current->next;
            ++index;
        }
        return -1;
    }

    T& getAt(std::size_t pos) {
        if (pos >= size_) throw std::out_of_range("SinglyLinkedList: index out of range");
        Node* current = head_;
        for (std::size_t i = 0; i < pos; ++i) current = current->next;
        return current->data;
    }

    const T& getAt(std::size_t pos) const {
        if (pos >= size_) throw std::out_of_range("SinglyLinkedList: index out of range");
        const Node* current = head_;
        for (std::size_t i = 0; i < pos; ++i) current = current->next;
        return current->data;
    }

    void display(std::ostream& os = std::cout) const {
        os << "[";
        const Node* current = head_;
        while (current != nullptr) {
            os << current->data;
            if (current->next != nullptr) os << ", ";
            current = current->next;
        }
        os << "]";
    }

    void clear() noexcept {
        while (head_ != nullptr) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }
};

#endif

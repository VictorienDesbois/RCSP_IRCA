#pragma once
#include <iostream>
#include <vector>
#include <cassert>
#include <memory>
#define LOG_DEBUG(s) std::cerr << "DEBUG: " << s << "\n"
#define LOG_INFO(s) std::cerr << "INFO: " << s << "\n"
#define LOG_WARNING(s) std::cerr << "WARNING: " << s << "\n"
#define LOG_ERROR(s) std::cerr << "ERROR: " << s << "\n"


extern size_t comparison_counter;

/**
 * Types
 */

using Cost = int32_t;
using CostPtr = std::shared_ptr<Cost>;
using CostRow = std::shared_ptr<Cost[]>;
using CostArray = Cost**;

static const Cost COST_MIN = INT32_MIN;
static const Cost COST_MAX = INT32_MAX;

using VertexId = uint32_t;
using VertexIdArray = VertexId*;
static const VertexId MAX_STATE_ID = UINT32_MAX;


/**
 * Int vectors utils
 */

/**
 * @param vec_1
 * @param vec_2
 * @return true if all components 
 * ``vec_1[i]`` are less or equal to ``vec_2[i]``.
 */
bool vec_less_or_equal (
    const std::vector<int> &vec_1, 
    const std::vector<int> &vec_2);

/**
 * @brief vec_1 and vec_2 have the same size
 * 
 * @param vec_1
 * @param vec_2
 * @return a vector r of integer such that 
 * ``r[i] = vec_1[i] + vec_2[i]`` for all i
 */
std::vector<int> vec_add (
    const std::vector<int> &vec_1, 
    const std::vector<int> &vec_2);

/**
 * @param vec_1
 * @param vec_2
 * @param lower_bound 
 * 
 * @return add two vectors such that the resulting vector r has the
 * following values for all i:
 * ``r[i] = max(lower_bound[i], vec_1[i] + vec_2[i])``
 */
std::vector<int> vec_add_max(
    const std::vector<int> &vec_1, 
    const std::vector<int> &vec_2, 
    const std::vector<int> &lower_bound);


/**
 * Linked list
 */

template<class T>
struct Node;

template<class T>
using NodePtr = std::shared_ptr<Node<T>>;

template<class T>
struct Node {
    T value;
    NodePtr<T> next = nullptr;
};

template<class T>
class LinkedList {
public:
    LinkedList();
    
    /**
     * methods
     */
    void push_front(NodePtr<T> e);

    void push_back(NodePtr<T> e);

    void push_after(NodePtr<T> e, NodePtr<T> new_e);

    void pop_after(NodePtr<T> e);

    void pop_front();

    void pop_back();

    void reverse();

    /**
     * setters
     */
    void set_head(NodePtr<T> e);

    void set_tail(NodePtr<T> e);

    void set_prev_back(NodePtr<T> e);

    void set_size(size_t size);

    /**
     * getters
     */
    NodePtr<T> get_front();

    NodePtr<T> get_back();

    NodePtr<T> get_prev_back();

    size_t get_size();

    size_t get_memory_consumption();

    /**
     * operator
     */
    LinkedList<T>& operator=(LinkedList<T>& other);

private:
    NodePtr<T> _head = nullptr;
    NodePtr<T> _tail = nullptr;
    NodePtr<T> _tail_prev = nullptr;
    size_t _size = 0;
};



/**
 * Linked list Implementation
 */

template <class T>
LinkedList<T>::LinkedList()
    : _head(nullptr), _tail(nullptr), _tail_prev(nullptr), _size(0)
{}


template <class T>
void LinkedList<T>::push_front(NodePtr<T> e) {
    if (!e) return;

    e->next = _head;
    _head = e;

    if (_size == 0)
        _tail = e;

    ++_size;
}


template <class T>
void LinkedList<T>::push_back(NodePtr<T> e) {
    if (!e) return;

    e->next = nullptr;

    if (!_head) {
        _head = _tail = e;
        _tail_prev = nullptr;
    } else {
        _tail_prev = _tail;
        _tail->next = e;
        _tail = e;
    }

    ++_size;
}


template <class T>
void LinkedList<T>::push_after(NodePtr<T> e, NodePtr<T> new_e) {
    if (!new_e) return;

    if (!e) {
        push_front(new_e);
        return;
    }

    new_e->next = e->next;
    e->next = new_e;

    if (_tail == e) {
        _tail_prev = e;
        _tail = new_e;
    }

    ++_size;
}


template <class T>
void LinkedList<T>::pop_after(NodePtr<T> e) {
    if (!e) {
        pop_front();
        return;
    }

    if (!e->next) return;

    NodePtr<T> victim = e->next;
    e->next = victim->next;

    if (_tail == victim) {
        _tail = e;
        _tail_prev = nullptr;
    }

    victim->next = nullptr;
    --_size;
}


template <class T>
void LinkedList<T>::pop_front() {
    if (!_head) return;

    _head = _head->next;
    --_size;

    if (_size == 0) {
        _tail = nullptr;
        _tail_prev = nullptr;
    }
}


template <class T>
void LinkedList<T>::pop_back() {
    // NOTE: relies on tail_prev_

    if (_size == 0) return;

    if (_size == 1) {
        _head = _tail = _tail_prev = nullptr;
        _size = 0;
        return;
    }

    _tail = _tail_prev;
    if (_tail)
        _tail->next = nullptr;

    _tail_prev = nullptr;
    --_size;
}


template <class T>
void LinkedList<T>::reverse()
{
    NodePtr<T> pred = nullptr;
    NodePtr<T> curr = _head;

    _tail = _head;
    _tail_prev = nullptr;

    while (curr) {
        NodePtr<T> succ = curr->next;
        curr->next = pred;
        pred = curr;
        curr = succ;
    }

    _head = pred;
}


// Setters
template <class T>
void LinkedList<T>::set_head(NodePtr<T> e) {
    _head = e;
}

template <class T>
void LinkedList<T>::set_tail(NodePtr<T> e) {
    _tail = e;
}

template <class T>
void LinkedList<T>::set_prev_back(NodePtr<T> e) {
    _tail_prev = e;
}

template <class T>
void LinkedList<T>::set_size(size_t size) {
    _size = size;
}


// Getters
template <class T>
NodePtr<T> LinkedList<T>::get_front() {
    return _head;
}

template <class T>
NodePtr<T> LinkedList<T>::get_back() {
    return _tail;
}

template <class T>
NodePtr<T> LinkedList<T>::get_prev_back() {
    return _tail_prev;
}

template <class T>
size_t LinkedList<T>::get_size() {
    return _size;
}

template <class T>
size_t LinkedList<T>::get_memory_consumption() {
    return _size * sizeof(Node<T>) * 2;
}


// Operator
template <class T>
LinkedList<T>& LinkedList<T>::operator=(LinkedList<T>& other) {
    if (this == &other) return *this;

    _head = other._head;
    _tail = other._tail;
    _tail_prev = other._tail_prev;
    _size = other._size;

    return *this;
}

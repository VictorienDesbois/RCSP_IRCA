#pragma once
#include <cassert>
#include <iostream>
#include <memory>
#include "label.hpp"
#include "utils.hpp"



class HeapPriorityQueue {
public:
    HeapPriorityQueue(
        uint size,
        CostArray cost_array,
        VertexId num_nodes
    );
    
    ~HeapPriorityQueue();

    /**
     * main methods.
     */
    void clear();
    void push(VertexId vertex);
    VertexId pop();

    /**
     * utils
     */
    size_t size() const;
    bool contains(VertexId vertex);

    /**
     * @brief Updates the position of an element whose key has decreased.
     * After the cost of `vertex` becomes smaller, this method restores the heap
     * property by moving the element up if needed.
     *
     * @param vertex vertex whose priority was decreased.
     */
    void decrease_key(VertexId vertex);

    /**
     * @brief Updates the position of an element whose key has increased.
     * After the cost of `vertex` becomes smaller, this method restores the heap
     * property by moving the element down if needed.
     * 
     * @param vertex vertex whose priority was decreased.
     */
    void increase_key(VertexId vertex);

    /**
     * @note the queue must not be empty
     * 
     * @return the vertex with the highest priority without removing it
     */
    VertexId peek();

    /**
     * @return the cost array
     */
    CostArray get_cost_array() const;

    /**
     * @param cost_index the new cost index
     * 
     * @note _cost_array may be multi dimensional and may contains more than one type of cost
     * (one per disposable resource for instance)
     */
    void set_cost_index(size_t cost_index);

    /**
     * @param cost_array an array that associate a vertex v to its cost.
     */
    void set_cost_array(CostArray cost_array);

private:
    uint _init_size;
    uint _max_size;
    uint _queue_size;
    std::unique_ptr<uint[]> _priority;
    std::unique_ptr<VertexId[]> _elements;
    CostArray _costs;
    size_t _cost_idx;

    void sift_up(uint index);

    void sift_down(uint index);

    void resize(size_t new_size);

    inline void swap(uint id1, uint id2);
};



using LinkedListArray = LinkedList<LabelPtr>*;

LinkedListArray allocate_llist_array(size_t size);

class BucketPriorityQueue {
/**
 * Cyclic Bucket Priority Queue with Last In First Out (LIFO) strategy
 * from https://bitbucket.org/s-ahmadi/multiobj/src/main/src/util/pqueue_label_bucket.h 
 * by Saman Ahmadi
 */
public:

    BucketPriorityQueue(
        uint bucket_size,
        Cost f_min,
        Cost max_delta_f
    );

    ~BucketPriorityQueue();
    
    /**
     * main methods
     */
    void clear();
    void push(LabelPtr l);
    LabelPtr pop();
    
    /**
     * utils
     */
    size_t size();
    void resize(size_t new_size);
    size_t get_memory_consumption();

    /**
     * @brief update the range of the queue: a label id is set by
     * ``(f - f_min) / bucket_size`` which select the corresponding bucket to
     * insert the label. 
     * 
     * @param fmin new minimal cost of the bucket priority queue
     */
    void range_update(Cost fmin);
    
    /** 
     * @return the label pointer that has a minimal f value
     */
    LabelPtr peek();

    /**
     * @return the minimal f value if there is an element in the queue, 
     * else return ``COST_MAX``.
     */
    Cost peek_f();

    /**
     * @return the minimal f value
     */
    Cost current_f();

private:
    uint _initsize;
    uint _max_cursor;
    uint _queue_size;
    uint _cursor;
    Cost _f_min;
    uint _offset;
    uint _bucket_size;
    uint _min_label_cursor = UINT_MAX;
    LinkedListArray _bucket_list; // TODO: add a linked list of labels
};
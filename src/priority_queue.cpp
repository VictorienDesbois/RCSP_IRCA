#include "priority_queue.hpp"


/**
 * Binary Heap Priority Queue
 */

HeapPriorityQueue::HeapPriorityQueue(
    uint size = 1024,
    CostArray cost_array = 0,
    VertexId num_nodes = 0
):  _init_size(size),
    _max_size(size),
    _queue_size(0),
    _priority(std::make_unique<uint[]>(num_nodes)),
    _elements(std::make_unique<VertexId[]>(size)),
    _costs(cost_array),
    _cost_idx(0)
{}

HeapPriorityQueue::~HeapPriorityQueue() = default;

void HeapPriorityQueue::clear() {
    _queue_size = 0;
}

void HeapPriorityQueue::decrease_key(VertexId vertex) {
    sift_up(_priority[vertex]);
}

void HeapPriorityQueue::increase_key(VertexId vertex) {
    sift_down(_priority[vertex]);
}

void HeapPriorityQueue::push(VertexId vertex) {
    if (_queue_size + 1 > _max_size) {
        resize(_max_size * 2);
    }

    uint idx = _queue_size;
    _elements[idx] = vertex;
    _priority[vertex] = idx;
    ++_queue_size;

    sift_up(idx);
}

VertexId HeapPriorityQueue::pop() {
    if (_queue_size == 0) {
        return MAX_STATE_ID;
    }

    VertexId top = _elements[0];
    --_queue_size;
    
    if (_queue_size > 0) {
        _elements[0] = _elements[_queue_size];
        _priority[_elements[0]] = 0;
        sift_down(0);
    }

    return top;
}

bool HeapPriorityQueue::contains(VertexId vertex) {
    uint idx = _priority[vertex];
    return idx < _queue_size && _elements[idx] == vertex;
}

VertexId HeapPriorityQueue::peek() {
    return _queue_size > 0 ? _elements[0] : MAX_STATE_ID;
}

size_t HeapPriorityQueue::size() const {
    return _queue_size;
}

CostArray HeapPriorityQueue::get_cost_array() const {
    return _costs;
}

void HeapPriorityQueue::set_cost_array(CostArray cost_array) {
    _costs = cost_array;
}

void HeapPriorityQueue::set_cost_index(size_t cost_index) {
    _cost_idx = cost_index;
}

void HeapPriorityQueue::sift_up(uint index) {
    while (index > 0) {
        uint parent = (index - 1) >> 1;

        if (_costs[_elements[index]][_cost_idx] <
            _costs[_elements[parent]][_cost_idx]) {
            swap(index, parent);
            index = parent;
        } else {
            break;
        }
    }
}

void HeapPriorityQueue::sift_down(uint index) {
    uint first_leaf = _queue_size >> 1;

    while (index < first_leaf) {
        uint left = (index << 1) + 1;
        uint right = left + 1;
        uint best = left;

        if (right < _queue_size &&
            _costs[_elements[right]][_cost_idx] <
            _costs[_elements[left]][_cost_idx]) {
            best = right;
        }

        if (_costs[_elements[best]][_cost_idx] <
            _costs[_elements[index]][_cost_idx]) {
            swap(index, best);
            index = best;
        } else {
            break;
        }
    }
}

void HeapPriorityQueue::resize(size_t new_size) {
    auto new_elements = std::make_unique<VertexId[]>(new_size);

    for (uint i = 0; i < _queue_size; ++i)
        new_elements[i] = _elements[i];

    _elements.swap(new_elements);
    _max_size = new_size;
}

inline void HeapPriorityQueue::swap(uint i, uint j) {
    VertexId tmp = _elements[i];
    _elements[i] = _elements[j];
    _elements[j] = tmp;

    _priority[_elements[i]] = i;
    _priority[_elements[j]] = j;
}



/**
 * Bucket Priority Queue
 */


LinkedListArray allocate_llist_array(size_t size) {
    return new LinkedList<LabelPtr>[size]();
}

BucketPriorityQueue::BucketPriorityQueue(
    uint bucket_size,
    Cost f_min,
    Cost max_delta_f
) :
    _max_cursor(max_delta_f+1), // TODO: is it the right fix?
    _queue_size(0), 
    _cursor(0), 
    _f_min(f_min), 
    _offset(0),
    _bucket_size(bucket_size)
{
    _bucket_list = allocate_llist_array(max_delta_f+1);
}


BucketPriorityQueue::~BucketPriorityQueue() {
    delete [] _bucket_list;
}


void BucketPriorityQueue::range_update(Cost f_min) {
    _f_min = f_min; 
}


void BucketPriorityQueue::clear() {
    _queue_size = 0;
    _max_cursor = 1;
    delete [] _bucket_list;
    _bucket_list = allocate_llist_array(1);
    _cursor = 0;
}


void BucketPriorityQueue::push(LabelPtr l) {
    uint id = ((l->estimate_remaining_cost + l->cost) - _f_min) / _bucket_size;
    uint cyclic_id = (id + _offset) % (_max_cursor);
    
    Node<LabelPtr> n = {
        l,
        _bucket_list[cyclic_id].get_front()    
    };
    NodePtr<LabelPtr> n_ptr = std::make_shared<Node<LabelPtr>>(n);
    
    _bucket_list[cyclic_id].push_front(n_ptr);
    _queue_size++;

    return;
}


LabelPtr BucketPriorityQueue::pop() {
    assert(_queue_size > 0 && "The queue is empty.");

    LabelPtr e_to_pop = peek();
    _bucket_list[_cursor % _max_cursor].pop_front();
    _queue_size--;

    return e_to_pop;
}


LabelPtr BucketPriorityQueue::peek() {
    assert(_queue_size > 0 && "The queue is empty.");

    while (_bucket_list[_cursor % _max_cursor].get_front() == nullptr) {
        _cursor++;
        _offset++;
        _f_min += _bucket_size; // TODO: modify later to take in account interval of float 
    }

    return _bucket_list[_cursor % _max_cursor].get_front()->value;
}


Cost BucketPriorityQueue::peek_f() {
    LabelPtr ans = peek();

    if (ans != nullptr) {
        return _f_min;
    }

    return COST_MAX;
}


Cost BucketPriorityQueue::current_f() {
    return _f_min;
}


size_t BucketPriorityQueue::size() {
    return _queue_size;
}


void BucketPriorityQueue::resize(size_t new_size) {
    if (new_size <= _max_cursor) return;

    LinkedListArray temp_elem = allocate_llist_array(new_size);

    for (uint i = 0; i < _max_cursor; i++) {
        temp_elem[i] = _bucket_list[(i + _offset) % _max_cursor];
    }

    delete [] _bucket_list;
    _bucket_list = temp_elem;
    _max_cursor = new_size;
}


size_t BucketPriorityQueue::get_memory_consumption() {
    return _max_cursor * sizeof(LabelPtr) + sizeof(*this);
}
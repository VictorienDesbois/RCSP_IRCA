#pragma once
#include <unordered_map>
#include "label.hpp"


extern size_t label_collection_visit;
extern size_t number_of_removal;

class Labels {

public:
    Labels(VertexId vertex);
    
    /**
     * @brief check if the label extracted from the priority queue 
     * is dominated by some other labels already visited
     * 
     * @param l current label extracted from the priority queue
     * @return true if label l is dominated
     */
    bool is_label_dominated(LabelPtr l); // with optim
    bool hash_is_label_dominated(LabelPtr l); // with optim and hashmap
    bool is_label_dominated_no_optim(LabelPtr l); // without optim
    
    /**
     * @brief remove the dominated labels and insert the current label l if necessary
     */
    void clean_and_insert(); // with optim
    void hash_clean_and_insert(); // with optim and hashmap
    void clean_and_insert_no_optim(); // without optim
    
    std::vector<int> current_path;

private:
    VertexId _vertex;
    size_t _waiter_id;
    LabelPtr _waiter;
    uint _to_remove_counter;
    uint _removal_threshold;
    // if there is 0 non disposable resources use a simple vector.
    std::vector<LabelPtr> _label_collection;
    // else use an hashmap for equality testing on the non disposable
    // resource accumulation.
    std::unordered_map<ResourceList, std::vector<LabelPtr>, ResourceList_hash> _label_map; 

    /**
     * @brief if a label need to be removed then set the flag ``to_remove`` to true 
     * (increase the ``_to_remove_counter`` each time).
     * insert the ``_waiter`` label pointer inside the label collection.
     * Use the cleanup function each time ``_to_remove_counter >= _removal_threshold`` 
     * 
     * @param label_collection a vector a label pointer
     */
    void _clean_and_insert_optim(std::vector<LabelPtr> &label_collection);

    /**
     * @param l a label pointer
     * 
     * @return used in the context of ``label_map`` implementation. 
     * Return the non disposable resource vector corresponding to the id
     * of the label ``l`` in the map.
     */
    ResourceList _get_label_list_from_nd_resources(LabelPtr l);

    /**
     * @brief remove in one pass all the label pointers ``l`` with
     * ``l.to_remove = true``.
     */
    void _clean_up();

    /**
     * @param l1 a label pointer
     * @param l2 a label pointer
     * 
     * @return true if the vector of disposable resources of l1 is lexicographically
     * lesser than the vector of disposable resources of l2
     */
    bool _lex_less(LabelPtr l1, LabelPtr l2);

    /**
     * @return true if _waiter is not the null pointer
     */
    bool _is_there_a_waiter();
};
#include "label_collection.hpp"


Labels::Labels(VertexId vertex):
    _vertex(vertex),
    _waiter_id(0),
    _waiter(nullptr),
    _to_remove_counter(0),
    _removal_threshold(100)
{}



/**
 * Utils
 */

void Labels::_clean_up() {
    size_t write_id = 0;
    for (size_t i = 0; i < _label_collection.size(); i++) {
        if (!_label_collection[i]->to_remove) {
            _label_collection[write_id] = _label_collection[i]; 
            write_id++;
        }
    }
    _label_collection.resize(write_id);
}




bool Labels::_is_there_a_waiter() {
    return _waiter != nullptr;
}




bool Labels::_lex_less(LabelPtr l1, LabelPtr l2) {
    for (size_t i = 0; i < l1->disp_resource_acc.size(); i++) {
        if (l1->disp_resource_acc[i] < l2->disp_resource_acc[i]) {
            return true;
        } else if (l1->disp_resource_acc[i] > l2->disp_resource_acc[i]) {
            return false;
        }
    }

    return false;
}




ResourceList Labels::_get_label_list_from_nd_resources(
    LabelPtr l
) {
    ResourceList nd_resources = l->resource_acc;
    std::vector<LabelPtr> label_list;

    if (_label_map.find(nd_resources) != _label_map.end()) { 
        // if nd_resources is in label_map
        label_list = _label_map[nd_resources];
    } else {
        _label_map[nd_resources] = label_list;
    }

    return nd_resources;
}




void Labels::_clean_and_insert_optim(std::vector<LabelPtr> &label_collection) {
    if (_waiter == nullptr) {
        return;
    }

    size_t id_to_insert = label_collection.size();
    bool inserted = false;
    label_collection.resize(label_collection.size() + 1);

    if (label_collection.size() == 1) {
        label_collection[0] = _waiter;
        _waiter = nullptr;
        return;
    }

    for (size_t i = _waiter_id; i < label_collection.size()-1; i++) {
        if (label_collection[i]->to_remove) {
            continue;
        } else if (
            !inserted &&
            vec_less_or_equal(
            _waiter->disp_resource_acc,
            label_collection[i]->disp_resource_acc) 
        ) {
            label_collection[i]->to_remove = true;
            _to_remove_counter++;
            
        } else if (_lex_less(_waiter, label_collection[i])) {
            id_to_insert = i;
            break;
        }
    }

    LabelPtr temp = nullptr;
    LabelPtr temp_1 = nullptr;

    for (size_t i = id_to_insert; i < label_collection.size()-1; i++) {
        if (label_collection[i]->to_remove) {
            continue;
        } else {
            if (!inserted) {
                temp = label_collection[i];
                label_collection[i] = _waiter;
            } else {
                temp_1 = label_collection[i]; 
                label_collection[i] = temp;
                temp  = temp_1;
            }
            
            id_to_insert = i;
            inserted = true;
        }
    }
    
    if (temp == nullptr) {
        label_collection[label_collection.size()-1] = _waiter;
    } else {
        label_collection[label_collection.size()-1] = temp;
    }

    if (_to_remove_counter >= _removal_threshold) {
        _to_remove_counter = 0;
        _clean_up();
    }
    
    _waiter = nullptr;   
}


/**
 * Implementation with unordered map.
 */

bool Labels::hash_is_label_dominated(LabelPtr l) {
    _waiter_id = 0;
    ResourceList nd_id = _get_label_list_from_nd_resources(l);
    std::vector<LabelPtr> label_collection = _label_map[nd_id];

    for (size_t i = 0; i < label_collection.size(); i++) {
        
        assert(label_collection[i] != nullptr);

        if (label_collection[i]->to_remove) {
            continue;
        } else if (vec_less_or_equal(
            label_collection[i]->disp_resource_acc, 
            l->disp_resource_acc)
        ) {
            const size_t nb_resource = l->resource_acc.size();

            if (nb_resource == 0) {
                return true;
            }

            bool is_dominated = true;

            if (is_dominated) {
                return true;
            }
        } else if (
            label_collection[i]->disp_resource_acc[0] <
            l->disp_resource_acc[0]
        ) {
            _waiter_id = i;
        } else if (
            l->disp_resource_acc[0] < 
            label_collection[i]->disp_resource_acc[0]
        ) {
            _waiter = l;
            return false;
        }
    }

    _waiter = l;

    return false;
}




void Labels::hash_clean_and_insert() {
    ResourceList nd_id = _get_label_list_from_nd_resources(_waiter);
    _clean_and_insert_optim(_label_map[nd_id]);
}



/**
 * With lex order optimizations.
 */

bool Labels::is_label_dominated(LabelPtr l) {

    _waiter_id = 0;

    for (size_t i = 0; i < _label_collection.size(); i++) {
        
        assert(_label_collection[i] != nullptr);

        if (_label_collection[i]->to_remove) {
            continue;
        } else if (vec_less_or_equal(
            _label_collection[i]->disp_resource_acc, 
            l->disp_resource_acc)
        ) {
            const size_t nb_resource = l->resource_acc.size();

            if (nb_resource == 0) {
                return true;
            } 

            bool is_dominated = true;

            for (size_t j = 0; j < nb_resource; j++) {
                if (_label_collection[i]->resource_acc[j] != l->resource_acc[j]) {
                    is_dominated = false;
                    break;
                }
            }

            if (is_dominated) {
                return true;
            }
        } else if (
            _label_collection[i]->disp_resource_acc[0] <
            l->disp_resource_acc[0]
        ) {
            _waiter_id = i;
        } else if (
            l->disp_resource_acc[0] < 
            _label_collection[i]->disp_resource_acc[0]
        ) {
            _waiter = l;
            return false;
        }
    }

    _waiter = l;

    return false;
}




void Labels::clean_and_insert() {
    _clean_and_insert_optim(_label_collection);
}


/**
 * Without lex order optimizations
 * (old implementation)
 */

bool Labels::is_label_dominated_no_optim(LabelPtr l) {
    
    _waiter_id = 0;

    for (size_t i = 0; i < _label_collection.size(); i++) {
        
        assert(_label_collection[i] != nullptr);

        if (_label_collection[i]->to_remove) {
            continue;
        } else if (vec_less_or_equal(
            _label_collection[i]->disp_resource_acc, 
            l->disp_resource_acc)
        ) {
            const size_t nb_resource = l->resource_acc.size();

            if (nb_resource == 0) {
                return true;
            } 

            bool is_dominated = true;

            for (size_t j = 0; j < nb_resource; j++) {
                if (_label_collection[i]->resource_acc[j] != l->resource_acc[j]) {
                    is_dominated = false;
                }
            }

            if (is_dominated) {
                return true;
            }
        }
    }

    _waiter = l;

    return false;
}


void Labels::clean_and_insert_no_optim() {
    if (_waiter == nullptr) {
        return;
    }

    size_t id_to_insert = _label_collection.size();
    bool inserted = false;

    for (size_t i = 0; i < _label_collection.size(); i++) {
        if (_label_collection[i]->to_remove) {
            continue;
        } else if (
            vec_less_or_equal(
            _waiter->disp_resource_acc,
            _label_collection[i]->disp_resource_acc) 
        ) {
            _label_collection[i]->to_remove = true;
        } else if (
            !inserted &&
            _lex_less(_waiter, _label_collection[i])
        ) { 
            id_to_insert = i;
            inserted = true;
        }
    }

    _label_collection.insert(_label_collection.begin() + id_to_insert, _waiter);
    
    int nb_labels = _label_collection.size();
    int i = 0;
    while (i < nb_labels) {
        LabelPtr label = _label_collection[i];
        
        if (label->to_remove) {
            _label_collection.erase(_label_collection.begin() + i);
            nb_labels--;
        } else {
            i++;
        }
    }

    _waiter = nullptr;
}


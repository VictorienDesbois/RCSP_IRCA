# Experiments

## How to run the experiments

### Dependencies for the other solvers

Use the command
```
export LD_LIBRARY_PATH=./libs/:$LD_LIBRARY_PATH
```
to be able to run the ``ERCA*`` and ``BaPCod`` solvers.

- ``ERCA*`` uses ``libemoa.so``
- ``BaPCod`` uses CPLEX with ``libcplex2212.so``

### General RCSP experiments

Run the experiments with the following command:
```bash
python3 run_experiments.py --general
```

The results are stored in ``detailed_results_global.csv``:
```
instance,nb_d_resource,nb_nd_resource,city,graph_file,IRCA_WITHOUT_HEURISTIC,IRCA_HEURISTIC,BaPCod
INST,    X,            Y,             C,   FILE,      "(SEARCH,TOTAL,PATH)", ...,           ...
```
the tuple ``(SEARCH,TOTAL,PATH)`` indicate for
- first component: the search time in seconds,
- second component: the total execution time in seconds,
- third component: the number of vertices in the path (no parser for BaPCod, by default it is set to ``0``) 

### Classical RCSP experiments

Run the experiments with the following command without any option:
```bash
python3 run_experiments.py
```

The results are stored in ``detailed_results_classical.csv``:
```
instance,nb_d_resource,nb_nd_resource,city,graph_file,IRCA_WITHOUT_HEURISTIC,IRCA_HEURISTIC,BaPCod
```

### Archived experiments

The experiments presented in the paper are available in the ``archived_logs`` folder.
Moreover ``classical_results.csv`` and ``general_results.csv`` contains the relevant data of the experiments section.

These experiments were conducted on an Ubuntu 24.04.4 LTS machine with an AMD EPYC-Milan 2.0GHz CPU and 16GB RAM.

## TODO: Docker

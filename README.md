# IRCA*

IRCA* is a resource-constrained shortest path algorithm based on A*.
This project provides a C++ implementation of IRCA*.

> To run the experiments, read the README file in the ``/experiments`` folder.

## Build the project

Install CMake if necessary:
```bash
sudo apt install cmake
````

> This project uses CMake version **3.28.3**.

Initialize the `build` folder:

```bash
mkdir build
cd build
cmake ..
```

Compile the code:

```bash
make
```

## Run the program

How to use the `rcsp_solver` program.

Global options:

* `--heuristic`: activate the tree heuristic when there are non-disposable resources with mandatory edges.
* `--logging`: print more information about the search.
* `--nwrca`: run the NWRCA* algorithm instead of IRCA* (this does not work for general instances).
* `--optim`: used for ablation studies. Activates an optimized version of the label collection.

### With General Instances

General instances are stored in files ending with `.rcsp`, for example `RENNES_2d_1nd_1.rcsp`.

Run the solver with this command:

```bash
./rcsp_solver --instance FILEPATH
```

#### Examples:

With `--optim`, `--logging` and `--heuristic` options:

```bash
./rcsp_solver --instance ../experiments/instances/general_rcsp/RENNES/RENNES_2d_1nd_1.rcsp --optim --heuristic --logging
```

Without options:

```bash
./rcsp_solver --instance ../experiments/instances/general_rcsp/ISTANBUL/ISTANBUL_4d_0nd_0.rcsp
```

### With Classical Instances

The classical version of the resource-constrained shortest path problem requires an instance graph (stored in `.rcsp` files), but also requires redefining the source and target vertices, as well as the global upper bound for each resource.

To run the program in classical mode, you must use the `--source`, `--target` and `--rl` options for the resource limits.

```bash
./rcsp_solver --instance FILEPATH --source s --target t --rl u1 ... uN
```


#### Examples:

With the `--optim` option:

```bash
./rcsp_solver --instance ../experiments/instances/RENNES.rcsp --source 2988 --target 1752 --rl 26033 30104 31705 --optim
```

## Contributors

Victorien Desbois 
> contact me at `victorien.desbois[at]inria.fr` to report issues or request changes.

## Credits

The priority queue implementation and the Dijkstra with re-expansion part of the code come from [https://bitbucket.org/s-ahmadi/multiobj/src/main/](https://bitbucket.org/s-ahmadi/multiobj/src/main/) by Saman Ahmadi.

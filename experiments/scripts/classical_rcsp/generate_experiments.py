import math
import random
import heapq
from pathlib import Path
from dataclasses import dataclass, field
from collections import defaultdict
from typing import Dict, List, Tuple, Set
from itertools import product




# CITY = "ISTANBUL"
SMALL_GRAPH = True

# CITY = "NEWYORK"
# CITY = "SEOUL"
CITY = "ISTANBUL"
INPUT_GRAPH = Path(f"../../instances/{CITY}.rcsp")
OUTPUT_DIR = Path(f"../../instances/classical_rcsp/{CITY}")

COST_RESOURCE_IDX = 0
RANDOM_SEED = 42


TAU_LIST_NORMAL = [0.9,0.8, 0.6, 0.4, 0.2]

INSTANCE_COUNTS = [3,5,7]
INSTANCES_PER_COUNT = 20

# If True, resource 0 is used only as the objective cost and is not part of the constrained resources.
SKIP_COST_RESOURCE = True
START_RESOURCE_IDX = 1


@dataclass
class Edge:
    u: int
    v: int
    resource_costs: List[float]


@dataclass
class Graph:
    nodes: Set[int] = field(default_factory=set)
    edges: List[Edge] = field(default_factory=list)
    nb_resources: int = 0
    adj: Dict[int, List[Tuple[int, List[float]]]] = field(default_factory=lambda: defaultdict(list))

    def add_edge(self, u: int, v: int, resource_costs: List[float]) -> None:
        self.nodes.add(u)
        self.nodes.add(v)
        self.edges.append(Edge(u, v, resource_costs))
        self.adj[u].append((v, resource_costs))


# Try to fine tune difficult instances (search around source and target)
exp_type_map = [
    {
        "city": "RENNES",
        "nb_res": 7,
        "src_tgt": (552, 257), 
    },
    {
        "city": "ISTANBUL",
        "nb_res": 5,
        "src_tgt": (4558, 39238), 
    },
    {
        "city": "NEWYORK",
        "nb_res": 3,
        "src_tgt": (147127, 163739), 
    },
    
]

def src_tgt_selection() -> None:

    tau_list = [0.9, 0.8, 0.7, 0.6, 0.5]
    
    for dict in exp_type_map:
        graph_input = Path(f"../../instances/{dict["city"]}.rcsp")
        graph = parse_rcsp_graph(graph_input)
        src = dict["src_tgt"][0]
        tgt = dict["src_tgt"][1]
        nb_resources = dict["nb_res"]

        src_candidates = BFS_on_k_nodes(graph, src, 8)
        tgt_candidates = BFS_on_k_nodes(graph, tgt, 5)

        print(src_candidates)
        print(tgt_candidates)

        src_tgt_product = list(product(
            list(src_candidates),
            list(tgt_candidates)
        ))

        print(src_tgt_product)
        print(len(src_tgt_product))

        resource_idxs = list(range(START_RESOURCE_IDX, START_RESOURCE_IDX + nb_resources))

        if max(resource_idxs) >= graph.nb_resources:
            raise ValueError(
                f"Requested resource indices {resource_idxs}, but graph only has {graph.nb_resources} resources."
            )

        erca_files = build_erca_paths(graph_input, len(resource_idxs))

        for i, st_pair in enumerate(src_tgt_product):
            (s,t) = st_pair
            tau = tau_list[i%len(tau_list)]

            lower_bounds = compute_lower_bounds(graph, s, t, resource_idxs)
            ubr_bounds = compute_ubr_bounds(graph, s, t, resource_idxs, 0) # 0 is cost i.e. first resource
            resource_limits = compute_resource_limits(lower_bounds, ubr_bounds, tau)

            file_path = Path(f"../../instances/classical_rcsp_second/{dict["city"]}/{dict["city"]}_instance_{nb_resources}r_{20+i}.txt")
            write_instance_file(
                file_path,
                graph_input,
                erca_files,
                s,
                t,
                resource_limits,
                tau
            )

            print("Generated:", file_path)
            print("n_resources =", nb_resources)
            print("source =", s)
            print("target =", t)
            print("tau =", tau)
            print("resource indexes =", resource_idxs)
            print("lower bounds =", lower_bounds)
            print("ubr bounds =", ubr_bounds)
            print("resource limits =", resource_limits)



def BFS_on_k_nodes(graph: Graph, source: int, k: int):
    queue = [source]
    visited = {source}
    
    idx = 0
    while len(visited) < k:
        u = queue.pop()

        for v, _ in graph.adj.get(u, []):
            if v not in visited:
                visited.add(v)
                queue.append(v)

                if len(visited) >= k:
                    return visited

    return visited



def parse_rcsp_graph(path: Path) -> Graph:
    g = Graph()

    with path.open("r", encoding="utf-8") as f:
        for raw in f:
            line = raw.strip()

            if not line or line.startswith("#"):
                continue

            if line.startswith("Resources"):
                parts = line.split()
                g.nb_resources = len(parts) - 1
                continue

            if line.startswith("v "):
                left = line.split(";", 1)[0].strip()
                _, vid = left.split()
                g.nodes.add(int(vid))
                continue

            if line.startswith("e "):
                parts = line.split(";")
                uv = parts[0].split()
                if len(uv) < 3:
                    raise ValueError(f"Bad edge line: {line}")

                u = int(uv[1])
                v = int(uv[2])

                resource_costs = []
                for seg in parts[1:]:
                    seg = seg.strip()
                    if not seg:
                        continue
                    vals = seg.split()
                    if len(vals) < 3:
                        continue
                    c = max(0.0, float(vals[0]))
                    resource_costs.append(c)

                if g.nb_resources and len(resource_costs) != g.nb_resources:
                    raise ValueError(
                        f"Edge {u}->{v} has {len(resource_costs)} resources, expected {g.nb_resources}"
                    )

                g.add_edge(u, v, resource_costs)

    if not g.nodes:
        raise ValueError("No vertices parsed from graph")
    if not g.edges:
        raise ValueError("No edges parsed from graph")
    if g.nb_resources == 0:
        raise ValueError("Could not detect number of resources")

    return g


def choose_challenging_source_target(graph: Graph, rng: random.Random, min_hops: int = 100) -> Tuple[int, int]:
    node_list = list(graph.nodes)
    
    num_rand = 2 if SMALL_GRAPH else 20

    for _ in range(num_rand):
        source = rng.choice(node_list)
        
        distances = {source: 0}
        queue = [source]
        visited = {source}
        
        far_nodes = []
        
        idx = 0
        while idx < len(queue):
            u = queue[idx]
            idx += 1
            
            curr_dist = distances[u]
            if curr_dist >= min_hops:
                far_nodes.append(u)
            
            # Limit BFS depth to save time, or go full diameter
            if curr_dist > min_hops * 2: 
                continue

            for v, _ in graph.adj.get(u, []):
                if v not in visited:
                    visited.add(v)
                    distances[v] = curr_dist + 1
                    queue.append(v)
        
        if far_nodes:
            target = rng.choice(far_nodes)
            return source, target

    return rng.sample(list(graph.nodes), 2)


def dijkstra_path_on_resource(
    g: Graph,
    source: int,
    target: int,
    resource_idx: int,
) -> Tuple[float, List[List[float]]]:
    dist = {node: math.inf for node in g.nodes}
    prev_node: Dict[int, int] = {}
    prev_costs: Dict[int, List[float]] = {}

    dist[source] = 0.0
    pq = [(0.0, source)]

    while pq:
        d, u = heapq.heappop(pq)
        if d != dist[u]:
            continue

        if u == target:
            break

        for v, costs in g.adj.get(u, []):
            nd = d + costs[resource_idx]
            if nd < dist[v]:
                dist[v] = nd
                prev_node[v] = u
                prev_costs[v] = costs
                heapq.heappush(pq, (nd, v))

    if math.isinf(dist[target]):
        raise ValueError(f"No path found between {source} and {target} on resource {resource_idx}")

    path_edges: List[List[float]] = []
    cur = target
    while cur != source:
        if cur not in prev_node:
            raise ValueError(f"Broken predecessor chain while reconstructing path {source}->{target}")
        path_edges.append(prev_costs[cur])
        cur = prev_node[cur]

    path_edges.reverse()
    return dist[target], path_edges


def compute_lower_bounds(g: Graph, source: int, target: int, resource_idxs: List[int]) -> List[float]:
    return [dijkstra_path_on_resource(g, source, target, k)[0] for k in resource_idxs]


def compute_ubr_bounds(
    g: Graph,
    source: int,
    target: int,
    resource_idxs: List[int],
    cost_resource_idx: int = COST_RESOURCE_IDX,
) -> List[float]:
    _, path_edges = dijkstra_path_on_resource(g, source, target, cost_resource_idx)

    totals = [0.0] * len(resource_idxs)
    for costs in path_edges:
        for i, k in enumerate(resource_idxs):
            totals[i] += costs[k]

    return totals


def compute_resource_limits(lower_bounds: List[float], ubr_bounds: List[float], tau: float) -> List[int]:
    if len(lower_bounds) != len(ubr_bounds):
        raise ValueError("lower_bounds and ubr_bounds must have the same length")

    return [
        int(math.ceil(lb + tau * (ub - lb)))
        # int(math.ceil(lb * (1.0 + tau)))
        for lb, ub in zip(lower_bounds, ubr_bounds)
    ]


def build_erca_paths(graph_path: Path, nb_disposable_resources: int) -> List[str]:
    stem = graph_path.stem
    erca_dir = Path("instances") / f"{stem}_ERCA"
    # +1 for c1.gr, which is the cost/objective resource
    return [
        str(erca_dir / f"{stem}-c{k}.gr")
        for k in range(1, nb_disposable_resources + 2)
    ]

def normalize_to_instances(path: Path) -> str:
    parts = path.parts
    if "instances" in parts:
        idx = parts.index("instances")
        return str(Path(*parts[idx:]))
    return str(path)


def write_instance_file(
    out_path: Path,
    graph_path: Path,
    erca_files: List[str],
    source: int,
    target: int,
    resource_limits: List[int],
    tau: int
) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)

    graph_path_str = normalize_to_instances(graph_path)
    erca_files_str = [normalize_to_instances(Path(p)) for p in erca_files]

    with out_path.open("w", encoding="utf-8") as f:
        f.write(f"# Auto-generated experiment instance with tau={tau}\n")
        f.write(f"graph_file {graph_path_str}\n")
        f.write("erca_files " + " ".join(erca_files_str) + "\n")
        f.write(f"source {source}\n")
        f.write(f"target {target}\n")
        f.write("resource_upper_bounds " + " ".join(str(x) for x in resource_limits) + "\n")




def main() -> None:
    rng = random.Random(RANDOM_SEED)
    graph = parse_rcsp_graph(INPUT_GRAPH)

    tau_list = TAU_LIST_NORMAL

    for n_resources in INSTANCE_COUNTS:
        resource_idxs = list(range(START_RESOURCE_IDX, START_RESOURCE_IDX + n_resources))

        if max(resource_idxs) >= graph.nb_resources:
            raise ValueError(
                f"Requested resource indices {resource_idxs}, but graph only has {graph.nb_resources} resources."
            )

        erca_files = build_erca_paths(INPUT_GRAPH, len(resource_idxs))

        for i in range(INSTANCES_PER_COUNT):
            tau = tau_list[i % len(tau_list)]
            source, target = choose_challenging_source_target(graph, rng)

            lower_bounds = compute_lower_bounds(graph, source, target, resource_idxs)
            ubr_bounds = compute_ubr_bounds(graph, source, target, resource_idxs, COST_RESOURCE_IDX)
            resource_limits = compute_resource_limits(lower_bounds, ubr_bounds, tau)

            file_path = OUTPUT_DIR / f"{CITY}_instance_{n_resources}r_{i}.txt"
            write_instance_file(
                file_path,
                INPUT_GRAPH,
                erca_files,
                source,
                target,
                resource_limits,
                tau
            )

            print("Generated:", file_path)
            print("n_resources =", n_resources)
            print("source =", source)
            print("target =", target)
            print("tau =", tau)
            print("resource indexes =", resource_idxs)
            print("lower bounds =", lower_bounds)
            print("ubr bounds =", ubr_bounds)
            print("resource limits =", resource_limits)


if __name__ == "__main__":
    # main()
    src_tgt_selection()
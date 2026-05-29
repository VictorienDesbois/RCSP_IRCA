import random
import math
from pathlib import Path

import networkx as nx
import osmnx as ox

from rcsp_to_erca_format import *


# =========================
# CONFIG
# =========================

CITY = "RENNES"

OUTPUT_FILE = f"../../instances/{CITY}.rcsp"
RANDOM_SEED = 42

# Large enough guards for a distance resource
MIN_INT = -1
MAX_INT = 1_000_000_000

# MAX_NB_NODES = 220_000
MAX_NB_NODES = 50_000

# =========================
# GRAPH PREPROCESSING
# =========================

def read_graph(graph_path: Path) -> nx.MultiDiGraph:
    print("loading graph from file")
    print(graph_path)

    G = ox.load_graphml(graph_path)

    print("graph loaded")

    # ensure projected (if not already)
    if not ox.projection.is_projected(G.graph.get("crs")):
        G = ox.project_graph(G)
        print("graph projected")

    print("graph ready")
    return G


def bounded_subgraph_via_bfs(G: nx.MultiDiGraph, start: int, max_nodes: int):
    visited = set()
    queue = [start]

    while queue and len(visited) < max_nodes:
        u = queue.pop(0)
        if u in visited:
            continue

        visited.add(u)

        for v in G.successors(u):
            if v not in visited:
                queue.append(v)

        for v in G.predecessors(u):
            if v not in visited:
                queue.append(v)

    return G.subgraph(visited).copy()


def largest_scc_with_limit(G: nx.MultiDiGraph, max_nodes: int, rng):
    print("computing SCC")
    nodes = list(G.nodes())
    start = rng.choice(nodes)

    subG = bounded_subgraph_via_bfs(G, start, max_nodes)
    sccs = list(nx.strongly_connected_components(subG))

    if not sccs:
        raise ValueError("No SCC found")

    best = max(sccs, key=len)
    print(f"SCC found, len={len(best)}")
    return subG.subgraph(best).copy()


def relabel_nodes_to_0_n_minus_1(G: nx.MultiDiGraph):
    mapping = {old: new for new, old in enumerate(sorted(G.nodes()))}
    H = nx.relabel_nodes(G, mapping, copy=True)
    return H


def choose_source_target(G: nx.MultiDiGraph, rng: random.Random):
    nodes = list(G.nodes())
    if len(nodes) < 2:
        raise ValueError("Need at least two nodes")

    source = rng.choice(nodes)
    target = rng.choice(nodes)
    while target == source:
        target = rng.choice(nodes)

    return source, target


# =========================
# RCSP EXPORT
# =========================

NB_RESOURCES = 8

def edge_resources(data):
    # Base geometry
    length_m = int(round(float(data.get("length", 0.0))))
    length_m = max(1, length_m)

    MIN_INT = 0
    MAX_INT = 1_000_000_000

    # Road class: creates systematic trade-offs
    # 0 = highway: fast, expensive, smooth, low risk
    # 1 = arterial: balanced
    # 2 = local: slow, cheap, rough, risky
    road_class = random.choices([0, 1, 2], weights=[20, 50, 30])[0]

    if road_class == 0:  # highway
        speed = random.randint(25, 35)
        toll_factor = random.uniform(5, 10)
        wear_factor = random.uniform(0.05, 0.2)
        maneuver_base = 0
        risk_base = 1
    elif road_class == 1:  # arterial
        speed = random.randint(12, 18)
        toll_factor = random.uniform(1, 3)
        wear_factor = random.uniform(0.8, 1.5)
        maneuver_base = 2
        risk_base = 4
    else:  # local / alley
        speed = random.randint(3, 7)
        toll_factor = random.uniform(0.0, 0.8)
        wear_factor = random.uniform(5, 12)
        maneuver_base = 5
        risk_base = 10

    # Synthetic elevation model: makes some edges expensive uphill and cheap downhill.
    elevation_delta = random.randint(-40, 120)
    uphill = max(0, elevation_delta)
    downhill = max(0, -elevation_delta)

    # Synthetic district / zone exposure: some areas are globally more dangerous.
    zone = random.randint(0, 4)
    zone_risk = [0, 3, 7, 12, 20][zone]
    zone_time_penalty = [0, 0, 1, 2, 4][zone]

    # Rare bottleneck resource: bridges, tunnels, ramps, construction-like penalty
    bottleneck = random.randint(80, 250) if random.random() < 0.08 else 0

    # 1) Distance: objective
    res_distance = length_m

    # 2) Time: shorter + faster roads help, hills and bad zones hurt
    res_time = int(length_m / speed) + zone_time_penalty + uphill // 20

    # 3) Toll: highways are expensive, locals are cheap
    res_toll = int(length_m * toll_factor)

    # 4) Wear: local roads are rough, uphill also increases wear
    res_wear = int(length_m * wear_factor) + uphill // 5

    # 5) Fuel: faster roads can be cheaper in time but worse in fuel
    # This fights with time.
    res_fuel = int((length_m * (speed ** 2)) / 100) + uphill // 3

    # 6) Maneuver / complexity: local streets and dense zones are worse
    res_maneuver = maneuver_base + random.randint(0, 3) + zone

    # 7) Risk / congestion: local roads and risky zones are penalized
    # Short edges are not necessarily safe, so this can fight with distance.
    short_edge_risk = random.randint(8, 20) if length_m < 50 else random.randint(0, 6)
    res_risk = risk_base + zone_risk + short_edge_risk

    # 8) Bottleneck / special constraint: sparse, jagged, and hard to avoid
    res_special = bottleneck + downhill // 10

    return [
        (res_distance,  MIN_INT, MAX_INT),      # 1: distance
        (res_toll,      MIN_INT, MAX_INT),      # 3: toll / monetary cost
        (res_wear,      MIN_INT, MAX_INT),      # 4: wear / road roughness
        (res_fuel,      MIN_INT, MAX_INT),      # 5: fuel / energy
        (res_maneuver,  MIN_INT, MAX_INT),      # 6: maneuver / complexity
        (res_risk,      MIN_INT, MAX_INT),      # 7: risk / congestion
        (res_special,   MIN_INT, MAX_INT),      # 8: bottleneck / special constraint
        (res_time,      MIN_INT, MAX_INT),      # 2: travel time
    ]

# def edge_resources(data):

#     length_m = int(round(float(data.get("length", 0.0))))
#     speed = 12 # m/s
#     time_s = int(length_m / speed) 
#     fuel_cost = int(0.00008 * length_m * 1000)
    
#     get_new_passenger = random.randint(0,100) <= 70
#     passenger = 1 if get_new_passenger else 0
#     passenger_luggage = random.randint(0,20) if get_new_passenger else 0

#     congestion = time_s + random.randint(0,500)

#     random_resource_1 = random.randint(0,50)
#     random_resource_2 = random.randint(0,50)

#     return [
#         (length_m,  MIN_INT, MAX_INT),
#         (time_s,    MIN_INT, 3600*5), # 5h hour limit
#         (fuel_cost, MIN_INT, 250*1000), # 250L max capacity
#         (passenger, MIN_INT, 5), # 5 passenger max
#         (passenger_luggage, MIN_INT, 60), # max capacity at 60kg
#         (congestion, MIN_INT, 3600*5), # 5h hour limit
#         (random_resource_1, MIN_INT, MAX_INT), # random 1
#         (random_resource_2, MIN_INT, MAX_INT), # random 2
#     ][:NB_RESOURCES]


def build_rcsp_data(G: nx.MultiDiGraph, source: int, target: int):
    n = G.number_of_nodes()
    fake_source = n
    fake_target = n + 1

    vertices = []
    for vid in sorted(G.nodes()):
        data = G.nodes[vid]
        x = int(round(float(data.get("x", 0.0))))
        y = int(round(float(data.get("y", 0.0))))
        z = int(round(float(data.get("z", 0.0))))
        vertices.append((vid, x, y, z, f"node{vid}"))

    src_data = G.nodes[source]
    tgt_data = G.nodes[target]
    vertices.append((fake_source, int(round(float(src_data.get("x", 0.0)))), int(round(float(src_data.get("y", 0.0)))), 0, "fake_source"))
    vertices.append((fake_target, int(round(float(tgt_data.get("x", 0.0)))), int(round(float(tgt_data.get("y", 0.0)))), 0, "fake_target"))

    edges = []
    for u, v, data in G.edges(data=True):
        edges.append((u, v, edge_resources(data)))

    edges.append((fake_source, source, [(0, MIN_INT, MAX_INT) for _ in range(NB_RESOURCES)]))
    edges.append((target, fake_target, [(0, MIN_INT, MAX_INT) for _ in range(NB_RESOURCES)]))

    return vertices, edges, fake_source, fake_target


def write_rcsp_file(output_path: str, vertices, edges, fake_source: int, fake_target: int):
    with open(output_path, "w", encoding="utf-8") as f:
        f.write(f"nb_vertices {len(vertices)}\n")
        f.write(f"source {fake_source}\n")
        f.write(f"target {fake_target}\n")
        f.write("Resources " + " ".join(["d"] * NB_RESOURCES) + "\n\n")

        f.write("# Vertices\n")
        for vid, x, y, z, label in vertices:
            f.write(f"v {vid} ; {x} {y} {z} ; {label}\n")

        f.write("\n# Edges\n")
        for u, v, res_list in edges:
            f.write(f"e {u} {v}")
            for w, lb, ub in res_list:
                f.write(f" ; {w} {lb} {ub}")
            f.write(" ;\n")

# =========================
# MAIN
# =========================


def collapse_multidigraph_to_digraph(G: nx.MultiDiGraph) -> nx.DiGraph:
    """
    Keep exactly one edge per ordered pair (u, v).
    We keep the edge with the smallest length attribute.
    """
    H = nx.DiGraph()
    H.add_nodes_from((n, data.copy()) for n, data in G.nodes(data=True))

    best_edge = {}

    for u, v, key, data in G.edges(keys=True, data=True):
        if u == v:
            continue

        length = float(data.get("length", 0.0))
        score = (length, key)

        if (u, v) not in best_edge or score < best_edge[(u, v)][0]:
            best_edge[(u, v)] = (score, data.copy())

    for (u, v), (_, data) in best_edge.items():
        H.add_edge(u, v, **data)

    print(f"Collapsed graph: {G.number_of_edges()} -> {H.number_of_edges()} edges")
    return H


def main():
    rng = random.Random(RANDOM_SEED)

    G = read_graph(Path(f"city_graphml/{CITY}.graphml"))
    G = collapse_multidigraph_to_digraph(G)
    G = largest_scc_with_limit(G, MAX_NB_NODES, rng)
    G = relabel_nodes_to_0_n_minus_1(G)

    source, target = choose_source_target(G, rng)
    vertices, edges, fake_source, fake_target = build_rcsp_data(G, source, target)

    write_rcsp_file(OUTPUT_FILE, vertices, edges, fake_source, fake_target)

    print("Wrote:", OUTPUT_FILE)
    print("true source:", source)
    print("true target:", target)
    print("fake source:", fake_source)
    print("fake target:", fake_target)

    INPUT_RCSP = OUTPUT_FILE
    OUTPUT_DIR = f"../../instances/{CITY}_ERCA"
    OUTPUT_BASENAME = CITY
    graph = parse_rcsp_graph(INPUT_RCSP)
    write_erca_files(graph, OUTPUT_DIR, OUTPUT_BASENAME)


if __name__ == "__main__":
    main()
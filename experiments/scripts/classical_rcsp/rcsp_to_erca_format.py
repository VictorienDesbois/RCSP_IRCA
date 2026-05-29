import os
import math
from dataclasses import dataclass, field
from collections import defaultdict
from typing import Dict, List, Tuple, Set, Optional


# CITY = "NEWYORK"
# CITY = "RENNES"
CITY = "ISTANBUL"
INPUT_RCSP = f"../../instances/{CITY}.rcsp"
OUTPUT_DIR = f"../../instances/{CITY}_ERCA"
OUTPUT_BASENAME = CITY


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
    nb_vertices_header: Optional[int] = None
    source: Optional[int] = None
    target: Optional[int] = None
    adj: Dict[int, List[Tuple[int, List[float]]]] = field(default_factory=lambda: defaultdict(list))

    def add_edge(self, u: int, v: int, resource_costs: List[float]) -> None:
        self.nodes.add(u)
        self.nodes.add(v)
        self.edges.append(Edge(u, v, resource_costs))
        self.adj[u].append((v, resource_costs))


def parse_rcsp_graph(path: str) -> Graph:
    g = Graph()

    with open(path, "r", encoding="utf-8") as f:
        for raw in f:
            line = raw.strip()

            if not line or line.startswith("#"):
                continue

            if line.startswith("nb_vertices"):
                parts = line.split()
                if len(parts) >= 2:
                    g.nb_vertices_header = int(parts[1])
                continue

            if line.startswith("source"):
                parts = line.split()
                if len(parts) >= 2:
                    g.source = int(parts[1])
                continue

            if line.startswith("target"):
                parts = line.split()
                if len(parts) >= 2:
                    g.target = int(parts[1])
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

                resource_costs: List[float] = []
                for seg in parts[1:]:
                    seg = seg.strip()
                    if not seg:
                        continue
                    vals = seg.split()
                    if not vals:
                        continue
                    resource_costs.append(float(vals[0]))

                if g.nb_resources and len(resource_costs) != g.nb_resources:
                    raise ValueError(
                        f"Edge {u}->{v} has {len(resource_costs)} resources, expected {g.nb_resources}"
                    )

                g.add_edge(u, v, resource_costs)

    if g.nb_resources == 0:
        raise ValueError("Could not detect number of resources from 'Resources' line.")
    if not g.edges:
        raise ValueError("No edges found in the input file.")
    if not g.nodes:
        raise ValueError("No vertices found in the input file.")

    return g


def format_number(x: float) -> str:
    if math.isfinite(x) and abs(x - round(x)) < 1e-12:
        return str(int(round(x)))
    return f"{x:.12g}"


def build_erca_node_mapping(graph: Graph) -> Dict[int, int]:
    """
    Build a 1-based contiguous mapping for all nodes except the fake source/target.
    """
    excluded = set()
    if graph.source is not None:
        excluded.add(graph.source)
    if graph.target is not None:
        excluded.add(graph.target)

    kept_nodes = sorted(n for n in graph.nodes if n not in excluded)
    return {old: new_id for new_id, old in enumerate(kept_nodes, start=1)}


def write_erca_files(graph: Graph, output_dir: str, basename: str) -> None:
    os.makedirs(output_dir, exist_ok=True)

    node_map = build_erca_node_mapping(graph)
    nb_vertices = len(node_map)

    kept_edges = [
        e for e in graph.edges
        if e.u in node_map and e.v in node_map
    ]
    nb_edges = len(kept_edges)

    for r in range(graph.nb_resources):
        out_path = os.path.join(output_dir, f"{basename}-c{r+1}.gr")
        with open(out_path, "w", encoding="utf-8") as f:
            f.write(f"p sp {nb_vertices} {nb_edges}\n")
            for e in kept_edges:
                u = node_map[e.u]
                v = node_map[e.v]
                w = e.resource_costs[r]
                f.write(f"a {u} {v} {format_number(w)}\n")

        print(f"Wrote {out_path}")


def main() -> None:
    graph = parse_rcsp_graph(INPUT_RCSP)
    write_erca_files(graph, OUTPUT_DIR, OUTPUT_BASENAME)


if __name__ == "__main__":
    main()
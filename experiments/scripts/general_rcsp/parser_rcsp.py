import math
import os
import random
import heapq
from collections import defaultdict, deque
from dataclasses import dataclass
from typing import Dict, List, Tuple, Set, Optional, Callable


INPUT_FILE = "../../instances/ISTANBUL.rcsp"

# ============================================================
# Data structures
# ============================================================

@dataclass
class Vertex:
    vid: int
    x: float
    y: float
    z: float
    label: str


@dataclass
class Edge:
    u: int
    v: int
    resources: List[Tuple[float, float, float]]  # (value, lower, upper)


@dataclass
class Instance:
    nb_vertices: int
    source: int
    target: int
    resource_types: List[str]
    vertices: Dict[int, Vertex]
    edges: List[Edge]


# ============================================================
# Parsing / writing
# ============================================================

def parse_number(s: str) -> float:
    return float(s.strip())


def fmt_number(x: float) -> str:
    return str(int(x)) if float(x).is_integer() else f"{x:g}"


def parse_vertex_line(line: str) -> Vertex:
    parts = [p.strip() for p in line.split(";")]
    left = parts[0].split()
    vid = int(left[1])

    xyz = parts[1].split()
    x, y, z = map(parse_number, xyz[:3])

    label = parts[2] if len(parts) > 2 else ""
    return Vertex(vid=vid, x=x, y=y, z=z, label=label)


def parse_edge_line(line: str) -> Edge:
    parts = [p.strip() for p in line.split(";") if p.strip()]
    left = parts[0].split()
    u = int(left[1])
    v = int(left[2])

    resources = []
    for chunk in parts[1:]:
        vals = chunk.split()
        if len(vals) >= 3:
            a, b, c = map(parse_number, vals[:3])
            resources.append((a, b, c))

    return Edge(u=u, v=v, resources=resources)


def read_rcsp_file(path: str) -> Instance:
    nb_vertices = None
    source = None
    target = None
    resource_types = []
    vertices: Dict[int, Vertex] = {}
    edges: List[Edge] = []

    with open(path, "r", encoding="utf-8") as f:
        for raw in f:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            if line.startswith("nb_vertices"):
                nb_vertices = int(line.split()[1])
            elif line.startswith("source"):
                source = int(line.split()[1])
            elif line.startswith("target"):
                target = int(line.split()[1])
            elif line.startswith("Resources"):
                resource_types = line.split()[1:]
            elif line.startswith("v "):
                v = parse_vertex_line(line)
                vertices[v.vid] = v
            elif line.startswith("e "):
                e = parse_edge_line(line)
                edges.append(e)

    if nb_vertices is None or source is None or target is None:
        raise ValueError("Missing nb_vertices, source, or target.")

    return Instance(
        nb_vertices=nb_vertices,
        source=source,
        target=target,
        resource_types=resource_types,
        vertices=vertices,
        edges=edges,
    )


def write_rcsp_file(instance: Instance, path: str) -> None:
    with open(path, "w", encoding="utf-8") as f:
        f.write("# Reduced RCSP instance\n")
        f.write("# vertices data: v id ; x y z ; label\n")
        f.write("# edges data: e id_u id_v ; resource_1 lower_bound_1 upper_bound_1 ; ...\n")
        f.write("# Resources d (disposable) nd (non-disposable)\n")
        f.write(f"nb_vertices {instance.nb_vertices}\n")
        f.write(f"source {instance.source}\n")
        f.write(f"target {instance.target}\n")
        f.write("Resources " + " ".join(instance.resource_types) + "\n\n")

        f.write("# Vertices\n")
        for vid in sorted(instance.vertices):
            v = instance.vertices[vid]
            f.write(
                f"v {v.vid} ; {fmt_number(v.x)} {fmt_number(v.y)} {fmt_number(v.z)} ; {v.label}\n"
            )

        f.write("\n# Edges\n")
        for e in instance.edges:
            parts = [f"e {e.u} {e.v}"]
            for q, lb, ub in e.resources:
                parts.append(f"{fmt_number(q)} {fmt_number(lb)} {fmt_number(ub)}")
            f.write(" ; ".join(parts) + " ;\n")



def main():
    instance = read_rcsp_file(INPUT_FILE)
    print(instance)
    print(f"source={instance.source}, target={instance.target}, nb_vertices={instance.nb_vertices}")


if __name__ == "__main__":
    main()

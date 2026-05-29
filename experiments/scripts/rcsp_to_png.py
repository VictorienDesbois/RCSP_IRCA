#!/usr/bin/env python3
import argparse
import networkx as nx
import matplotlib.pyplot as plt


def clean_line(line: str) -> str:
    return line.split("#", 1)[0].strip()


def parse_rcsp(path: str):
    G = nx.DiGraph()
    pos = {}

    with open(path, "r", encoding="utf-8") as f:
        for raw in f:
            line = clean_line(raw)
            if not line:
                continue

            if line.startswith("v "):
                parts = [p.strip() for p in line.split(";")]
                vid = int(parts[0].split()[1])
                x, y = map(float, parts[1].split()[:2])
                pos[vid] = (x, y)
                G.add_node(vid)

            elif line.startswith("e "):
                parts = line.split(";")[0].split()
                u, v = int(parts[1]), int(parts[2])
                if u != v:  # remove self-loops
                    G.add_edge(u, v)

    return G, pos


def draw_edges_only(input_file: str, output_file: str, width_px: int = 800):
    G, pos = parse_rcsp(input_file)

    xs = [p[0] for p in pos.values()]
    ys = [p[1] for p in pos.values()]
    x_span = max(xs) - min(xs)
    y_span = max(ys) - min(ys)

    dpi = 100
    fig_w = width_px / dpi
    fig_h = fig_w * (y_span / x_span) if x_span > 0 else 6

    fig, ax = plt.subplots(figsize=(fig_w, fig_h), dpi=dpi)

    # Draw only edges (VERY thin)
    nx.draw_networkx_edges(
        G,
        pos,
        ax=ax,
        edge_color="black",
        width=0.2,     # very thin
        alpha=1.0,     # very light
        arrows=False
    )

    ax.set_axis_off()
    ax.set_aspect("equal")
    plt.tight_layout(pad=0)

    plt.savefig(output_file, bbox_inches="tight", pad_inches=0)
    plt.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("input")
    parser.add_argument("-o", "--output", default="graph.png")
    parser.add_argument("--width", type=int, default=800)
    args = parser.parse_args()

    draw_edges_only(args.input, args.output, args.width)
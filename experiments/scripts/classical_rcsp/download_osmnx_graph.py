from pathlib import Path

import networkx as nx
import osmnx as ox

ox.settings.log_console = True
ox.settings.use_cache = True   
ox.settings.log_file = True    
ox.settings.log_filename = "osmnx.log"


CITY = "RENNES"

BOUNDING_BOXES = [
    (-74.50, 40.30, -73.40, 41.10), # NY
    (41.08, 40.98, 29.10, 28.85), # ISTANBUL
]


def in_circle():
    place = ox.geocode_to_gdf("Istanbul, Turkey")

    place_proj = ox.projection.project_gdf(place)
    center = place_proj.geometry.centroid.iloc[0]

    area_proj = center.buffer(15000)

    area = ox.projection.project_geometry(area_proj, crs=place_proj.crs, to_latlong=True)[0]
    G = ox.graph_from_polygon(area, network_type="drive", simplify=True)
    return G


def download_graph(bounding_box, network_type: str = "drive") -> nx.MultiDiGraph:
    print("starting download the graph")
    print(bounding_box)
    G = ox.graph_from_place("Rennes, France", network_type=network_type, simplify=True)
    # G = in_circle()

    print("download finished")
    G = ox.project_graph(G)
    print(f"the graph G is ready")
    return G


def save_graph(G: nx.MultiDiGraph, path: Path):
    path.parent.mkdir(parents=True, exist_ok=True)
    ox.save_graphml(G, filepath=path)
    print(f"graph saved to {path}")


if __name__ == "__main__":
    bounding_box = BOUNDING_BOXES[1]
    G = download_graph(bounding_box)
    save_graph(G, Path(f"city_graphml/{CITY}.graphml"))
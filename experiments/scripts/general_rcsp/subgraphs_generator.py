import random
import heapq
from collections import deque, defaultdict
from parser_rcsp import Instance, Vertex, Edge, read_rcsp_file, write_rcsp_file

# ============================================================
# Parameters to edit
# ============================================================

ENSURE_FEASIBLE_PATH = False


def extract_bfs_nodes(instance: Instance, k_nodes: int) -> list:
    """
    Performs a BFS starting from the source to extract exactly k_nodes.
    """
    # Build adjacency list for traversal
    adj = defaultdict(list)
    for e in instance.edges:
        adj[e.u].append(e.v)
    
    visited_order = []
    visited_set = set()
    queue = deque([instance.source])
    
    visited_set.add(instance.source)
    visited_order.append(instance.source)
    
    while queue and len(visited_order) < k_nodes:
        u = queue.popleft()
        
        for v in adj[u]:
            if v not in visited_set:
                visited_set.add(v)
                visited_order.append(v)
                queue.append(v)
                
                if len(visited_order) >= k_nodes:
                    break
    
    return visited_order



def build_scc_subgraph(instance: Instance, selected_nodes: list) -> Instance:
    """
    Creates a new Instance from selected nodes. 
    If an edge (u, v) exists, ensures (v, u) also exists with same resources.
    """
    node_set = set(selected_nodes)
    new_vertices = {vid: instance.vertices[vid] for vid in selected_nodes if vid in instance.vertices}
    
    # 1. Identify all original edges within the subgraph
    original_edges_in_subgraph = []
    # Use a map to quickly check for existing reverse edges: (u, v) -> Edge
    edge_map = {}
    
    for e in instance.edges:
        if e.u in node_set and e.v in node_set:
            original_edges_in_subgraph.append(e)
            edge_map[(e.u, e.v)] = e
            
    # 2. Ensure bidirectional symmetry (effectively creating an SCC structure)
    new_edges = []
    final_edge_pairs = set()
    
    for e in original_edges_in_subgraph:
        # Add the original edge
        if (e.u, e.v) not in final_edge_pairs:
            new_edges.append(e)
            final_edge_pairs.add((e.u, e.v))
            
        # Add the reverse edge if it doesn't exist
        if (e.v, e.u) not in edge_map and (e.v, e.u) not in final_edge_pairs:
            # Create a reverse edge with identical resource consumption/bounds
            reverse_edge = Edge(
                u=e.v, 
                v=e.u, 
                resources=[(r[0], r[1], r[2]) for r in e.resources]
            )
            new_edges.append(reverse_edge)
            final_edge_pairs.add((e.v, e.u))

    # Determine new source and target
    # Source remains the original source. 
    # Target is set to the last node found by BFS (furthest from source) 
    # unless the original target is in the set.
    new_source = instance.source
    new_target = instance.target if instance.target in node_set else selected_nodes[-1]

    return Instance(
        nb_vertices=len(new_vertices),
        source=new_source,
        target=new_target,
        resource_types=instance.resource_types,
        vertices=new_vertices,
        edges=new_edges
    )



def dijkstra(instance: Instance, start_node: int) -> dict:
    """
    Standard Dijkstra to find shortest paths from start_node 
    using the first resource (index 0) as weight.
    """
    # adj[u] = [(v, weight), ...]
    adj = defaultdict(list)
    for e in instance.edges:
        # Use the 'value' (index 0) of the first resource
        weight = e.resources[0][0]
        adj[e.u].append((e.v, weight))

    distances = {vid: float('inf') for vid in instance.vertices}
    distances[start_node] = 0
    pq = [(0, start_node)]

    while pq:
        d, u = heapq.heappop(pq)
        if d > distances[u]:
            continue
        for v, weight in adj[u]:
            if distances[u] + weight < distances[v]:
                distances[v] = distances[u] + weight
                heapq.heappush(pq, (distances[v], v))
    
    return distances


def find_k_distant_nodes(instance: Instance, k_count: int, randomness_factor: float = 0.1) -> list:
    """
    Finds a set of k nodes spread apart, with injected randomness.
    randomness_factor: percentage of top candidates to consider (0.1 = top 10%).
    """
    if k_count <= 0:
        return []

    # 1. Calculate distances from original source to find a random starting extremity
    dist_from_orig = dijkstra(instance, instance.source)
    reachable = [(vid, d) for vid, d in dist_from_orig.items() if d != float('inf')]
    
    if not reachable:
        return [instance.source] * k_count

    # Sort nodes by distance descending
    reachable.sort(key=lambda x: x[1], reverse=True)
    
    # Pick a seed from the top % furthest nodes
    pool_size = max(1, int(len(reachable) * randomness_factor))
    seed_node = random.choice(reachable[:pool_size])[0]
    
    selected_nodes = [seed_node]

    # Initialize min_dist_to_set
    initial_dists = dijkstra(instance, seed_node)
    min_dist_to_set = {vid: initial_dists.get(vid, float('inf')) for vid in instance.vertices}

    # 2. Iteratively add nodes from a random pool of "far" nodes
    while len(selected_nodes) < k_count:
        # Get list of (node, distance) for all vertices not yet selected
        candidates = []
        for vid in instance.vertices:
            if vid not in selected_nodes and min_dist_to_set[vid] != float('inf'):
                candidates.append((vid, min_dist_to_set[vid]))
        
        if not candidates:
            break
            
        # Sort candidates by their distance to the current set (descending)
        candidates.sort(key=lambda x: x[1], reverse=True)
        
        # Pick from the top % of furthest candidates
        pool_size = max(1, int(len(candidates) * randomness_factor))
        next_node = random.choice(candidates[:pool_size])[0]
        
        selected_nodes.append(next_node)

        # Update min_dist_to_set
        new_dists = dijkstra(instance, next_node)
        for vid in min_dist_to_set:
            if vid in new_dists:
                min_dist_to_set[vid] = min(min_dist_to_set[vid], new_dists[vid])

    return selected_nodes


# def find_distant_nodes(instance: Instance) -> tuple:
#     """
#     Finds two nodes (s_prime, t_prime) that are far apart.
#     """
#     [s_prime, t_prime] = find_k_distant_nodes(instance, 2)

#     return s_prime, t_prime


def find_best_pair_from_k(instance: Instance, k_nodes: list) -> tuple:
    """
    From a set of k nodes, finds the pair (u, v) with the absolute 
    maximum shortest-path distance between them.
    """
    max_dist = -1.0
    best_pair = (k_nodes[0], k_nodes[-1])

    for i, u in enumerate(k_nodes):
        dists_from_u = dijkstra(instance, u)
        for j in range(i + 1, len(k_nodes)):
            v = k_nodes[j]
            d = dists_from_u.get(v, 0)
            if d > max_dist:
                max_dist = d
                best_pair = (u, v)
                
    return best_pair


def remap_and_finalize(instance: Instance, s_prime: int, t_prime: int) -> Instance:
    """
    Remaps all vertex IDs to start from 0 and adds fake source/target.
    """
    old_vids = sorted(instance.vertices.keys())
    k = len(old_vids)
    
    # 1. Create mapping: {old_id: new_id}
    mapping = {old_id: i for i, old_id in enumerate(old_vids)}
    
    # Define fake IDs
    fake_s_id = k
    fake_t_id = k + 1
    
    new_vertices = {}
    # 2. Map existing vertices
    for old_id, v in instance.vertices.items():
        new_id = mapping[old_id]
        new_vertices[new_id] = Vertex(new_id, v.x, v.y, v.z, f"node{new_id}")
    
    # 3. Add fake vertices
    v_s_prime = instance.vertices[s_prime]
    v_t_prime = instance.vertices[t_prime]
    new_vertices[fake_s_id] = Vertex(fake_s_id, v_s_prime.x, v_s_prime.y, v_s_prime.z, "fake_source")
    new_vertices[fake_t_id] = Vertex(fake_t_id, v_t_prime.x, v_t_prime.y, v_t_prime.z, "fake_target")
    
    # 4. Map existing edges
    new_edges = []
    for e in instance.edges:
        new_edges.append(Edge(
            u=mapping[e.u],
            v=mapping[e.v],
            resources=[(r[0], r[1], r[2]) for r in e.resources]
        ))
    
    # 5. Create fake connector edges
    num_res = len(instance.resource_types)
    # Using 0 consumption and very wide bounds for connectors
    connector_resources = [(0.0, -1_000_000_000.0, 1_000_000_000.0)] * num_res
    
    # Edge: FakeSource -> Mapped s_prime
    new_edges.append(Edge(u=fake_s_id, v=mapping[s_prime], resources=connector_resources))
    # Edge: Mapped t_prime -> FakeTarget
    new_edges.append(Edge(u=mapping[t_prime], v=fake_t_id, resources=connector_resources))
    
    return Instance(
        nb_vertices=k + 2,
        source=fake_s_id,
        target=fake_t_id,
        resource_types=instance.resource_types,
        vertices=new_vertices,
        edges=new_edges
    )


def apply_resource_constraints(instance: Instance, n_disposable: int, kappa: float) -> Instance:
    """
    1. Truncates resources to the first n_disposable.
    2. Keeps resource 0 (cost/distance) unconstrained.
    3. For resources 1 to n-1, sets UB of edge (u, v) to dist(source, v) * (1 + kappa).
    """
    # Filter resource types
    instance.resource_types = instance.resource_types[:n_disposable]
    
    # We need a dictionary to store shortest path distances for each resource
    # all_dists[res_index][node_id] = shortest path distance
    all_dists = {}

    # Step 1: Calculate Dijkstra for each resource (except the first one if you prefer, 
    # but we need it for resources 1 to n-1)
    for r_idx in range(1, n_disposable):
        print(f"   -> Computing Dijkstra for resource {r_idx}...")
        
        adj = defaultdict(list)
        for e in instance.edges:
            # Use the consumption value of the specific resource
            weight = e.resources[r_idx][0]
            adj[e.u].append((e.v, weight))

        dist = {vid: float('inf') for vid in instance.vertices}
        dist[instance.source] = 0
        pq = [(0, instance.source)]

        while pq:
            d, u = heapq.heappop(pq)
            if d > dist[u]: continue
            for v, weight in adj[u]:
                if dist[u] + weight < dist[v]:
                    dist[v] = dist[u] + weight
                    heapq.heappush(pq, (dist[v], v))
        
        all_dists[r_idx] = dist

    # Step 2: Update all edges with new bounds
    for e in instance.edges:
        new_resources = []
        
        for r_idx in range(n_disposable):
            val, lb, ub = e.resources[r_idx]
            
            # Resource 0 (Distance/Cost) remains unconstrained (wide bounds)
            if r_idx == 0:
                # Keep original wide bounds or ensure they are wide
                new_resources.append((val, lb, ub))
            else:
                # Update upper bound based on arrival node 'v'
                shortest_to_v = all_dists[r_idx].get(e.v, float('inf'))
                
                if shortest_to_v != float('inf'):
                    # Formula: dist(s, v) * (1 + kappa)
                    new_ub = shortest_to_v * (1.0 + kappa)
                else:
                    # If node is unreachable via this resource, set a safe default
                    new_ub = 1_000_000_000.0
                
                new_resources.append((val, lb, new_ub))
        
        e.resources = new_resources

    return instance



def apply_non_disposable_resources(instance: Instance, nb_nd_type_1: int, mandatory_nodes: list) -> Instance:
    """
    Adds nb_nd_type_1 resources. 
    For each, one edge leading to a node in mandatory_nodes will have value 1.
    The target edge will have a [1, 1] guard.
    """
    # 1. Update resource types in metadata
    for _ in range(nb_nd_type_1):
        instance.resource_types.append("nd")

    num_old_res = len(instance.resource_types) - nb_nd_type_1
    
    # 2. Identify the target edge (it was added in remap_and_finalize as the last edge)
    # Target edge is: mapping[t_prime] -> fake_target_id
    target_node = instance.target
    
    # 3. For each ND resource, select a unique mandatory edge
    # We'll map: resource_index -> (u, v)
    mandatory_edge_registry = {}
    for i in range(nb_nd_type_1):
        target_v = mandatory_nodes[i]
        # Find all edges entering this node
        incoming = [e for e in instance.edges if e.v == target_v]
        # Pick one random incoming edge to be the "pickup"
        selected_edge = random.choice(incoming)
        mandatory_edge_registry[num_old_res + i] = (selected_edge.u, selected_edge.v)

    # 4. Update all edges
    for e in instance.edges:
        for i in range(nb_nd_type_1):
            res_idx = num_old_res + i
            is_mandatory = (e.u, e.v) == mandatory_edge_registry[res_idx]
            is_target_edge = (e.v == target_node)

            if is_mandatory:
                # The "Pickup" edge
                val, lb, ub = 1.0, 0.0, 1.0
            elif is_target_edge:
                # The "Drop-off" guard at the fake target
                val, lb, ub = 0.0, 1.0, 1.0
            else:
                # Standard edge
                val, lb, ub = 0.0, 0.0, 1.0
            
            e.resources.append((val, lb, ub))

    return instance


def apply_nd_type_2_resources(instance: Instance, nb_nd_type_2: int, target_k: float) -> Instance:
    """
    Adds nb_nd_type_2 resources with scattered values.
    - Most edges have 0 consumption.
    - Some edges have random integer consumption (positive or negative).
    - The fake target edge has a guard [target_k, target_k].
    """
    # 1. Update metadata
    for _ in range(nb_nd_type_2):
        instance.resource_types.append("nd")

    # The index where these new resources start
    num_old_res = len(instance.resource_types) - nb_nd_type_2
    
    # Identify the target edge (the one connecting to the fake target)
    target_node = instance.target
    
    # Define possible values to scatter (excluding 0)
    # You can adjust this range to make it more or less difficult
    scatter_values = [-100 + i for i in range(200)] # from -100 to 100
    
    # Probability that an edge has a non-zero value
    # 10% is usually enough to create many combinations without saturating the graph
    probability_nonzero = 0.10
    val_sum = 0.0
    some_edge = None

    for e in instance.edges:
        is_target_edge = (e.v == target_node)
        
        for i in range(nb_nd_type_2):
            if is_target_edge:
                # The Guard: Consumption is 0, but total path sum must be target_k
                val, lb, ub = 0.0, target_k, target_k
            else:
                # The Scatter: Randomly assign a value
                if random.random() < probability_nonzero:
                    val = float(random.choice(scatter_values))
                    val_sum += val
                else:
                    some_edge = e
                    val = 0.0
                
                # B values
                # unless you want to prune states mid-path.
                lb, ub = -1_000_000.0, 1_000_000.0
            
            e.resources.append((val, lb, ub))

    # ensure that the path is feasible
    if ENSURE_FEASIBLE_PATH:
        if val_sum != target_k:
            assert not (some_edge is None)
            some_edge.resources[-1][0] = target_k - val_sum

    return instance


def generate_experiment_instance(
    input_path: str,
    output_path: str, 
    k: int,
    N_DISPOSABLE,
    NB_ND_TYPE_1,
    NB_ND_TYPE_2,
    KAPPA
):
    full_instance = read_rcsp_file(input_path)
    
    # 1. Extract Subgraph
    nodes = extract_bfs_nodes(full_instance, K_NODES)
    sub_instance = build_scc_subgraph(full_instance, nodes)
    
    # 2. Find K distant nodes for S, T, and Mandatory Points
    k_spread = find_k_distant_nodes(sub_instance, 2 + NB_ND_TYPE_1)
    
    # Use our best_pair logic to find the furthest S and T among the spread
    s_prime, t_prime = find_best_pair_from_k(sub_instance, k_spread)
    
    # The rest are our mandatory nodes
    mandatory_candidates = [n for n in k_spread if n not in (s_prime, t_prime)]
    
    # 3. Remap
    final_instance = remap_and_finalize(sub_instance, s_prime, t_prime)
    
    old_vids = sorted(sub_instance.vertices.keys())
    mapping = {old_id: i for i, old_id in enumerate(old_vids)}
    new_mandatory_vids = [mapping[n] for n in mandatory_candidates]
    
    # 4. Apply Disposable Constraints
    final_instance = apply_resource_constraints(final_instance, N_DISPOSABLE, KAPPA)
    
    # 5. Apply Non-Disposable Mandatory Edges
    final_instance = apply_non_disposable_resources(final_instance, NB_ND_TYPE_1, new_mandatory_vids)

    # 6. Non-Disposable Type 2 (Scattered Sum)
    SPECIAL_ND_K = random.randint(-10,10)
    final_instance = apply_nd_type_2_resources(final_instance, NB_ND_TYPE_2, SPECIAL_ND_K)
    
    write_rcsp_file(final_instance, output_path)
    print(f"Success: {NB_ND_TYPE_1} mandatory ND resources added.")


if __name__ == "__main__":
    # Example usage
    CITY = "NEWYORK"
    INPUT_FILE = f"../../instances/{CITY}.rcsp"
    OUTPUT_DIR = "test_generation"
    K_NODES = 10000

    # Disposable resources parameters.
    N_DISPOSABLE_ARRAY = [2,4,6,8]

    # Non-disposable resources parameters.
    ND_ARRAY = [0,1,2,3,4]

    for N_DISPOSABLE in N_DISPOSABLE_ARRAY:
        print(f"Disposable: {N_DISPOSABLE}")
        for NB_ND_TYPE_1 in ND_ARRAY:
            for i in range(5):
                if NB_ND_TYPE_1 == 4:
                    NB_ND_TYPE_2 = 1
                else:
                    NB_ND_TYPE_2 = 0

                KAPPA = 2 * NB_ND_TYPE_1 + 3 * NB_ND_TYPE_2 + N_DISPOSABLE

                OUTPUT = f"{OUTPUT_DIR}/{CITY}_{N_DISPOSABLE}d_{NB_ND_TYPE_1 + NB_ND_TYPE_2}nd_{i}.rcsp"

                generate_experiment_instance(
                    INPUT_FILE, 
                    OUTPUT, 
                    K_NODES, 
                    N_DISPOSABLE,
                    NB_ND_TYPE_1, 
                    NB_ND_TYPE_2, 
                    KAPPA)
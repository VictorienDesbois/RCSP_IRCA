import csv
from collections import defaultdict

METHODS = ["IRCA_WITHOUT_HEURISTIC", "IRCA_HEURISTIC", "BaPCod"]
DIMENSION = "city"          # or "nb_resources"

def parse_tuple_cell(cell):
    if cell is None:
        return None

    cell = cell.strip()
    if not cell:
        return None

    cell = cell.strip('"').strip("()")
    parts = [p.strip() for p in cell.split(",")]

    if len(parts) < 2:
        return None

    try:
        return tuple(float(x) for x in parts)
    except ValueError:
        return None

def is_timeout(t):
    return t is not None and len(t) >= 2 and t[0] == 180 and t[1] == 180

def make_accumulator():
    return {
        method: {
            "sum_first": 0.0,
            "sum_second": 0.0,
            "count": 0,
            "success": 0,
        }
        for method in METHODS
    }

def update_acc(acc, row):
    parsed = {method: parse_tuple_cell(row.get(method, "")) for method in METHODS}
    valid_methods = {m: t for m, t in parsed.items() if t is not None}

    if not valid_methods:
        return

    # Skip the row only if every method is a timeout
    if all(is_timeout(t) for t in valid_methods.values()):
        return

    # Otherwise include every valid method, even timeout ones
    for method, t in valid_methods.items():
        acc[method]["sum_first"] += t[0]
        acc[method]["sum_second"] += t[1]
        acc[method]["count"] += 1
        if t[1] != 180:
            acc[method]["success"] += 1

def finalize_acc(acc):
    results = {}
    for method in METHODS:
        c = acc[method]["count"]
        if c == 0:
            results[method] = None
        else:
            results[method] = {
                "search_time": acc[method]["sum_first"] / c,
                "total_time": acc[method]["sum_second"] / c,
                "count": c,
                "success": acc[method]["success"],
            }
    return results

def sort_keys(keys, dimension_name):
    # Numeric sort for nb_resources, alphabetical otherwise
    if dimension_name == "nb_resources":
        return sorted(keys, key=lambda x: int(x))
    return sorted(keys)

def process(csv_path, dimension_name):
    grouped = defaultdict(make_accumulator)
    total = make_accumulator()

    with open(csv_path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)

        for row in reader:
            dim_value = row.get(dimension_name, "").strip()
            if not dim_value:
                continue

            update_acc(grouped[dim_value], row)
            update_acc(total, row)

    results = {
        dimension_name: {
            k: finalize_acc(v) for k, v in ((key, grouped[key]) for key in sort_keys(grouped.keys(), dimension_name))
        },
        "total": finalize_acc(total),
    }
    return results

if __name__ == "__main__":
    csv_file = "merged.csv"
    results = process(csv_file, DIMENSION)

    print(f"=== Per {DIMENSION} ===")
    for dim_value, stats_by_method in results[DIMENSION].items():
        print(f"{DIMENSION} = {dim_value}")
        for method in METHODS:
            stats = stats_by_method[method]
            if stats is None:
                print(f"  {method}: no data")
            else:
                print(
                    f"  {method}: "
                    f"Search time={stats['search_time']:.6f}, "
                    f"Total time={stats['total_time']:.6f}, "
                    f"count={stats['count']}, "
                    f"success={stats['success']/100}"
                )

    print("\n=== Total ===")
    for method in METHODS:
        stats = results["total"][method]
        if stats is None:
            print(f"  {method}: no data")
        else:
            print(
                f"  {method}: "
                f"Search time={round(stats['search_time'],1)}, "
                f"Total time={round(stats['total_time'],1)}, "
                f"success={round(stats['success']/3,1)}%"
            )
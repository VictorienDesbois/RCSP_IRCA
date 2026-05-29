import csv
import re
from collections import defaultdict
import os
import matplotlib.pyplot as plt

METHODS = ["BaPCod", "ERCA", "NWRCA", "IRCA"]
INSTANCE_RE = re.compile(r".*?_(\d+)\.txt$")

def parse_tuple_cell(cell):
    """
    Parse a string like '(0.000721488,0.0477065,129)' and return a tuple of floats.
    """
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

def extract_instance_number(instance_name):
    """
    Example:
      RENNES_instance_3r_10.txt -> 10
    """
    m = INSTANCE_RE.match(instance_name.strip())
    if not m:
        return None
    return int(m.group(1))

def load_data_by_city(csv_path):
    """
    Return:
      data[city][method] = list of (instance_number, second_component)
    """
    data = defaultdict(lambda: defaultdict(list))

    with open(csv_path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)

        for row in reader:
            city = row.get("city", "").strip()
            instance_name = row.get("instance", "").strip()
            instance_num = extract_instance_number(instance_name)

            if not city or instance_num is None:
                continue

            for method in METHODS:
                t = parse_tuple_cell(row.get(method, ""))
                if t is None or len(t) < 2:
                    continue

                y = t[1]  # second component
                data[city][method].append((instance_num, y))

    return data

def load_data_all(csv_path):
    """
    Return:
      data[method] = list of (instance_number, second_component)
    This ignores city completely.
    """
    data = defaultdict(list)

    with open(csv_path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)

        for row in reader:
            instance_name = row.get("instance", "").strip()
            instance_num = extract_instance_number(instance_name)

            if instance_num is None:
                continue

            for method in METHODS:
                t = parse_tuple_cell(row.get(method, ""))
                if t is None or len(t) < 2:
                    continue

                y = t[1]  # second component
                data[method].append((instance_num, y))

    return data

def plot_city(city, city_data, output_dir="."):
    plt.figure(figsize=(8, 6))

    markers = ["x", "o", "+", "*"]
    line_styles = ["dotted", "dashed", "dashdot", "solid"]
    colors = ["red", "orange", "springgreen", "blue"]

    max_i = 0

    y_point_list = []

    for method in METHODS:
        points = sorted(city_data.get(method, []), key=lambda p: p[0])
        if not points:
            continue

        ys = sorted([p[1] for p in points])

        # for i, y in enumerate(ys):
        #     if y < 180 and max_i < i:
        #         max_i = i if i < len(ys) else i

        for i, y in enumerate(ys):
            if y < 180:
                max_i = i if i < len(ys) else i
        
        ys = [ys[j] for j in range(max_i)]

        y_point_list.append(ys)

    methods_name = ["BaPCod", "ERCA*", "NWRCA*", "IRCA*"]

    for i, ys in enumerate(y_point_list):

        x_list = ys
        y_list = [i for i in range(len(x_list))]

        plt.plot(x_list, y_list, marker=markers[i], color=colors[i], drawstyle="steps-post", linewidth=1.5, label=methods_name[i], linestyle=line_styles[i])
        # plt.plot(xs, ys, marker="x", linewidth=0.5, label=method)
        # plt.fill_between(xs, ys, alpha=1.0)

    # plt.yscale("log")
    plt.xlabel("Time in seconds")
    plt.ylabel("Success rate %")
    plt.title(f"Performance on {city}")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    plt.legend()

    output_path = os.path.join(output_dir, f"{city}.pdf")
    plt.tight_layout()
    plt.savefig(output_path, dpi=200)
    plt.close()
    print(f"Saved {output_path}")


def main():
    plt.rcParams.update({'font.size': 26})

    csv_file = "results_global.csv"
    output_dir = "plots"
    os.makedirs(output_dir, exist_ok=True)

    data_by_city = load_data_by_city(csv_file)
    all_data = load_data_all(csv_file)

    for city in sorted(data_by_city.keys()):
        plot_city(city, data_by_city[city], output_dir=output_dir)

if __name__ == "__main__":
    main()
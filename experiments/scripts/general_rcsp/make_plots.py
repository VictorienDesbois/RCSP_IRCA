import csv
import re
from collections import defaultdict
import os
import matplotlib.pyplot as plt

METHODS = ["BaPCod", "IRCA_WITHOUT_HEURISTIC", "IRCA_HEURISTIC"]
INSTANCE_RE = re.compile(r".*?_(\d+)\.(rcsp|txt)$")

def parse_tuple_cell(cell):
    if not cell or cell.strip() == "":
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
    m = INSTANCE_RE.match(instance_name.strip())
    if not m:
        return None
    return int(m.group(1))

def load_data_by_city(csv_path):
    data = defaultdict(lambda: defaultdict(list))
    if not os.path.exists(csv_path):
        print(f"Error: {csv_path} not found.")
        return data

    with open(csv_path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            city = row.get("city", "").strip()
            instance_name = row.get("instance", "").strip()
            instance_num = extract_instance_number(instance_name)

            if not city or instance_num is None:
                continue

            for method in METHODS:
                val = row.get(method, "")
                t = parse_tuple_cell(val)
                if t and len(t) >= 2:
                    data[city][method].append((instance_num, t[1]))
    return data

def plot_city(city, city_data, output_dir="."):
    plt.figure(figsize=(8, 6))

    markers = ["x", "o", "+", "*"]
    line_styles = ["dotted", "dashed", "dashdot", "solid"]
    colors = ["Red", "Orange", "Blue"]

    max_i = 0
    # max_i = 100

    y_point_list = []

    for method in METHODS:
        points = sorted(city_data.get(method, []), key=lambda p: p[0])
        if not points:
            continue

        ys = sorted([p[1] for p in points])

        for i, y in enumerate(ys):
            if y < 180 and max_i < i:
                max_i = i+5 if i < len(ys)-5 else i

        ys = [ys[j] for j in range(max_i)]
        y_point_list.append(ys)

    methods_name = ["BaPCod", "IRCA*", "IRCA* h"]
    for i, ys in enumerate(y_point_list):

        x_list = ys
        y_list = [i for i in range(len(x_list))]

        print(x_list)

        plt.plot(x_list, y_list, marker=markers[i], color=colors[i], drawstyle="steps-post", linewidth=1.5, label=methods_name[i], linestyle=line_styles[i])


    plt.ylabel("Success rate %")
    plt.xlabel("Time in seconds")
    plt.title(f"Performance on {city}")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    # plt.legend()

    # output_path = os.path.join(output_dir, f"{city}.pdf")
    output_path = os.path.join(output_dir, f"{city}_wo_legend.pdf")
    plt.tight_layout()
    plt.savefig(output_path)
    plt.close()
    print(f"Successfully saved {output_path}")

def main():
    plt.rcParams.update({'font.size': 26})

    csv_file = "merged.csv"
    output_dir = "plots"
    os.makedirs(output_dir, exist_ok=True)

    data_by_city = load_data_by_city(csv_file)
    
    if not data_by_city:
        print("No data was loaded. Check your CSV format and Regex.")
        return

    for city in sorted(data_by_city.keys()):
        plot_city(city, data_by_city[city], output_dir=output_dir)

if __name__ == "__main__":
    main()
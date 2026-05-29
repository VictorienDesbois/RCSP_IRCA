import subprocess
import re
import csv
import os
from pathlib import Path
from typing import Tuple, List, Dict, Any, Optional
import sys



CITIES = ["RENNES", "ISTANBUL", "NEWYORK"]

SOLVERS = {
    "IRCA": {
        "cmd": "./../build/rcsp_solver --instance {graph_path} --source {source} --target {target} --rl {rl} --optim",
        "parser": "rcsp_solver",
    },
    "IRCA_WO_OPTIM" : { # ablation study
        "cmd": "./../build/rcsp_solver --instance {graph_path} --source {source} --target {target} --rl {rl}",
        "parser": "rcsp_solver",
    },
    "NWRCA": {
        "cmd": "./../build/rcsp_solver --instance {graph_path} --source {source} --target {target} --rl {rl} --nwrca",
        "parser": "rcsp_solver",
    },
    "ERCA": {
        "cmd": "./solvers/ERCA/run_erca {source} {target} 3600 {nb_resources} "
               "{erca_graphs} "
               "{rl} {result_file}",
        "parser": "erca_solver",
    },
    "BaPCod": {
        "cmd": "./solvers/RCSPBaP/RCSPDemo -i {graph_path} -b solvers/RCSPBaP/bc.cfg -a solvers/RCSPBaP/app.cfg "
               "--source {source} --target {target} --rl {rl}",
        "parser": "bapcod",
    },
}

SOLVERS_GENERAL = {
    "IRCA_HEURISTIC": {
        "cmd": "./../build/rcsp_solver --instance {graph_path} --optim --heuristic",
        "parser": "rcsp_solver",
    },
    "IRCA_WITHOUT_HEURISTIC": {
        "cmd": "./../build/rcsp_solver --instance {graph_path} --optim",
        "parser": "rcsp_solver",
    },
    "BaPCod": {
        "cmd": "./solvers/RCSPBaP/RCSPDemo -i {graph_path} -b solvers/RCSPBaP/bc.cfg -a solvers/RCSPBaP/app.cfg ",
        "parser": "bapcod",
    },
}


INSTANCE_DIR = Path("instances/classical_rcsp")
LOG_DIR = Path("logs")
DETAILED_CSV = Path("detailed_results_classical.csv")
SUMMARY_CSV = Path("global_results.csv")

MEM_LIMIT_KB = 4_000_000
TIME_LIMIT_SEC = 180

DROP_FIRST_LIMIT = False

os.makedirs(LOG_DIR, exist_ok=True)

FLOAT_RE = r"([+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?)"


def parse_instance_file(path: Path) -> Tuple[str, List[str], int, int, List[int]]:
    graph_file = None
    erca_files = None
    source = None
    target = None
    upper_bounds = None

    with path.open("r", encoding="utf-8") as f:
        for raw in f:
            line = raw.strip()

            if not line or line.startswith("#"):
                continue

            if line.startswith("graph_file"):
                _, graph_file = line.split(maxsplit=1)
                continue

            if line.startswith("erca_files"):
                parts = line.split()
                erca_files = parts[1:]
                continue

            if line.startswith("source"):
                _, s = line.split(maxsplit=1)
                source = int(s)
                continue

            if line.startswith("target"):
                _, t = line.split(maxsplit=1)
                target = int(t)
                continue

            if line.startswith("resource_upper_bounds"):
                parts = line.split()
                upper_bounds = [int(x) for x in parts[1:]]
                continue

    if graph_file is None:
        raise ValueError(f"Missing graph_file in {path}")
    if erca_files is None:
        raise ValueError(f"Missing erca_files in {path}")
    if source is None:
        raise ValueError(f"Missing source in {path}")
    if target is None:
        raise ValueError(f"Missing target in {path}")
    if upper_bounds is None:
        raise ValueError(f"Missing resource_upper_bounds in {path}")

    return graph_file, erca_files, source, target, upper_bounds


def discover_instances(instance_dir: Path, city: str) -> List[Dict[str, Any]]:
    records = []
    for path in sorted(instance_dir.glob("*.txt")):
        graph_file, erca_files, source, target, rl = parse_instance_file(path)
        records.append({
            "path": path,
            "instance_name": path.name,
            "city": city,
            "graph_file": graph_file,
            "erca_files": erca_files,
            "source": source,
            "target": target,
            "rl": rl,
            "nb_resources": len(rl) + 1,  # +1 for the cost/objective resource
        })
    return records


def discover_instances_general(instance_dir: Path, city: str) -> List[Dict[str, Any]]:
    records = []
    for path in sorted(instance_dir.glob("*.rcsp")):
        records.append({
            "path": path,
            "instance_name": path.name,
            "graph_file": path.name,
            "instance": path,
            "city": city,
            "nb_resources": 0
        })
    return records


def parse_erca_path_size(result_file: Path) -> int:
    if not result_file.exists():
        return 0

    content = result_file.read_text(encoding="utf-8")
    n_match = re.search(r"N:\s*(\d+)", content)
    if not n_match or int(n_match.group(1)) == 0:
        return 0

    lines = [line.rstrip() for line in content.splitlines()]
    for i, line in enumerate(lines):
        if line.startswith("Label:"):
            # ERCA result format:
            # Label: ...
            # [ ... ]
            # <path line>
            for j in range(i + 1, min(i + 4, len(lines))):
                candidate = lines[j].strip()
                if candidate and not candidate.startswith("[") and not candidate.startswith("Label:"):
                    return len(candidate.split())
            return 0

    return 0


def parse_erca_log(filepath: Path, result_file: Path):
    with filepath.open("r", encoding="utf-8") as f:
        content = f.read()

    comp = re.search(rf"computation time:\s*{FLOAT_RE}", content)
    total = re.search(rf"Total computation time:\s*{FLOAT_RE}", content)

    if comp and total:
        path_size = parse_erca_path_size(result_file)
        return float(comp.group(1)), float(total.group(1)), path_size

    return None


def parse_rcsp_solver_log(filepath: Path):
    with filepath.open("r", encoding="utf-8") as f:
        content = f.read()

    comp = re.search(rf"Computation time:\s*{FLOAT_RE}", content)
    total = re.search(rf"Total time:\s*{FLOAT_RE}", content)
    path_size = re.search(r"Path size:\s*(\d+)", content)

    if comp and total:
        return float(comp.group(1)), float(total.group(1)), int(path_size.group(1)) if path_size else 0

    return None


def parse_bapcod_log(filepath: Path):
    with filepath.open("r", encoding="utf-8") as f:
        content = f.read()

    matches = re.findall(r"TIME\s*=\s*(\d+)h(\d+)m(\d+)s(\d+)t\s*=\s*(\d+)", content)
    comp = re.search(rf"search time:\s*{FLOAT_RE}", content)

    if matches and comp:
        h, m, s, t, _ = matches[-1]
        total_seconds = int(h) * 3600 + int(m) * 60 + int(s) + int(t) / 100.0
        return float(comp.group(1)), total_seconds, 0

    return None


PARSERS = {
    "bapcod": parse_bapcod_log,
    "rcsp_solver": parse_rcsp_solver_log,
    "erca_solver": parse_erca_log,
}


def run_solver(command: str, log_file: Path, result_file: Optional[Path] = None):
    full_cmd = f"""
    ulimit -v {MEM_LIMIT_KB}
    ulimit -t {TIME_LIMIT_SEC}
    timeout {TIME_LIMIT_SEC} {command} > {log_file} 2>&1
    """
    print(full_cmd)
    subprocess.run(full_cmd, shell=True, executable="/bin/bash")

    if result_file is not None and result_file.exists():
        with log_file.open("a", encoding="utf-8") as log_f, result_file.open("r", encoding="utf-8") as res_f:
            log_f.write("\n===== ERCA result.txt =====\n")
            log_f.write(res_f.read())
            log_f.write("\n===== END result.txt =====\n")


def format_result_tuple(value) -> str:
    if value is None:
        return ""
    search_time, total_time, path_size = value
    return f"({search_time:.6g},{total_time:.6g},{path_size})"


def write_detailed_csv(
    path: Path,
    instance_records: List[Dict[str, Any]],
    solver_results: Dict[str, Dict[str, tuple]],
) -> None:
    with path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        header = ["instance", "nb_resources", "city", "graph_file"] + SOLVER_ORDER
        writer.writerow(header)

        for rec in instance_records:
            row = [
                rec["instance_name"],
                rec["nb_resources"],
                rec["city"],
                rec["graph_file"],
            ]
            for solver_name in SOLVER_ORDER:
                val = solver_results.get(solver_name, {}).get(rec["instance_name"])
                row.append(format_result_tuple(val))
            writer.writerow(row)



def write_detailed_csv_general(
    path: Path,
    instance_records: List[Dict[str, Any]],
    solver_results: Dict[str, Dict[str, tuple]],
) -> None:
    with path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        header = ["instance", "nb_d_resource", "nb_nd_resource", "city", "graph_file"] + SOLVER_ORDER
        writer.writerow(header)

        for rec in instance_records:
            nb_d = 0
            nb_nd = 0
            disposable = re.search(r"(\d)+d_", rec["instance_name"])
            non_disposable = re.search(r"(\d)+nd_", rec["instance_name"])

            if disposable:
                nb_d = int(disposable.group(1))

            if non_disposable:
                nb_nd = int(non_disposable.group(1))
            
            row = [
                rec["instance_name"],
                nb_d,
                nb_nd,
                rec["city"],
                rec["graph_file"],
            ]
            for solver_name in SOLVER_ORDER:
                val = solver_results.get(solver_name, {}).get(rec["instance_name"])
                row.append(format_result_tuple(val))
            writer.writerow(row)


def write_summary_csv(
    path: Path,
    search_times: Dict[str, Dict[str, float]],
    total_times: Dict[str, Dict[str, float]],
) -> None:
    with path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["metric"] + SOLVER_ORDER)

        search_row = ["average_search_time"]
        total_row = ["average_total_time"]

        for solver_name in SOLVER_ORDER:
            s_vals = list(search_times.get(solver_name, {}).values())
            t_vals = list(total_times.get(solver_name, {}).values())

            search_row.append(sum(s_vals) / len(s_vals) if s_vals else "")
            total_row.append(sum(t_vals) / len(t_vals) if t_vals else "")

        writer.writerow(search_row)
        writer.writerow(total_row)


def main():
    all_instance_records = []

    for city in CITIES:
        instance_dir = INSTANCE_DIR / city
        instance_records = {}
        if GENERAL_RCSP:
            instance_records = discover_instances_general(instance_dir, city)
        else:
            instance_records = discover_instances(instance_dir, city)
        
        if not instance_records:
            raise ValueError(f"No instance files found in {instance_dir}")
        
        all_instance_records.extend(instance_records)

    search_times: Dict[str, Dict[str, float]] = {name: {} for name in SOLVER_ORDER}
    total_times: Dict[str, Dict[str, float]] = {name: {} for name in SOLVER_ORDER}
    solver_results: Dict[str, Dict[str, tuple]] = {name: {} for name in SOLVER_ORDER}

    for solver_name in SOLVER_ORDER:
        print(f"\n================ Running {solver_name} ================\n")
        
        if GENERAL_RCSP:
            solver = SOLVERS_GENERAL[solver_name]
            for idx, rec in enumerate(all_instance_records):
                graph_path = rec["instance"]
                cmd_kwargs = {
                    "graph_path": graph_path,
                }
                cmd = solver["cmd"].format(**cmd_kwargs)
                log_file = LOG_DIR / f"{solver_name}_{idx:04d}.log"

                print(f"[{solver_name}] {idx+1}/{len(all_instance_records)} {rec['instance']}")
                run_solver(cmd, log_file, None)

                parser = PARSERS[solver["parser"]]
                times = parser(log_file)

                if times is not None:
                    search_time, total_time, path_size = times
                else:
                    search_time, total_time, path_size = TIME_LIMIT_SEC, TIME_LIMIT_SEC, 0

                search_times[solver_name][rec["instance_name"]] = search_time
                total_times[solver_name][rec["instance_name"]] = total_time
                solver_results[solver_name][rec["instance_name"]] = (search_time, total_time, path_size)

                print(f" -> search time: {search_time}")
                print(f" -> total time: {total_time}")
                print(f" -> path size: {path_size}")

                write_detailed_csv_general(DETAILED_CSV, all_instance_records, solver_results)

                print(f"\nUpdated {DETAILED_CSV}")
                print(f"Updated {SUMMARY_CSV}")
        else:
            solver = SOLVERS[solver_name]

            for idx, rec in enumerate(all_instance_records):
                graph_file = rec["graph_file"]
                erca_files = rec["erca_files"]
                source = rec["source"]
                target = rec["target"]
                rl = rec["rl"]

                if DROP_FIRST_LIMIT and len(rl) > 0:
                    rl = rl[1:]

                rl_str = " ".join(map(str, rl))

                s = source
                t = target
                cmd_kwargs = {
                    "source": s,
                    "target": t,
                    "rl": rl_str,
                    "graph_path": graph_file,
                }

                result_file = None
                if solver_name == "ERCA":
                    result_file = LOG_DIR / f"{rec['instance_name']}_result.txt"
                    cmd_kwargs["result_file"] = str(result_file)
                    s += 1
                    t += 1
                    erca_graphs = " ".join(erca_files)
                    cmd_kwargs.update({
                        "source": s,
                        "target": t,
                        "nb_resources": len(erca_files),
                        "erca_graphs": erca_graphs,
                    })
                elif solver_name == "BaPCod":
                    cmd_kwargs["rl"] = f"10000000 {rl_str}"

                cmd = solver["cmd"].format(**cmd_kwargs)
                log_file = LOG_DIR / f"{solver_name}_{idx:04d}.log"

                print(f"[{solver_name}] {idx+1}/{len(all_instance_records)} {rec['instance_name']}")
                run_solver(cmd, log_file, result_file)

                parser = PARSERS[solver["parser"]]
                if solver_name == "ERCA":
                    times = parser(log_file, result_file)
                else:
                    times = parser(log_file)

                if times is not None:
                    search_time, total_time, path_size = times
                else:
                    search_time, total_time, path_size = TIME_LIMIT_SEC, TIME_LIMIT_SEC, 0

                search_times[solver_name][rec["instance_name"]] = search_time
                total_times[solver_name][rec["instance_name"]] = total_time
                solver_results[solver_name][rec["instance_name"]] = (search_time, total_time, path_size)

                print(f" -> search time: {search_time}")
                print(f" -> total time: {total_time}")
                print(f" -> path size: {path_size}")

                write_detailed_csv(DETAILED_CSV, all_instance_records, solver_results)
                write_summary_csv(SUMMARY_CSV, search_times, total_times)

                print(f"\nUpdated {DETAILED_CSV}")
                print(f"Updated {SUMMARY_CSV}")


if __name__ == "__main__":

    params = sys.argv[0:]

    GENERAL_RCSP = False
    if len(params) > 1 and params[1] == "--general":
        print("Run general experiments")
        GENERAL_RCSP = True
    else:
        print("Run classical experiments")

    if GENERAL_RCSP:
        SOLVER_ORDER = [
            "IRCA_WITHOUT_HEURISTIC", 
            "IRCA_HEURISTIC", 
            "BaPCod",
        ]
        INSTANCE_DIR = Path("instances/general_rcsp")
        LOG_DIR = Path("logs_general")
        DETAILED_CSV = Path("detailed_results_general.csv")
        SUMMARY_CSV = Path("results_general.csv")
    else:
        SOLVER_ORDER = [
            "IRCA", 
            "ERCA", 
            "NWRCA", 
            "BaPCod",
            "IRCA_WO_OPTIM",
        ]

    main()
import csv

def load_nwrca_map(second_csv_path):
    """
    Read the second CSV and build:
    instance -> NWRCA value
    """
    nwrca_by_instance = {}

    with open(second_csv_path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            instance = row["instance"].strip()
            nwrca_by_instance[instance] = row["IRCA_WO_OPTIM"]

    return nwrca_by_instance


def replace_nwrca(first_csv_path, second_csv_path, output_csv_path):
    nwrca_by_instance = load_nwrca_map(second_csv_path)

    with open(first_csv_path, newline="", encoding="utf-8") as fin, \
         open(output_csv_path, "w", newline="", encoding="utf-8") as fout:

        reader = csv.DictReader(fin)
        fieldnames = reader.fieldnames

        if fieldnames is None:
            raise ValueError("First CSV has no header")

        writer = csv.DictWriter(fout, fieldnames=fieldnames)
        writer.writeheader()

        for row in reader:
            instance = row["instance"].strip()

            if instance in nwrca_by_instance:
                row["IRCA_WO_OPTIM"] = nwrca_by_instance[instance]

            writer.writerow(row)


if __name__ == "__main__":
    first_csv = "results_global.csv"     # the CSV with all columns
    second_csv = "wo_opti.csv"    # the CSV containing the updated NWRCA
    output_csv = "merged.csv"   # result

    replace_nwrca(first_csv, second_csv, output_csv)
    print(f"Written to {output_csv}")
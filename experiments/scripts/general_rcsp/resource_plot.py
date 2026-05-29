import pandas as pd
import matplotlib.pyplot as plt
import ast

df = pd.read_csv('merged.csv')

plt.rcParams.update({'font.size': 21})


def extract_first_val(val_str):
    try:
        return float(ast.literal_eval(val_str)[0])
    except:
        return None

methods = ['IRCA_HEURISTIC', 'IRCA_WITHOUT_HEURISTIC', 'BaPCod']
for method in methods:
    df[method] = df[method].apply(extract_first_val)

df['resource_tuple'] = list(zip(df['nb_nd_resource'], df['nb_d_resource']))

grouped = df.groupby('resource_tuple')[methods].mean().reset_index()
grouped = grouped.sort_values(by='resource_tuple')
grouped['x_labels'] = grouped['resource_tuple'].apply(lambda x: str(x))

colors = ['blue', 'orange', 'red']
markers = ["x", "o", "+"]
line_styles = ["dotted", "dashed", "dashdot"]

name_dict = {
    "BaPCod": "BaPCod",
    "IRCA_WITHOUT_HEURISTIC": "IRCA*",
    "IRCA_HEURISTIC": "IRCA* h",
}

plt.figure(figsize=(8, 6))

for method, color, marker, ls in zip(methods, colors, markers, line_styles):
    plt.plot(
        grouped['x_labels'], 
        grouped[method], 
        label=name_dict[method], 
        color=color, 
        marker=marker, 
        linestyle=ls, 
        markersize=12,
        linewidth=2
    )

plt.xlabel('Resources (nd,d)')
plt.ylabel('Time (s)')
plt.legend()
plt.xticks(rotation=90, ha='right')
plt.grid(True, linestyle='--', alpha=0.6)
plt.tight_layout()

plt.savefig('general_rcsp_plot.pdf')
plt.show()
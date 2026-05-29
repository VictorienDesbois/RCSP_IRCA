import pandas as pd
import matplotlib.pyplot as plt
import ast
import os

df = pd.read_csv('results_global.csv')

df['nb_resources'] = pd.to_numeric(df['nb_resources'], errors='coerce')
df = df.dropna(subset=['nb_resources'])
df['nb_resources'] = df['nb_resources'].astype(int)

def extract_first_val(val_str):
    if pd.isna(val_str): return None
    clean_str = str(val_str).replace('"', '').replace("'", "").strip()
    try:
        res = ast.literal_eval(clean_str)
        if isinstance(res, (tuple, list)):
            return float(res[0])
        return float(res)
    except:
        try:
            return float(clean_str.split(',')[0].replace('(', '').strip())
        except:
            return None

methods = ["IRCA", "NWRCA", "ERCA", "BaPCod"]
for method in methods:
    df[method] = df[method].apply(extract_first_val)

unique_cities = df['city'].unique()
df['city'] = pd.Categorical(df['city'], categories=unique_cities, ordered=True)

grouped = df.groupby(['city', 'nb_resources'], observed=True)[methods].mean().reset_index()
grouped = grouped.sort_values(by=['city', 'nb_resources'])

grouped['x_labels'] = grouped.apply(lambda row: f"({row['city']}, {row['nb_resources']})", axis=1)

plt.rcParams.update({'font.size': 21})
colors = ['blue', 'springgreen', 'orange', 'red']
markers = ["x", "o", "+", "*"]
line_styles = ["dotted", "dashed", "dashdot", "solid"]

name_dict = {
    "BaPCod": "BaPCod",
    "IRCA": "IRCA*",
    "ERCA": "ERCA*",
    "NWRCA": "NWRCA*",
}

plt.figure(figsize=(10, 8)) 

for method, color, marker, ls in zip(methods, colors, markers, line_styles):
    plt.plot(
        grouped['x_labels'], 
        grouped[method], 
        label=name_dict.get(method, method), 
        color=color, 
        marker=marker, 
        linestyle=ls, 
        markersize=12,
        linewidth=2
    )

plt.xlabel('(City, Resources)')
plt.ylabel('Time (s)')
plt.xticks(rotation=45, ha='right')
plt.legend()
plt.grid(True, linestyle='--', alpha=0.6)
plt.tight_layout()

plt.savefig('city_resource_plot.pdf')
plt.show()
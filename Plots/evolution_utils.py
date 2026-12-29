import os 
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
from pathlib import Path

def find_evolution_csvs(
    set, 
    metaheuristic, 
    instance_id, 
    base_dir
):
    folder = Path(base_dir) / f'Set{set.upper()}' / metaheuristic.upper() / f'{set.upper()}{instance_id}'
   
    if not folder.exists():
        print(f'[WARNING] A pasta {folder} nao existe!')
        return None
    
    pattern = f'evolution_{set}{instance_id}*.csv'
    evolution_files = sorted(folder.glob(pattern))
    if not evolution_files:
        print(f'[WARNING] Nenhum arquivo "{pattern}" encontrado na pasta {folder}.') 
        return None
    
    return evolution_files

def agg_evolutions(
    evolution_files,
):
    series_list = []
    for i, file in enumerate(evolution_files):
        df = pd.read_csv(file)
        
        series = df.set_index('Iteration')['Makespan'].rename(f'run_{i}')
        series_list.append(series)
       
    combined = pd.concat(series_list, axis=1).sort_index().ffill()
    combined.index.name = "Iteration"

    df = combined.reset_index().melt(
        id_vars="Iteration",
        var_name="run",
        value_name="Makespan",
    )
    return df 

def plot_makespan_evolution(
    df,
    set = 'A',
    instance_id = 1,
    metaheuristic = 'VNS',
    save = False, 
    optimum = None,
):
    fig, ax = plt.subplots(figsize=(10, 6), dpi=300)

    sns.lineplot(
        data=df,
        x="Iteration",
        y="Makespan",
        estimator="mean",
        errorbar=("pi", 100),  
        linewidth=2.0,
        ax=ax,
        label="Makespan médio",
    )

    if optimum is not None:
        ax.axhline(
            optimum,
            linestyle='--',
            linewidth=1.5,
            color='green',
            label=f'Makespan Otimo',
        )
        
    plt.title(
        f'Evolução do Makespan - Instância {set.upper()}{instance_id} (MT+{metaheuristic.upper()})', 
        fontweight='bold', 
        fontsize=18,
        loc='left',
        pad=25
    )

    plt.xlabel('Iteração', fontsize=16)
    plt.ylabel('Makespan', fontsize=16)

    top_lim = df['Makespan'].max() * 1.2 
    bot_lim = df['Makespan'].min() * 0.8 
    ax.set_ylim(bottom=bot_lim, top=top_lim )
    ax.set_xlim(left=0)

    ax.grid(True, alpha=0.2)
    sns.despine(ax=ax)

    ax.legend(
        frameon=True,
        fontsize=14
    )

    plt.xticks(fontsize=14)
    plt.yticks(fontsize=14)

    ax.xaxis.grid(True, linestyle='--', alpha=0.15, color='gray')
    ax.yaxis.grid(True, linestyle='--', alpha=0.15, color='gray')
    
    fig.tight_layout()
    
    if not save: 
        fig.show() 
    else:
        output_dir = Path(f'Set{set}') / metaheuristic.upper() 
        os.makedirs(output_dir, exist_ok=True)
        output_file = output_dir / f'{set}{instance_id}.png'
        
        fig.savefig(output_file)
    
    plt.close()
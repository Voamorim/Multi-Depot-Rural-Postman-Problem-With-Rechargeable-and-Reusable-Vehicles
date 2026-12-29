from evolution_utils import *

ROOT_DIR = Path('..')
BASE_DIR = ROOT_DIR / 'Results' / 'Evolution'

def plot_all(ids, set):
    for id in ids:
        vns_csvs = find_evolution_csvs (set, 'VNS', id, BASE_DIR)
        alns_csvs = find_evolution_csvs (set, 'ALNS', id, BASE_DIR)
       
        if vns_csvs is not None: 
            df_vns = agg_evolutions(vns_csvs)
            plot_makespan_evolution(df_vns, set, id, 'VNS', True)
            
        if alns_csvs is not None: 
            df_alns = agg_evolutions(alns_csvs)
            plot_makespan_evolution(df_alns, set, id, 'ALNS', True)
    
def main():
    setA = [x for x in range(1, 24)] 
    setsBC = [x for x in range(1, 9) if x not in set([5, 7])]
   
    plot_all(setA, 'A')
    plot_all(setsBC, 'B')
    plot_all(setsBC, 'C')

if __name__ == '__main__':
    main()
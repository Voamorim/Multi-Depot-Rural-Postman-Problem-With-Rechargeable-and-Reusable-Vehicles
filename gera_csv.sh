#!/usr/bin/env bash

cd "$(dirname "$0")/Src" || exit 1
make

mkdir -p ../Results
CSV_OUT="../Results/resultados.csv"
echo "instancia,mt_fo,mt_feasible,vns_fo,vns_feasible,alns_fo,alns_feasible" > "$CSV_OUT"

for s in A B C; do
    for file in $(ls ../Instances/ParsedInstances/Instances/Set${s}/${s}[0-9]*.txt | sort -V); do
        name=$(basename "$file" .txt)
        id=${name#$s}
        [[ "$id" =~ ^[0-9]+$ ]] || continue

        echo "Rodando $name..."
        out=$(./Binary/main -s "$s" -i "$id" 2>&1)

        mt_fo=$(echo "$out"     | awk '/^(MT )?FO:/ {print $NF}')
        mt_feas=$(echo "$out"   | awk '/^Feasible\?/ {print $NF}')
        vns_fo=$(echo "$out"    | awk '/^VNS FO/ {print $NF}')
        vns_feas=$(echo "$out"  | awk '/^VNS FO/ {getline; if ($1 == "FEASIBLE") print $NF}')
        alns_fo=$(echo "$out"   | awk '/^ALNS FO/ {print $NF}')
        alns_feas=$(echo "$out" | awk '/^ALNS FO/ {getline; if ($1 == "FEASIBLE") print $NF}')

        line="${name},${mt_fo:-ERR},${mt_feas:-ERR},${vns_fo:-ERR},${vns_feas:-ERR},${alns_fo:-ERR},${alns_feas:-ERR}"
        echo "$line" >> "$CSV_OUT"
    done
done

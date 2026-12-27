#!/bin/bash
set -euo pipefail
chain="$1"
profile_test="$2"
plan="results/remaining-measurements.csv"
[[ "$chain" =~ ^[0-9]+$ && "$profile_test" =~ ^[0-9]+$ ]]
bash -n scripts/run-config.slurm
bash -n scripts/overlap.slurm
if [[ -e "$plan" ]]; then echo "Plan already exists: inspect before resubmitting" >&2; exit 1; fi
printf 'job,measurement,p,cpus_per_rank,progress,parts,repeats,dependency\n' > "$plan"
for p in 8 16 32; do
    job=$(sbatch --parsable --dependency=afterok:"$chain" --ntasks="$p" --cpus-per-task=2 --job-name="knn-scale-$p" scripts/run-config.slurm personal all 1 1)
    printf '%s,scaling,%s,2,1,all,1,%s\n' "$job" "$p" "$chain" >> "$plan"
    chain="$job"
done
job=$(sbatch --parsable --dependency=afterok:"$chain" --ntasks=64 --cpus-per-task=2 --job-name=knn-repeat scripts/run-config.slurm personal 3 1 4)
printf '%s,repetitions,64,2,1,3,4,%s\n' "$job" "$chain" >> "$plan"
chain="$job"
job=$(sbatch --parsable --dependency=afterok:"$chain" --ntasks=64 --cpus-per-task=2 --job-name=knn-off64 scripts/run-config.slurm personal 1 0 1)
printf '%s,progress-off,64,2,0,1,1,%s\n' "$job" "$chain" >> "$plan"
chain="$job"
job=$(sbatch --parsable --dependency=afterok:"$chain" --ntasks=128 --cpus-per-task=1 --job-name=knn-off128 scripts/run-config.slurm personal 1 0 1)
printf '%s,progress-off,128,1,0,1,1,%s\n' "$job" "$chain" >> "$plan"
chain="$job"
job=$(sbatch --parsable --dependency=afterok:"$chain:$profile_test" scripts/overlap.slurm)
printf '%s,overlap,64,2,mixed,1,1,%s:%s\n' "$job" "$chain" "$profile_test" >> "$plan"
cat "$plan"

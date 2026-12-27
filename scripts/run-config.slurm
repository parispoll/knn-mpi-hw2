#!/bin/bash -l
#SBATCH --job-name=knn-config
#SBATCH --partition=rome
#SBATCH --ntasks=64
#SBATCH --cpus-per-task=2
#SBATCH --mem-per-cpu=1G
#SBATCH --time=03:00:00
#SBATCH --output=knn-config-%j.out
# Example: sbatch --ntasks=8 scripts/run-config.slurm personal all 1 1
# Arguments: DATA PART|all PROGRESS(0|1) REPEATS
set -euo pipefail
cd "${SLURM_SUBMIT_DIR:?}"
source /mnt/apps/share/pds-data/sw/env.sh
data="${1:?DATA required}"
selection="${2:-all}"
progress="${3:-1}"
repeats="${4:-1}"
[[ "$progress" == 0 || "$progress" == 1 ]]
[[ "$repeats" =~ ^[1-9][0-9]*$ ]]
[[ "$data" == personal || "$data" == mnist || "$data" == sift1m || "$data" == gist1m ]]
if [[ "$selection" == all ]]; then parts=(1 2 3); else
    [[ "$selection" =~ ^[123]$ ]]
    parts=("$selection")
fi
tasks="${SLURM_NTASKS:?}"
cpus="${SLURM_CPUS_PER_TASK:?}"
(( tasks * cpus <= 128 ))
if [[ "$progress" == 1 ]]; then (( cpus >= 2 )); fi
export MPIR_CVAR_ASYNC_PROGRESS="$progress"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
export UCX_NET_DEVICES=ens10f0np0 UCX_TLS=tcp,sm,self
run="results/config-${SLURM_JOB_ID}"
out="/scratch/p/paripoll/knn-hw2/${SLURM_JOB_ID}"
mkdir -p "$run" "$out"
printf 'job,step,data,part,p,thread,total,compute_max,wait_max,reduction_max\n' > "$run/times.csv"
sha256sum knn src/*.c src/*.h > "$run/source-sha256.txt"
scontrol show job "$SLURM_JOB_ID" -o > "$run/allocation.txt"
printf 'data=%s parts=%s progress=%s repeats=%s tasks=%s cpus=%s UCX_NET_DEVICES=%s UCX_TLS=%s\n' \
    "$data" "$selection" "$progress" "$repeats" "$tasks" "$cpus" "$UCX_NET_DEVICES" "$UCX_TLS" > "$run/configuration.txt"
for ((rep=1; rep<=repeats; rep++)); do
    for part in "${parts[@]}"; do
        log="$run/part-${part}-rep${rep}.log"
        echo "START data=$data part=$part rep=$rep at $(date -Is)"
        srun --ntasks="$tasks" --cpus-per-task="$cpus" --cpu-bind=cores \
            ./knn "$data" "$part" "$out/part-${part}-rep${rep}.mat" | tee "$log"
        sed -n 's/^CSV,//p' "$log" >> "$run/times.csv"
        echo "END part=$part rep=$rep at $(date -Is)"
    done
done
sacct -j "$SLURM_JOB_ID" --format=JobID,State,ExitCode,Elapsed,NTasks,AllocCPUS,MaxRSS -P > "$run/accounting-initial.txt"
echo "CONFIG_COMPLETE $run; output=$out"

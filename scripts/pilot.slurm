#!/bin/bash -l
#SBATCH --job-name=knn-pilot
#SBATCH --partition=batch
#SBATCH --ntasks=4
#SBATCH --cpus-per-task=1
#SBATCH --mem-per-cpu=512M
#SBATCH --time=00:05:00
#SBATCH --output=knn-pilot-%j.out
set -euo pipefail
cd "${SLURM_SUBMIT_DIR:?Submit from repository root}"
source /mnt/apps/share/pds-data/sw/env.sh
export MPIR_CVAR_ASYNC_PROGRESS=0
make knn test_serial test_partition test_ring_mpi
mkdir -p "results/pilot-${SLURM_JOB_ID}"
pilot="results/pilot-${SLURM_JOB_ID}"
srun --ntasks=1 --cpus-per-task=1 ./test_serial
srun --ntasks=1 --cpus-per-task=1 ./test_partition
printf 'job,step,data,part,p,thread,total,compute_max,wait_max,reduction_max\n' > "$pilot/times.csv"
for p in 1 3 4; do
    for part in 1 2 3; do
        srun --ntasks="$p" --cpus-per-task=1 ./test_ring_mpi 17 2 10 "$part"
        srun --ntasks="$p" --cpus-per-task=1 ./knn personal "$part" \
            "$pilot/part-${part}-p${p}.mat" 257 64 | tee "$pilot/part-${part}-p${p}.log"
        sed -n 's/^CSV,//p' "$pilot/part-${part}-p${p}.log" >> "$pilot/times.csv"
    done
done
# Minimum valid n for k=10, with uneven shares.
srun --ntasks=4 --cpus-per-task=1 ./test_ring_mpi 11 2 10 3
echo "Pilot files saved in $pilot; these are SMALL tests, not assignment benchmarks."

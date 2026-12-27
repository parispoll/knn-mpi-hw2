#!/bin/bash -l
#SBATCH --job-name=knn-benchmark
#SBATCH --partition=rome
#SBATCH --ntasks=64
#SBATCH --cpus-per-task=2
#SBATCH --mem-per-cpu=1G
#SBATCH --time=00:30:00
#SBATCH --output=knn-benchmark-%j.out
set -euo pipefail
cd "${SLURM_SUBMIT_DIR:?}"
source /mnt/apps/share/pds-data/sw/env.sh
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
export MPIR_CVAR_ASYNC_PROGRESS=1
export UCX_NET_DEVICES=ens10f0np0 UCX_TLS=tcp,sm,self
data="${1:-mnist}"
run="results/benchmark-${SLURM_JOB_ID}"
out="/scratch/p/paripoll/knn-hw2/${SLURM_JOB_ID}"
mkdir -p "$run" "$out"
printf 'job,step,data,part,p,thread,total,compute_max,wait_max,reduction_max
' > "$run/times.csv"
sha256sum knn src/*.c src/*.h > "$run/source-sha256.txt"
for part in 1 2 3; do
    echo "START data=$data part=$part at $(date -Is)"
    srun --ntasks=64 --cpus-per-task=2 --cpu-bind=cores ./knn "$data" "$part" "$out/part-$part.mat" | tee "$run/part-$part.log"
    sed -n 's/^CSV,//p' "$run/part-$part.log" >> "$run/times.csv"
    echo "END part=$part at $(date -Is)"
done
sacct -j "$SLURM_JOB_ID" --format=JobID,State,ExitCode,Elapsed,NTasks,AllocCPUS,MaxRSS -P > "$run/accounting-initial.txt"
echo "BENCHMARK_COMPLETE $run; output=$out"

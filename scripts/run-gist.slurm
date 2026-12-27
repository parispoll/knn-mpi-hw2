#!/bin/bash -l
#SBATCH --job-name=knn-gist-part3
#SBATCH --partition=rome
#SBATCH --ntasks=64
#SBATCH --cpus-per-task=2
#SBATCH --mem-per-cpu=1G
#SBATCH --time=12:00:00
#SBATCH --output=knn-gist-%j.out
set -euo pipefail
cd /home/p/paripoll/knn-hw2-run
source /mnt/apps/share/pds-data/sw/env.sh
export MPIR_CVAR_ASYNC_PROGRESS=1 OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
export UCX_NET_DEVICES=ens10f0np0 UCX_TLS=tcp,sm,self
export SLURM_EXPORT_ENV=ALL
run="results/gist-${SLURM_JOB_ID}"
out="/scratch/p/paripoll/knn-hw2/${SLURM_JOB_ID}"
mkdir "$run" "$out"
sha256sum knn_gist src/*.c src/*.h > "$run/source-sha256.txt"
scontrol show job "$SLURM_JOB_ID" -o > "$run/allocation.txt"
printf '%s\n' 'GIST ONLY: knn_gist, SIMD_FLAGS from Makefile; double precision; changed reduction order; other 25 timings use original O2 build.' > "$run/build-variant.txt"
printf 'job,step,data,part,p,thread,total,compute_max,wait_max,reduction_max\n' > "$run/times.csv"
echo "START GIST part3 $(date -Is)"
srun --ntasks=64 --cpus-per-task=2 --cpu-bind=cores ./knn_gist gist1m 3 "$out/part-3.mat" | tee "$run/part-3.log"
sed -n 's/^CSV,//p' "$run/part-3.log" >> "$run/times.csv"
sacct -j "$SLURM_JOB_ID" --format=JobID,State,ExitCode,Elapsed,NTasks,AllocCPUS,MaxRSS -P > "$run/accounting-initial.txt"
echo "GIST_COMPLETE $(date -Is)"

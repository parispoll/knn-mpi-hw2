#!/bin/bash -l
#SBATCH --job-name=knn-overlap
#SBATCH --partition=rome
#SBATCH --ntasks=64
#SBATCH --cpus-per-task=2
#SBATCH --mem-per-cpu=1G
#SBATCH --time=01:00:00
#SBATCH --output=knn-overlap-%j.out
set -euo pipefail
cd "${SLURM_SUBMIT_DIR:?}"
source /mnt/apps/share/pds-data/sw/env.sh
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
export UCX_NET_DEVICES=ens10f0np0 UCX_TLS=tcp,sm,self
run="results/overlap-${SLURM_JOB_ID}"
out="/scratch/p/paripoll/knn-hw2/${SLURM_JOB_ID}"
mkdir -p "$run" "$out"
printf 'job,step,data,p,thread,mode,seconds\n' > "$run/overlap.csv"
printf 'job,step,data,part,p,thread,total,compute_max,wait_max,reduction_max\n' > "$run/times.csv"
sha256sum knn overlap_profile src/*.c src/*.h > "$run/source-sha256.txt"
scontrol show job "$SLURM_JOB_ID" -o > "$run/allocation.txt"
for mode in compute comm; do
    if [[ "$mode" == compute ]]; then export MPIR_CVAR_ASYNC_PROGRESS=0
    else export MPIR_CVAR_ASYNC_PROGRESS=1; fi
    srun --ntasks=64 --cpus-per-task=2 --cpu-bind=cores ./overlap_profile "$mode" | tee "$run/$mode.log"
    sed -n 's/^PROFILE,//p' "$run/$mode.log" >> "$run/overlap.csv"
done
export MPIR_CVAR_ASYNC_PROGRESS=1
srun --ntasks=64 --cpus-per-task=2 --cpu-bind=cores ./knn personal 1 "$out/both.mat" | tee "$run/both.log"
sed -n 's/^CSV,//p' "$run/both.log" >> "$run/times.csv"
awk -F, '$1=="CSV" {printf "%s,%s,%s,%s,%s,both,%s\n",$2,$3,$4,$6,$7,$8}' "$run/both.log" >> "$run/overlap.csv"
sacct -j "$SLURM_JOB_ID" --format=JobID,State,ExitCode,Elapsed,NTasks,AllocCPUS,MaxRSS -P > "$run/accounting-initial.txt"
echo OVERLAP_COMPLETE

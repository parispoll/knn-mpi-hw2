#!/bin/bash -l
#SBATCH --job-name=knn-gist-prepare
#SBATCH --partition=batch
#SBATCH --ntasks=4
#SBATCH --cpus-per-task=1
#SBATCH --mem-per-cpu=1G
#SBATCH --time=00:20:00
#SBATCH --output=knn-gist-prepare-%j.out
set -euo pipefail
controller_dir="${SLURM_SUBMIT_DIR:?}"
cd /home/p/paripoll/knn-hw2-run
mkdir results/gist-preparation-once
unzip -o "$controller_dir/gist-update.zip" > results/gist-preparation-once/unpack.log
source /mnt/apps/share/pds-data/sw/env.sh
export SLURM_EXPORT_ENV=ALL SBATCH_EXPORT=ALL
# batch nodes can use eno1 rather than the rome interface ens10f0np0.
# This pilot stays on one node; leave the device selection to UCX here.
unset UCX_NET_DEVICES
export UCX_TLS=tcp,sm,self
export MPIR_CVAR_ASYNC_PROGRESS=0 OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
sha256sum knn > results/gist-preparation-once/baseline-before.sha256
make knn_gist test_serial_simd test_ring_simd > results/gist-preparation-once/build.log 2>&1
srun --ntasks=1 --cpus-per-task=1 ./test_serial_simd
for p in 1 3 4; do
    for part in 1 2 3; do
        srun --ntasks="$p" --cpus-per-task=1 ./test_ring_simd 17 2 10 "$part"
    done
done
srun --ntasks=4 --cpus-per-task=1 ./test_ring_simd 11 2 10 3
pilot="/scratch/p/paripoll/knn-hw2/gist-pilot-${SLURM_JOB_ID}"
mkdir "$pilot"
# Tiny synthetic data only: this is not a full GIST execution or benchmark.
srun --ntasks=4 --cpus-per-task=1 ./knn_gist personal 3 "$pilot/part-3.mat" 257 960
module load gcc/14.2.0 python/3.12.5
.venv-check/bin/python tests/validate_personal_output.py "$pilot/part-3.mat" 257 960
sha256sum -c results/gist-preparation-once/baseline-before.sha256
unset SLURM_MEM_PER_NODE SLURM_MEM_PER_CPU SLURM_MEM_PER_GPU
job=$(sbatch --export=ALL --parsable scripts/run-gist.slurm)
printf 'gist_job=%s\n' "$job" | tee results/gist-preparation-once/submitted.txt
validator=$(sbatch --export=ALL --parsable --dependency=afterok:"$job" scripts/validate-gist.slurm "$job")
printf 'validator_job=%s\n' "$validator" | tee -a results/gist-preparation-once/submitted.txt
echo GIST_PIPELINE_SUBMITTED

# Verified Aristotle runs

## Latest checkpoint — scaling and remaining scheduled measurements COMPLETE

- Refreshed dashboard showed no active old jobs. Completion was established from actual CSV and sacct, not from absence in the dashboard.
- Jobs 2829614 (p=8), 2829615 (p=16), 2829616 (p=32), 2829617 (four Part 3 repetitions), 2829618/19 (progress off), 2829620 (overlap) all COMPLETED 0:0.
- Collector 2829621 reported `COLLECTED 25 full-search rows into times.csv; pilot/profile references excluded`. Local canonical CSV and results mirror now contain those 25 rows.
- p=8 Parts 1/2/3: 3158.187205039 / 3280.404860131 / 3729.007654407 s.
- p=16 Parts 1/2/3: 1793.285215414 / 1551.245914391 / 1632.448719477 s.
- p=32 Parts 1/2/3: 555.819698000 / 710.791021653 / 812.822064274 s.
- Five Part 3 p=64 runs: mean 259.0373592934 s, sample SD 8.6981523385 s, CV 3.3579%.
- The 128-core Part 1 comparison measured 237.340315597 s (64x2 progress on), 200.297478362 s (64x2 off), 120.990780116 s (128x1 off).
- Overlap reference: compute 199.837927111 s, communication 0.968695299 s, both 230.118627322 s. This does not demonstrate positive overlap benefit; do not report an invented hidden percentage.
- New output validation 2830545 failed only because both.mat was omitted by a filename glob. Corrected validation 2830546 PASSED for 17 files, all-row agreement and eight independently checked queries. See mistakes 16–18 for this and local reporting environment errors.
- Downloaded the validated baseline personal MAT as template/knn-personal.mat, 83889440 bytes; SHA256 B5E666E2EFDB86D8E297CC5F46CB91B02BD3A0B371C05BE3C298CC72F39AA6A1. Added an explicit gitignore exception; it has not yet been committed/pushed.
- Saved real sacct accounting in results/accounting-full-measurements.txt. Added reproducible analysis script and updated report-draft.md.
- Still outstanding: GIST performance work/one required run, graphs, final 4-page PDF, 5 slides, complete AI dialog export, GitHub synchronization. No e-learning submission.

## Latest observation — 2026-12-23, scaling still in progress

- Dashboard refreshed: p=8 job **2829614** RUNNING at **00:21:03** elapsed job time. This is not a completed algorithm timing.
- `knn-config-2829614.out` contains only `START data=personal part=1 rep=1 at 2026-12-23T06:25:24+02:00`; the Part 1 log is still empty. No new error was visible, but completion is not established.
- p=16 **2829615** and p=32 **2829616** are queued; no timings exist yet for these configurations.
- Repetitions **2829617**, progress-off **2829618/19**, overlap **2829620**, collector **2829621** are also queued in the existing chain. No duplicate jobs submitted.
- Root remote `times.csv` has not been generated yet; the downstream collector has not run. Canonical local CSV remains the nine completed measurements.
- Prepared `template/report-draft.md` using verified implementation details and measured results, explicitly marking outstanding sections. No new execution error found in this check.

## Latest checkpoint — SIFT computation finished, validator repaired

- SIFT Part 2 **2829611** completed: **4966.034701715 s** (82m46s); MAT output OK. Log ended at 2026-12-22 18:08:54.
- SIFT Part 3 **2829612** completed: **3873.635969494 s** (64m34s); MAT output OK. Log ended at 2026-12-22 19:24:40.
- Combined with Part 1 **5703.144042901 s**, all three full-search computations have finished. Validation 2830020 subsequently passed, as detailed below.
- Validator **2829613** failed before checking data because `python/3.12.5` requires the GCC module hierarchy. Fixed to `module load gcc/14.2.0 python/3.12.5`; recorded as mistake 15.
- Repair controller **2830019** submitted corrected validator **2830020** and successfully changed the existing p=8 job **2829614** to `Dependency=afterok:2830020`. Exact updated dependency was read from `results/repair-sift-validation-2829613/scaling-dependency.txt`.
- New validator **2830020** PASSED: all three MAT files passed full structural/cross-part agreement checks for 1000000 rows. All 8 sampled queries passed independent exhaustive reference checks against all candidates. Final log: `PASS large validation: sift1m, 3 files, 1000000 rows; 8 rows independently checked against all candidates`.
- Existing p=8 job **2829614** then started and was observed RUNNING at 27 seconds. The following p=16/p=32/repetition/progress-off/overlap/collector jobs remain downstream in the existing chain.
- Existing p=8/p=16/p=32, repetitions, progress-off, overlap and collector jobs retain IDs **2829614–2829621**. No full SIFT computation was rerun for this Python-module correction.
- GIST remains unsubmitted; report, slides, final personal MAT download/commit and complete AI-dialog export remain outstanding.

## Current recovery checkpoint — supersedes older pending-job states below

- SIFT original job **2829330** timed out at its 3-hour limit during Part 2 (2026-12-22 14:17:31). Part 1 completed successfully in **5703.144042901 s**; its MAT and timing are preserved. No valid Part 2 timing exists from this job.
- Original downstream jobs 2829334–2829342 did not run the required computations; obsolete pending jobs were replaced. The failed recovery attempts 2829568/2829581/2829585 and child failures 2829569/2829586 are documented in mistakes-and-corrections.md.
- Final recovery controller **2829609** was submitted via OnDemand Job Composer (SSH session had disconnected). It clears inherited Slurm memory variables and explicitly exports the runtime environment.
- Environment pilot **2829610** passed C/MPI tests and wrote the small MAT outputs. New SIFT Part 2 **2829611** was then observed RUNNING. Do not equate this with completion or a new timing.
- New SIFT Part 3 **2829612**, validator **2829613**, scaling **2829614/15/16**, repetitions **2829617**, progress-off **2829618/19**, overlap **2829620**, collector **2829621** are the current chain. Exact dependencies are in recovery-current-jobs.csv.
- SIFT Parts 2 and 3 now have separate 4-hour limits. Personal p=8 uses a 6-hour limit, p=16 uses 4 hours and p=32 uses 3 hours. Limits are not benchmark times.
- The validator joins the retained original SIFT Part 1 with the two replacement outputs using symlinks in a new scratch directory, then checks agreement and sampled exact references.
- Updated planning estimate after the measured SIFT Part 1: roughly 3–4 hours for the remaining SIFT work and around 3–4 hours for other runs, plus scheduler delay and shared-cluster variation. This is a forecast, not measured data, and excludes GIST/report/slides.

## Earlier verified results and historical submission checkpoints

- Pilot job **2829316**: COMPLETED, exit 0:0, elapsed 14 seconds.
- Strict C11 build passed: `-O2 -Wall -Wextra -Werror -pedantic`.
- Serial and partition tests passed.
- Parts 1, 2, 3 matched serial exactly for n=17,d=2,k=10,p=1,3,4.
- Part 3 additionally passed n=11,d=2,k=10,p=4.
- Parts 2 and 3 computed exactly 136 unordered pairs for n=17, and Part 3 computed 55 for n=11.
- Nine production-driver outputs were written for n=257,d=64,AEM=11209.
- Independent Python/HDF5 validation job **2829318**: COMPLETED, exit 0:0, elapsed 8 seconds. All nine MAT files passed full nearest-neighbor and Euclidean-distance verification, sorting, dimensions, 1-based indices, self-exclusion and uniqueness.
- Python validation uses its own deterministic coordinate generator and NumPy full-distance reference, separate from the C search implementation.

## Large runs

- MNIST job **2829321** failed before computation: a control character corrupted the script's submit-directory variable. Script corrected.
- MNIST job **2829322** failed in `MPI_Init_thread`, before reading/computing: UCX timed out connecting to 10.4.96.40. Slurm FAILED 137:0, elapsed 2m15s. Its CSV contains only the header: no valid MNIST measurement exists from this job.
- Diagnostic job **2829323** showed both public Ethernet (`ens10f0np0`, 155.207.96.x) and private VLAN (`ens10f0np0.354`, 10.4.96.x).
- Multi-node small reference test **2829324** with `UCX_NET_DEVICES=ens10f0np0`, `UCX_TLS=tcp,sm,self`, progress enabled: COMPLETED 0:0 in 6 seconds, all three parts passed.
- MNIST rerun **2829325**: COMPLETED 0:0, elapsed 3m28s. 64 MPI ranks, 2 CPUs per rank, progress enabled, TCP via ens10f0np0. Part 1 **70.857629607 s**, Part 2 **59.383313365 s**, Part 3 **67.204703952 s**. Outputs in `/scratch/p/paripoll/knn-hw2/2829325/`.
- MNIST independent validation **2829327**: COMPLETED 0:0, elapsed 10s. All output rows passed structural checks; all three parts have identical neighbor indices and matching distances. Eight sampled queries each checked independently against all 70000 candidates. This is not an exhaustive independent reference for every row.
- Personal job **2829326** failed before computation: a newline was lost during an in-place script update, creating invalid `MPIR_CVAR_ASYNC_PROGRESS=1export`. Fixed with an explicit character-code newline; exact export lines rechecked.
- Personal rerun **2829328**: COMPLETED 0:0, elapsed 13m04s. Part 1 **237.340315597 s**, Part 2 **260.116209684 s**, Part 3 **273.972766696 s**. These are computation totals, excluding input generation/output.
- Personal validator **2829329**: COMPLETED 0:0, elapsed 7s. Full structural/cross-part agreement checks passed on all 524288 rows; independently checked 8 sampled queries against all candidates. Personal MAT remains on scratch, not yet downloaded/committed.
- SIFT all-three-parts job **2829330** RUNNING at the latest observation (7m52s), still Part 1. Its times.csv contains only the header, so there is no completed SIFT timing yet. `sstat` for step 2829330.0 reported AveCPU 16m00s and MaxRSS 106824K, consistent with active rank/progress-thread CPU use. No error was present in the last log lines. Time limit 3 hours (not a measured runtime), same 64x2 configuration.
- SIFT validator **2829334** waits for successful SIFT computation.
- Profile tool compiled with the same strict C11 flags. Multi-node pilot **2829333**: COMPLETED 0:0; isolated computation matched serial for n=17,d=2,p=4 and communication-only test completed with progress enabled. This is a tiny validation, not a performance result.
- Remaining jobs submitted and verified pending: **2829335/36/37** (p=8/16/32, all parts), **2829338** (4 additional Part 3 repetitions at p=64; 5 including the completed baseline), **2829339** (Part 1 p=64, progress off, 2 CPUs per rank), **2829340** (Part 1 p=128, progress off, 1 CPU per rank), **2829341** (isolated computation/communication and a full overlapped run, p=64).
- Jobs run in a dependency chain after SIFT validation, not all concurrently. Every compute job requests at most 128 CPUs and a matching rank allocation. See `remaining-measurements.csv` for exact IDs/configurations.
- Collector **2829342** waits for successful 2829341, then merges full-search CSVs and saves Slurm memory/accounting. It expects at least 25 full-search measurements; pilots and isolated profile timings are excluded from `times.csv`. GIST is not included in that count.
- GIST not launched: assess performance first, as required by the assignment.
- Downloaded raw logs, source and accounting are in `hpc-evidence-mnist-2829325/`, with original archive `knn-evidence-mnist-2829325.tar.gz`.
- Remote source and logs: `/home/p/paripoll/knn-hw2-run/`.
- Small pilot timings must not be presented as assignment benchmark results.
- No e-learning submission made.

## Interpretation limits

- `compute_max`, `wait_max`, `reduction_max` are separate maxima across ranks and need not sum to `total`.
- Collective/reduction phase time can include waiting for ranks with more work; it is not pure network transfer time.
- The isolated compute reference sums timed kernel phases with blocking exchanges outside those phases and progress disabled. The communication reference measures the ring and send-buffer copies without top-k. Their combination provides a reference estimate, with cache/initialization/timing differences; do not describe it as an exact decomposition of the overlapped total.
- Slurm MaxRSS is sampled. Short-lived output/gather peaks may not be represented; do not claim these values are exact instantaneous peaks.



## Newer GIST checkpoint — 23 December evening

GIST preparation 2830552 passed strict SIMD C/MPI tests and independent n257,d960 verification. Full GIST Part3 job2830553 started 18:59:27 local and was RUNNING at4m37s. Validator2830554 follows afterok. Compiler confirms32-byte vectorization; original knn checksum unchanged. Four-page report and five-slide Spaces deck exist with explicit pending GIST markers. Six reproducible plots created. See gist-and-deliverables-status.json for exact files and deck reference. New issues19/20 recorded. No elearning submission.

Final observation this turn: GIST2830553 RUNNING at00:07:31; stdout still only START, no completed timing. No new error in the GIST stdout.

## Final GIST checkpoint

GIST job2830553 COMPLETED 0:0, algorithm27538.452781102s, elapsed job07:39:12. Finished24/12/2026 02:38:34+02:00. MPI stepMaxRSS519920K (507.734375MiB). Validator2830554 PASSED structure for1000000rows and8 independently exhaustive sampled targets; collector merged26 measurements. No full GIST rerun. Updated final4-page PDF, seven plots and five-slide Spaces deck, removed pending markers. No new numerical error. No elearning submission.

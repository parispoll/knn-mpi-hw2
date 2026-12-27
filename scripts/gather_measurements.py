"""Collect completed full-search measurements; never promote pilot/profile timings."""
import csv
import math
from pathlib import Path
import subprocess

columns = 'job,step,data,part,p,thread,total,compute_max,wait_max,reduction_max'.split(',')
rows = {}
for path in sorted(Path('results').glob('*/times.csv')):
    with path.open(newline='') as stream:
        for row in csv.DictReader(stream):
            if row['data'] == 'personal-small':
                continue
            if row['data'] not in ('personal','mnist','sift1m','gist1m'):
                raise ValueError(f'Unexpected data label in {path}')
            if set(row) != set(columns):
                raise ValueError(f'Unexpected columns in {path}')
            for field in ('job','step','part','p','thread'):
                int(row[field])
            for field in ('total','compute_max','wait_max','reduction_max'):
                if not math.isfinite(float(row[field])) or float(row[field]) < 0:
                    raise ValueError(f'Invalid time in {path}')
            key = row['job'], row['step']
            if key in rows and rows[key] != row:
                raise ValueError(f'Conflicting rows for {key}')
            rows[key] = row
if len(rows) < 25:
    raise ValueError(f'Expected at least 25 full-search measurements, found {len(rows)}')
ordered = sorted(rows.values(),key=lambda row:(int(row['job']),int(row['step'])))
with Path('times.csv.tmp').open('w',newline='') as stream:
    writer = csv.DictWriter(stream,fieldnames=columns)
    writer.writeheader()
    writer.writerows(ordered)
Path('times.csv.tmp').replace('times.csv')
ids = ','.join(sorted({row['job'] for row in ordered},key=int))
accounting = subprocess.run(['sacct','-j',ids,'--format=JobID,State,ExitCode,Elapsed,NTasks,AllocCPUS,MaxRSS','-P'],check=True,capture_output=True,text=True)
Path('results/accounting-full-measurements.txt').write_text(accounting.stdout)
print(f'COLLECTED {len(ordered)} full-search rows into times.csv; pilot/profile references excluded')

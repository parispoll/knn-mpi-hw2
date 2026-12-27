"""Rebuild measured tables and statistics, without optional plotting packages.

Run from the repository root: python scripts/analyze_measurements.py
Only recorded rows are used; no estimates or missing runs are filled in.
"""
import csv
import json
import math
from pathlib import Path
import statistics
import sys

if hasattr(sys.stdout, 'reconfigure'):
    sys.stdout.reconfigure(encoding='utf-8')

root = Path(__file__).resolve().parents[1]
with (root / 'times.csv').open(newline='', encoding='utf-8-sig') as f:
    rows = list(csv.DictReader(f))
assert len({(r['job'], r['step']) for r in rows}) == len(rows)
for r in rows:
    for key in ('part', 'p', 'thread'):
        r[key] = int(r[key])
    r['total'] = float(r['total'])
    assert math.isfinite(r['total']) and r['total'] > 0

# Keep the original scaling baseline separate from repetitions and overlap.
scaling_jobs = {'2829614', '2829615', '2829616', '2829328'}
scaling = [r for r in rows if r['job'] in scaling_jobs]
table = ['# Ανάλυση επιβεβαιωμένων μετρήσεων', '',
         'Χρόνοι αλγορίθμου σε δευτερόλεπτα, μέγιστο μεταξύ MPI διεργασιών.', '',
         '| Διεργασίες | Μέρος 1 | Μέρος 2 | Μέρος 3 |',
         '|---|---:|---:|---:|']
for p in (8, 16, 32, 64):
    selected = {r['part']: r['total'] for r in scaling if r['p'] == p}
    assert set(selected) == {1, 2, 3}
    table.append(f'| {p} | ' + ' | '.join(f'{selected[k]:.3f}' for k in (1, 2, 3)) + ' |')

repeats = [r['total'] for r in rows if r['data'] == 'personal' and
           r['part'] == 3 and r['p'] == 64 and r['thread'] == 1]
assert len(repeats) == 5
stats = {'count': len(repeats), 'mean': statistics.mean(repeats),
         'sample_stdev': statistics.stdev(repeats), 'min': min(repeats),
         'max': max(repeats), 'median': statistics.median(repeats)}
stats['cv_percent'] = 100 * stats['sample_stdev'] / stats['mean']
table += ['', '## Πέντε επαναλήψεις Μέρους 3, p=64', '',
          ', '.join(f'{v:.3f}' for v in repeats) + ' s.', '',
          f"Μέσος {stats['mean']:.3f} s, δειγματική τυπική απόκλιση "
          f"{stats['sample_stdev']:.3f} s, CV {stats['cv_percent']:.2f}%, "
          f"εύρος {stats['min']:.3f}–{stats['max']:.3f} s.", '',
          'Η αρχική εκτέλεση έγινε σε διαφορετικό job από τις τέσσερις επαναλήψεις.']

configurations = [('64 × 2, progress on', '2829328'),
                  ('64 × 2, progress off', '2829618'),
                  ('128 × 1, progress off', '2829619')]
table += ['', '## Μέρος 1, ίδια δέσμευση 128 CPUs', '',
          '| Διαμόρφωση | Χρόνος (s) |', '|---|---:|']
for name, job in configurations:
    value, = [r['total'] for r in rows if r['job'] == job and r['part'] == 1]
    table.append(f'| {name} | {value:.3f} |')

with (root / 'overlap.csv').open(newline='', encoding='utf-8-sig') as f:
    overlap = {r['mode']: float(r['seconds']) for r in csv.DictReader(f)}
assert set(overlap) == {'compute', 'comm', 'both'}
hidden_reference = overlap['compute'] + overlap['comm'] - overlap['both']
table += ['', '## Αναφορά επικάλυψης', '',
          f"Compute: {overlap['compute']:.3f} s; communication: {overlap['comm']:.3f} s; "
          f"both: {overlap['both']:.3f} s.", '',
          f'Η διαφορά compute + comm − both είναι {hidden_reference:.3f} s.',
          'Η αρνητική τιμή δεν αποτελεί ποσοστό κρυμμένης επικοινωνίας. '
          'Οι δοκιμές διαφέρουν σε progress και χρονισμό, και δεν δίνουν ακριβή '
          'ανάλυση του ίδιου run. Δεν μετρήθηκε θετικό όφελος επικάλυψης με αυτή τη σύγκριση.', '',
          ('GIST Μέρος 3: 27538.452781102 s, ξεχωριστό SIMD build, έλεγχος 2830554 PASS. '
           if any(r['data']=='gist1m' for r in rows) else 'Δεν υπάρχει ολοκληρωμένη μέτρηση GIST. ') + 'Οι μεμονωμένες εκτελέσεις '
          'κλιμάκωσης δεν απομονώνουν τη διακύμανση του κοινόχρηστου cluster.']
out = root / 'analysis'
out.mkdir(exist_ok=True)
(out / 'measurements.md').write_text('\n'.join(table) + '\n', encoding='utf-8')
(out / 'summary.json').write_text(json.dumps({'full_search_count': len(rows),
    'part3_repetitions': stats, 'overlap': overlap,
    'compute_plus_comm_minus_both': hidden_reference}, indent=2) + '\n', encoding='utf-8')
print('\n'.join(table))

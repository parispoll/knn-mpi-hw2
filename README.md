# All-kNN με MPI — Πολλεζέλ Πάρης, ΑΕΜ 11209

Τελικό πακέτο Homework 2. Τρεις υλοποιήσεις C/MPI, 26 πραγματικές μετρήσεις Aristotle και επαληθευμένο προσωπικό αποτέλεσμα.

## Παραδοτέα

- [Αναφορά 4 σελίδων](deliverables/report-11209.pdf)
- [Παρουσίαση 5 διαφανειών σε PDF](deliverables/presentation-11209.pdf)
- [Παρουσίαση HTML](deliverables/presentation.html), με βελάκια, πλήρη οθόνη και κείμενο ομιλητή που ανοίγει και κλείνει
- [Κείμενο ομιλητή](deliverables/speaker-script.md)
- [Επτά γραφήματα](deliverables/graphs.html), με PDF/SVG/PNG στο deliverables/plots/
- [Πραγματικοί χρόνοι](times.csv), [δοκιμή επικάλυψης](overlap.csv), [ανάλυση](analysis/measurements.md)
- [Προσωπικό αποτέλεσμα MATLAB](knn-personal.mat), 83889440 bytes, n=524288, k=10, AEM=11209
- [Διάλογος AI](ai/homework-2-dialog.md) και [λάθη / διορθώσεις](ai/mistakes-and-corrections.md)
- [Αρχική εκφώνηση](docs/assignment.md)

Η επεξεργάσιμη παρουσίαση διατηρείται επίσης στο Spaces: page://page_85b1ac5adf9c819192db2af7a723dd41. Τα PDF/HTML είναι αυτοτελή αντίγραφα. Το GitHub προβάλλει απευθείας τα PDF. Για τα HTML, κατέβασε το repository ως ZIP και άνοιξέ τα από τον φάκελό τους, διατηρώντας τα σχετικά αρχεία εικόνων.

## Μεταγλώττιση και εκτέλεση στο Aristotle

```bash
source /mnt/apps/share/pds-data/sw/env.sh
make knn test_serial test_partition test_ring_mpi
sbatch scripts/pilot.slurm
sbatch --ntasks=64 --cpus-per-task=2 scripts/run-config.slurm personal all 1 1
```

Το πρόγραμμα δέχεται `./knn DATA PART OUTPUT.mat`, με DATA personal/mnist/sift1m/gist1m και PART 1/2/3. Στο προσωπικό σύνολο επιτρέπονται προαιρετικά μικρά n,d για tests. Η παραγωγή/ανάγνωση και η τελική έξοδος εξαιρούνται από τον μέγιστο χρόνο rank που αναγράφει το CSV. Οι μεγάλες εκτελέσεις γίνονται μόνο με Slurm/srun, ποτέ στον login node.

Τα 25 αρχικά timings χρησιμοποιούν C11 -O2 και double. Μόνο το GIST χρησιμοποιεί `make knn_gist` με ξεχωριστά SIMD_FLAGS, double και διαφορετική σειρά άθροισης. Δεν παρουσιάζεται ως πείραμα σύγκρισης SIMD έναντι scalar. Η μοναδική πλήρης εκτέλεση GIST 2830553 ολοκληρώθηκε σε 27538.452781102 s και πέρασε τον έλεγχο 2830554. Δεν χρειάζεται επανάληψή της.

## Αναπαραγωγή ανάλυσης

```bash
python -m pip install -r requirements-analysis.txt
python scripts/analyze_measurements.py
python scripts/build_deliverables.py
python tests/check_release.py
```

Το build_deliverables.py χρησιμοποιεί Arial στα Windows ή DejaVu Sans στο Linux. Τα αρχικά renders της παρουσίασης υπάρχουν στο deliverables/slides/. Για αναδημιουργία PDF/HTML: `python scripts/build_presentation_bundle.py deliverables/slides`.

Η δοκιμή επικάλυψης δεν τεκμηρίωσε θετικό όφελος από τη σύγκριση των χωριστών αναφορών. Το a<b προκαλεί ανισορροπία εργασίας. Η αναφορά περιγράφει τους περιορισμούς και τη σύγκριση με την αναφορά FAISS, χωρίς να επινοεί χρόνους.

Οι έλεγχοι μεγάλων συνόλων καλύπτουν όλες τις γραμμές ως προς τη δομή και τη συμφωνία εκδόσεων, και οκτώ επιλεγμένους στόχους ως ανεξάρτητη εξαντλητική αναφορά. Δεν αποτελούν ανεξάρτητη εξαντλητική απόδειξη για κάθε γραμμή. Το ιστορικό Slurm βρίσκεται στο results/.

Υποβλήθηκε στο e-learning στις 27/12/2026, 17:17, με την τετρασέλιδη αναφορά και τον σύνδεσμο αυτού του repository. Η επιβεβαίωση βρίσκεται στο results/elearning-submission.json.

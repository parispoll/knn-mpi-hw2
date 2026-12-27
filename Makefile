.DEFAULT_GOAL := knn
CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror -pedantic
MPICC = mpicc
IO_LIBS = -lmatio -lhdf5 -lopenblas -lm
KNN_SOURCES = src/knn_serial.c src/knn_ring.c src/knn_symmetric.c src/knn_merge.c src/knn_travel.c src/knn_mpi_types.c
SIMD_FLAGS = -std=c11 -O3 -march=znver2 -ffp-contract=off -fopenmp-simd -DKNN_SIMD -Wall -Wextra -Werror -pedantic

knn_gist: src/main.c $(KNN_SOURCES) $(wildcard src/*.h) starter/knnio.c starter/knnio.h
	$(MPICC) $(SIMD_FLAGS) -fopt-info-vec-optimized -Isrc -Istarter src/main.c $(KNN_SOURCES) starter/knnio.c $(IO_LIBS) -o $@

test_serial_simd: src/knn_serial.c src/knn_serial.h tests/test_serial.c
	$(CC) $(SIMD_FLAGS) -Isrc src/knn_serial.c tests/test_serial.c -lm -o $@

test_ring_simd: $(KNN_SOURCES) $(wildcard src/*.h) tests/test_ring_mpi.c
	$(MPICC) $(SIMD_FLAGS) -Isrc $(KNN_SOURCES) tests/test_ring_mpi.c -lm -o $@

overlap_profile: src/overlap_profile.c src/knn_serial.c src/knn_serial.h src/partition.h starter/knnio.c starter/knnio.h
	$(MPICC) $(CFLAGS) -Isrc -Istarter src/overlap_profile.c src/knn_serial.c starter/knnio.c $(IO_LIBS) -o $@

knn: src/main.c $(KNN_SOURCES) $(wildcard src/*.h) starter/knnio.c starter/knnio.h
	$(MPICC) $(CFLAGS) -Isrc -Istarter src/main.c $(KNN_SOURCES) starter/knnio.c $(IO_LIBS) -o $@

test_serial: src/knn_serial.c src/knn_serial.h tests/test_serial.c
	$(CC) $(CFLAGS) -Isrc src/knn_serial.c tests/test_serial.c -lm -o $@

test_partition: src/partition.h tests/test_partition.c
	$(CC) $(CFLAGS) -Isrc tests/test_partition.c -o $@

distribute_mpi: src/distribute_mpi.c src/partition.h starter/knnio.c starter/knnio.h
	$(MPICC) $(CFLAGS) -Isrc -Istarter src/distribute_mpi.c starter/knnio.c $(IO_LIBS) -o $@

test_ring_mpi: src/knn_ring.c src/knn_ring.h src/knn_serial.c src/knn_serial.h src/partition.h src/knn_symmetric.c src/knn_symmetric.h src/knn_merge.c src/knn_travel.c src/knn_travel.h src/knn_mpi_types.c tests/test_ring_mpi.c
	$(MPICC) $(CFLAGS) -Isrc src/knn_ring.c src/knn_serial.c src/knn_symmetric.c src/knn_merge.c src/knn_travel.c src/knn_mpi_types.c tests/test_ring_mpi.c -lm -o $@

test: test_serial test_partition
	./test_serial
	./test_partition

.PHONY: test

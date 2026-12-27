#include "knn_travel.h"
#include <stddef.h>

static void check(int status, MPI_Comm comm) {
    if (status != MPI_SUCCESS) MPI_Abort(comm, status);
}

MPI_Datatype knn_row_type(MPI_Comm comm) {
    MPI_Datatype fields, neighbor, entries, row;
    int lengths[2] = {1, 1};
    MPI_Aint offsets[2] = {offsetof(Neighbor, index), offsetof(Neighbor, distance2)};
    MPI_Datatype types[2] = {MPI_INT64_T, MPI_DOUBLE};
    check(MPI_Type_create_struct(2, lengths, offsets, types, &fields), comm);
    check(MPI_Type_create_resized(fields, 0, sizeof(Neighbor), &neighbor), comm);
    check(MPI_Type_contiguous(KNN_K, neighbor, &entries), comm);
    check(MPI_Type_create_resized(entries, 0, sizeof(KnnRow), &row), comm);
    check(MPI_Type_commit(&row), comm);
    check(MPI_Type_free(&entries), comm);
    check(MPI_Type_free(&neighbor), comm);
    check(MPI_Type_free(&fields), comm);
    return row;
}

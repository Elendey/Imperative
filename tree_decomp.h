#ifndef TREE_DECOMP_H
#define TREE_DECOMP_H

#include "graph.h"
#include <stdbool.h>

/* Результат вычисления - ширина и количество добавленных рёбер */
typedef struct {
    int tw;      /* древовидная ширина */
    int fill;    /* количество fill-in рёбер */
} DecompResult;

/* Вычислить ширину по порядку исключения вершин */
DecompResult calc_treewidth(const MyGraph *g, const int *order);

/* Проверить корректность декомпозиции (3 свойства) */
bool check_decomp(const MyGraph *g, const int *order);

#endif

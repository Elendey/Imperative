#ifndef HEURISTICS_H
#define HEURISTICS_H

#include "graph.h"

/* Эвристика 1: Минимальная степень
   На каждом шаге удаляем вершину с наименьшей текущей степенью */
int* order_min_deg(const MyGraph *g);

/* Эвристика 2: Maximum Cardinality Search
   Выбираем вершину с наибольшим числом уже обработанных соседей */
int* order_mcs(const MyGraph *g);

/* Эвристика 3: Nested Dissection
   Рекурсивно делим граф на части через BFS-сепараторы */
int* order_nested(const MyGraph *g);

/* Эвристика 4: Минимальный fill-in
   Выбираем вершину, удаление которой добавит меньше всего новых рёбер */
int* order_min_fill(const MyGraph *g);

/* Эвристика 5: Гибрид (Nested Dissection + MCS)
   ND делит граф, MCS обрабатывает маленькие куски */
int* order_hybrid(const MyGraph *g);

#endif

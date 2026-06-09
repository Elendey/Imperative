#ifndef GRAPH_H
#define GRAPH_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

/* Структура для хранения соседей одной вершины.
   neighbors - массив номеров соседей (динамический)
   count     - сколько соседей уже записано
   cap       - сколько места выделено в массиве */
typedef struct {
    int *neighbors;
    int  count;
    int  cap;
} VertList;

/* Основная структура графа.
   n      - количество вершин
   m      - количество рёбер
   verts  - массив списков соседей (размер n+1, вершины с 1 до n) */
typedef struct {
    int      n;
    int      m;
    VertList *verts;
} MyGraph;

/* Создать пустой граф на n вершинах */
MyGraph* make_graph(int n);

/* Добавить ребро между u и v */
void connect_verts(MyGraph *g, int u, int v);

/* Проверить, есть ли ребро между u и v */
bool edge_exists(const MyGraph *g, int u, int v);

/* Прочитать граф из файла формата DIMACS (.gr) */
MyGraph* load_graph(const char *filename);

/* Освободить всю память графа */
void destroy_graph(MyGraph *g);

#endif

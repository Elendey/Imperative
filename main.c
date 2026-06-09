#include "graph.h"
#include "heuristics.h"
#include "tree_decomp.h"
#include <time.h>

/* Генерируем сетку rows x cols и пишем в файл (для встроенного теста) */
static void write_grid(const char *fname, int rows, int cols) {
    FILE *f = fopen(fname, "w");
    if (!f) return;
    int n = rows * cols;
    int m = (rows - 1) * cols + rows * (cols - 1);
    fprintf(f, "p tw %d %d\n", n, m);
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++) {
            int v = r * cols + c + 1;
            if (r < rows - 1) fprintf(f, "%d %d\n", v, v + cols);
            if (c < cols - 1) fprintf(f, "%d %d\n", v, v + 1);
        }
    fclose(f);
}

/* Запускаем одну эвристику, печатаем результаты */
static void run_one(const char *name, const MyGraph *g,
                    int* (*heuristic)(const MyGraph*)) {
    printf("=== %s ===\n", name);

    clock_t t0 = clock();
    int *order = heuristic(g);
    double ms  = (double)(clock() - t0) / CLOCKS_PER_SEC * 1000.0;

    DecompResult r = calc_treewidth(g, order);
    printf("  Ширина: %d  Fill-in: %d  Время: %.2f мс\n",
           r.tw, r.fill, ms);
    check_decomp(g, order);
    printf("\n");

    size_t mem = graph_memory(g);
    printf("  Память графа: %zu КБ\n", mem / 1024);

    free(order);
}

/* Считаем сколько байт занимает граф в памяти */
static size_t graph_memory(const MyGraph *g) {
    size_t total = sizeof(MyGraph);
    total += (g->n + 1) * sizeof(VertList);
    for (int i = 1; i <= g->n; i++)
        total += g->verts[i].cap * sizeof(int);
    return total;
}

int main(int argc, char *argv[]) {
    /* На Windows включаем UTF-8 в консоли */
    system("chcp 65001 > nul 2>&1");

    const char *fname = "test_graph.gr";

    if (argc > 1) {
        /* Пользователь передал свой файл */
        fname = argv[1];
        printf("Файл: %s\n", fname);
    } else {
        /* Встроенный тест - сетка 10x10 */
        printf("Аргументов нет - генерирую сетку 10x10\n");
        write_grid(fname, 10, 10);
    }

    MyGraph *g = load_graph(fname);
    if (!g) {
        printf("Не удалось прочитать граф из %s\n", fname);
        return 1;
    }

    printf("Вершин: %d  Рёбер: %d\n\n", g->n, g->m);

    run_one("Эвристика 1: Minimum Degree",    g, order_min_deg);
    run_one("Эвристика 2: MCS",               g, order_mcs);
    run_one("Эвристика 3: Nested Dissection", g, order_nested);
    run_one("Эвристика 4: Minimum Fill-In",   g, order_min_fill);
    run_one("Эвристика 5: Гибрид ND+MCS",     g, order_hybrid);

    destroy_graph(g);
    return 0;
}

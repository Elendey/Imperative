#include "graph.h"

/* Создаём пустой граф.
   Выделяем память под структуру и под массив списков соседей.
   Каждый список начинается с запасом на 4 соседа. */
MyGraph* make_graph(int n) {
    MyGraph *g = malloc(sizeof(MyGraph));
    g->n = n;
    g->m = 0;

    /* +1 потому что вершины нумеруются с 1, не с 0 */
    g->verts = malloc((n + 1) * sizeof(VertList));

    for (int i = 1; i <= n; i++) {
        g->verts[i].count     = 0;
        g->verts[i].cap       = 4;
        g->verts[i].neighbors = malloc(4 * sizeof(int));
    }
    return g;
}

/* Вспомогательная функция - добавляет v в список соседей u.
   Если места не хватает - удваиваем массив через realloc. */
static void push_neighbor(MyGraph *g, int u, int v) {
    VertList *vl = &g->verts[u];
    if (vl->count >= vl->cap) {
        vl->cap *= 2;
        vl->neighbors = realloc(vl->neighbors, vl->cap * sizeof(int));
    }
    vl->neighbors[vl->count++] = v;
}

/* Добавляем ребро u-v в обе стороны (граф неориентированный). */
void connect_verts(MyGraph *g, int u, int v) {
    push_neighbor(g, u, v);
    push_neighbor(g, v, u);
    g->m++;
}

/* Проверяем, есть ли ребро u-v.
   Ищем v в списке соседей u (или наоборот, если у v список короче). */
bool edge_exists(const MyGraph *g, int u, int v) {
    /* Ищем в более коротком списке - быстрее */
    if (g->verts[u].count > g->verts[v].count) {
        int tmp = u; u = v; v = tmp;
    }
    for (int i = 0; i < g->verts[u].count; i++) {
        if (g->verts[u].neighbors[i] == v)
            return true;
    }
    return false;
}

/* Читаем граф из файла .gr (формат DIMACS/PACE).
   Строки начинающиеся с 'c' - комментарии, пропускаем.
   Строка 'p tw N M' - заголовок: N вершин, M рёбер.
   Остальные строки - рёбра: 'u v'. */
MyGraph* load_graph(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Ошибка: не могу открыть файл %s\n", filename);
        return NULL;
    }

    char line[1024];
    MyGraph *g = NULL;

    while (fgets(line, sizeof(line), f)) {
        /* Пропускаем комментарии */
        if (line[0] == 'c') continue;

        /* Читаем заголовок */
        if (line[0] == 'p') {
            int n_verts = 0, n_edges = 0;
            char fmt[16];
            sscanf(line, "p %s %d %d", fmt, &n_verts, &n_edges);
            if (n_verts > 0)
                g = make_graph(n_verts);
            continue;
        }

        /* Читаем рёбра */
        if (g != NULL) {
            int u, v;
            if (sscanf(line, "%d %d", &u, &v) == 2) {
                /* Не добавляем одно ребро дважды */
                if (!edge_exists(g, u, v))
                    connect_verts(g, u, v);
            }
        }
    }

    fclose(f);
    return g;
}

/* Освобождаем память.
   Сначала массивы соседей каждой вершины,
   потом сам массив verts, потом структуру графа. */
void destroy_graph(MyGraph *g) {
    if (!g) return;
    for (int i = 1; i <= g->n; i++)
        free(g->verts[i].neighbors);
    free(g->verts);
    free(g);
}

#include "tree_decomp.h"
#include <string.h>

/* Делаем локальную копию графа */
static MyGraph* local_copy(const MyGraph *src) {
    MyGraph *dst = make_graph(src->n);
    for (int u = 1; u <= src->n; u++)
        for (int i = 0; i < src->verts[u].count; i++) {
            int v = src->verts[u].neighbors[i];
            if (u < v) connect_verts(dst, u, v);
        }
    return dst;
}

/* -------------------------------------------------------
   Вычисляем ширину хордального дополнения.
   Для каждой вершины u считаем сколько её соседей
   стоят позже неё в порядке (upper neighbors).
   Это и есть размер мешка - 1.
   ------------------------------------------------------- */
DecompResult calc_treewidth(const MyGraph *g, const int *order) {
    int n = g->n;
    MyGraph *tmp = local_copy(g);

    /* pos[v] = позиция вершины v в порядке исключения */
    int *pos = malloc((n + 1) * sizeof(int));
    for (int i = 1; i <= n; i++)
        pos[order[i]] = i;

    int max_bag = 0; /* максимальный размер мешка */
    int fill_cnt = 0;

    for (int i = 1; i <= n; i++) {
        int u = order[i];

        /* Собираем соседей с более поздней позицией */
        int upper[tmp->verts[u].count + 1];
        int uc = 0;
        for (int j = 0; j < tmp->verts[u].count; j++) {
            int v = tmp->verts[u].neighbors[j];
            if (pos[v] > pos[u])
                upper[uc++] = v;
        }

        /* Размер мешка = u + его верхние соседи */
        if (uc > max_bag) max_bag = uc;

        /* Соединяем верхних соседей между собой (fill-in) */
        for (int x = 0; x < uc; x++)
            for (int y = x + 1; y < uc; y++)
                if (!edge_exists(tmp, upper[x], upper[y])) {
                    connect_verts(tmp, upper[x], upper[y]);
                    fill_cnt++;
                }
    }

    free(pos);
    destroy_graph(tmp);

    DecompResult res;
    res.tw   = max_bag; /* tw = max размер мешка - 1, но мешок = u + соседи, поэтому уже -1 */
    res.fill = fill_cnt;
    return res;
}

/* -------------------------------------------------------
   Валидатор - проверяем все 3 свойства декомпозиции.
   Свойство 1: каждая вершина есть хоть в одном мешке.
   Свойство 2: каждое ребро покрыто хоть одним мешком.
   Свойство 3: мешки с одной вершиной образуют связный путь.
   ------------------------------------------------------- */
bool check_decomp(const MyGraph *g, const int *order) {
    int n = g->n;
    MyGraph *tmp = local_copy(g);

    int *pos = malloc((n + 1) * sizeof(int));
    for (int i = 1; i <= n; i++)
        pos[order[i]] = i;

    /* Строим мешки и дерево декомпозиции */
    int **bags      = malloc((n + 1) * sizeof(int*));
    int  *bag_sz    = calloc(n + 1, sizeof(int));
    int  *parent    = calloc(n + 1, sizeof(int)); /* родитель в дереве */

    for (int i = 1; i <= n; i++) {
        int u = order[i];

        int upper[tmp->verts[u].count + 1];
        int uc = 0;
        for (int j = 0; j < tmp->verts[u].count; j++) {
            int v = tmp->verts[u].neighbors[j];
            if (pos[v] > pos[u])
                upper[uc++] = v;
        }

        /* Мешок u = { u, верхние соседи } */
        bag_sz[u] = uc + 1;
        bags[u]   = malloc(bag_sz[u] * sizeof(int));
        bags[u][0] = u;
        for (int j = 0; j < uc; j++) bags[u][j + 1] = upper[j];

        /* Родитель = ближайший верхний сосед */
        int best_par = 0, best_pos = n + 2;
        for (int j = 0; j < uc; j++)
            if (pos[upper[j]] < best_pos) {
                best_pos = pos[upper[j]];
                best_par = upper[j];
            }
        parent[u] = best_par;

        /* fill-in */
        for (int x = 0; x < uc; x++)
            for (int y = x + 1; y < uc; y++)
                if (!edge_exists(tmp, upper[x], upper[y]))
                    connect_verts(tmp, upper[x], upper[y]);
    }

    /* --- Свойство 1: покрытие вершин --- */
    bool prop1 = true;
    for (int v = 1; v <= n; v++) {
        bool found = false;
        for (int b = 1; b <= n && !found; b++)
            for (int k = 0; k < bag_sz[b]; k++)
                if (bags[b][k] == v) { found = true; break; }
        if (!found) { prop1 = false; break; }
    }

    /* --- Свойство 2: покрытие рёбер --- */
    bool prop2 = true;
    for (int u = 1; u <= n && prop2; u++) {
        for (int i = 0; i < g->verts[u].count && prop2; i++) {
            int v = g->verts[u].neighbors[i];
            if (u >= v) continue;
            bool found = false;
            for (int b = 1; b <= n && !found; b++) {
                bool hu = false, hv = false;
                for (int k = 0; k < bag_sz[b]; k++) {
                    if (bags[b][k] == u) hu = true;
                    if (bags[b][k] == v) hv = true;
                }
                if (hu && hv) found = true;
            }
            if (!found) prop2 = false;
        }
    }

    /* --- Свойство 3: связность поддеревьев ---
       Строим дерево декомпозиции как список смежности */
    int *tdeg     = calloc(n + 1, sizeof(int));
    for (int u = 1; u <= n; u++)
        if (parent[u]) { tdeg[u]++; tdeg[parent[u]]++; }

    int **tadj    = malloc((n + 1) * sizeof(int*));
    int *tcur     = calloc(n + 1, sizeof(int));
    for (int i = 1; i <= n; i++)
        tadj[i] = malloc((tdeg[i] + 1) * sizeof(int));
    for (int u = 1; u <= n; u++)
        if (parent[u]) {
            int p = parent[u];
            tadj[u][tcur[u]++] = p;
            tadj[p][tcur[p]++] = u;
        }

    bool prop3 = true;
    bool *has_v  = malloc((n + 1) * sizeof(bool));
    bool *vis    = malloc((n + 1) * sizeof(bool));
    int  *bfsq   = malloc((n + 1) * sizeof(int));

    for (int v = 1; v <= n && prop3; v++) {
        int total = 0, start = -1;
        for (int b = 1; b <= n; b++) {
            has_v[b] = false;
            for (int k = 0; k < bag_sz[b]; k++)
                if (bags[b][k] == v) { has_v[b] = true; total++; start = b; break; }
        }
        if (total <= 1) continue;

        /* BFS по мешкам содержащим v */
        memset(vis, 0, (n + 1) * sizeof(bool));
        int head = 0, tail = 0, cnt = 1;
        bfsq[tail++] = start;
        vis[start]   = true;

        while (head < tail) {
            int cur = bfsq[head++];
            for (int i = 0; i < tdeg[cur]; i++) {
                int nb = tadj[cur][i];
                if (has_v[nb] && !vis[nb]) {
                    vis[nb] = true;
                    bfsq[tail++] = nb;
                    cnt++;
                }
            }
        }
        if (cnt != total) prop3 = false;
    }

    /* Выводим результат */
    printf("  [Валидатор] Свойство 1 (вершины покрыты): %s\n",
           prop1 ? "OK" : "ОШИБКА");
    printf("  [Валидатор] Свойство 2 (рёбра покрыты):   %s\n",
           prop2 ? "OK" : "ОШИБКА");
    printf("  [Валидатор] Свойство 3 (связность дерева): %s\n",
           prop3 ? "OK" : "ОШИБКА");

    bool ok = prop1 && prop2 && prop3;
    printf("  => Декомпозиция %s\n", ok ? "корректна" : "НЕКОРРЕКТНА!");

    /* Чистим память */
    free(pos); free(tdeg); free(tcur);
    free(has_v); free(vis); free(bfsq);
    for (int i = 1; i <= n; i++) { free(bags[i]); free(tadj[i]); }
    free(bags); free(bag_sz); free(parent); free(tadj);
    destroy_graph(tmp);

    return ok;
}

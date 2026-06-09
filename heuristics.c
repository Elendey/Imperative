#include "heuristics.h"
#include <string.h>

/* Вперёд объявляем вспомогательные функции для эвристик 3 и 5 */
static void run_nested(const MyGraph *g, int *sub, int sub_n,
                       bool *done, int *order, int *idx);
static void run_hybrid(const MyGraph *g, int *sub, int sub_n,
                       bool *done, int *order, int *idx);
static void local_mcs(const MyGraph *g, int *sub, int sub_n,
                      bool *done, int *order, int *idx);

/* Делаем копию графа (нужна чтобы не портить оригинал при fill-in) */
static MyGraph* copy_graph(const MyGraph *src) {
    MyGraph *dst = make_graph(src->n);
    for (int u = 1; u <= src->n; u++) {
        for (int i = 0; i < src->verts[u].count; i++) {
            int v = src->verts[u].neighbors[i];
            if (u < v) /* добавляем каждое ребро один раз */
                connect_verts(dst, u, v);
        }
    }
    return dst;
}

/* -------------------------------------------------------
   Эвристика 1: Минимальная степень
   Жадно выбираем вершину с наименьшей активной степенью.
   После выбора соединяем всех её соседей между собой (fill-in).
   ------------------------------------------------------- */
int* order_min_deg(const MyGraph *g) {
    MyGraph *tmp = copy_graph(g); /* работаем на копии */
    int n = g->n;
    int *order    = malloc((n + 1) * sizeof(int));
    bool *removed = calloc(n + 1, sizeof(bool));

    for (int step = 1; step <= n; step++) {
        /* Ищем вершину с минимальной степенью среди оставшихся */
        int best = -1, best_deg = -1;
        for (int v = 1; v <= n; v++) {
            if (removed[v]) continue;

            /* Считаем активную степень (только неудалённые соседи) */
            int deg = 0;
            for (int i = 0; i < tmp->verts[v].count; i++) {
                if (!removed[tmp->verts[v].neighbors[i]])
                    deg++;
            }
            if (best_deg == -1 || deg < best_deg) {
                best_deg = deg;
                best = v;
            }
        }

        order[step] = best;
        removed[best] = true;

        /* Собираем активных соседей */
        int nbuf[tmp->verts[best].count + 1];
        int nc = 0;
        for (int i = 0; i < tmp->verts[best].count; i++) {
            int nb = tmp->verts[best].neighbors[i];
            if (!removed[nb])
                nbuf[nc++] = nb;
        }

        /* Соединяем соседей между собой (fill-in) */
        for (int i = 0; i < nc; i++)
            for (int j = i + 1; j < nc; j++)
                if (!edge_exists(tmp, nbuf[i], nbuf[j]))
                    connect_verts(tmp, nbuf[i], nbuf[j]);
    }

    free(removed);
    destroy_graph(tmp);
    return order;
}

/* -------------------------------------------------------
   Эвристика 2: Maximum Cardinality Search (MCS)
   Строим порядок с конца (n, n-1, ..., 1).
   Вес вершины = сколько её соседей уже получили номер.
   Выбираем вершину с максимальным весом.
   ------------------------------------------------------- */
int* order_mcs(const MyGraph *g) {
    int n = g->n;
    int *order   = malloc((n + 1) * sizeof(int));
    bool *picked = calloc(n + 1, sizeof(bool));
    int  *weight = calloc(n + 1, sizeof(int));

    for (int step = n; step >= 1; step--) {
        /* Ищем непомеченную вершину с наибольшим весом */
        int best = -1, best_w = -1;
        for (int v = 1; v <= n; v++) {
            if (!picked[v] && weight[v] > best_w) {
                best_w = weight[v];
                best   = v;
            }
        }
        /* Если все веса 0 - берём первую свободную */
        if (best == -1) {
            for (int v = 1; v <= n; v++)
                if (!picked[v]) { best = v; break; }
        }

        order[step] = best;
        picked[best] = true;

        /* Увеличиваем вес всем непомеченным соседям */
        for (int i = 0; i < g->verts[best].count; i++) {
            int nb = g->verts[best].neighbors[i];
            if (!picked[nb])
                weight[nb]++;
        }
    }

    free(picked);
    free(weight);
    return order;
}

/* -------------------------------------------------------
   Эвристика 3: Nested Dissection
   Рекурсивно ищем BFS-сепаратор (средний уровень BFS).
   Сепаратор уходит в конец порядка, потом рекурсия на частях.
   ------------------------------------------------------- */
int* order_nested(const MyGraph *g) {
    int n = g->n;
    int *order = malloc((n + 1) * sizeof(int));
    bool *done = calloc(n + 1, sizeof(bool));

    /* Начальный список - все вершины */
    int *all = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) all[i] = i + 1;

    int idx = n; /* заполняем порядок с конца */
    run_nested(g, all, n, done, order, &idx);

    /* На случай если что-то осталось (несвязный граф) */
    for (int v = 1; v <= n; v++)
        if (!done[v]) order[idx--] = v;

    free(all);
    free(done);
    return order;
}

static void run_nested(const MyGraph *g, int *sub, int sub_n,
                       bool *done, int *order, int *idx) {
    if (sub_n == 0) return;
    if (sub_n == 1) {
        if (!done[sub[0]]) {
            order[*idx] = sub[0];
            (*idx)--;
            done[sub[0]] = true;
        }
        return;
    }

    /* BFS внутри подграфа, запоминаем уровни */
    bool *visited = calloc(g->n + 1, sizeof(bool));
    int  *level   = calloc(g->n + 1, sizeof(int));
    int  *queue   = malloc(sub_n * sizeof(int));
    int head = 0, tail = 0, max_lvl = 0;

    queue[tail++] = sub[0];
    visited[sub[0]] = true;

    while (head < tail) {
        int u = queue[head++];
        if (level[u] > max_lvl) max_lvl = level[u];

        for (int i = 0; i < g->verts[u].count; i++) {
            int v = g->verts[u].neighbors[i];
            /* Проверяем что v в нашем подграфе */
            bool in_sub = false;
            for (int k = 0; k < sub_n; k++)
                if (sub[k] == v) { in_sub = true; break; }

            if (in_sub && !visited[v] && !done[v]) {
                visited[v] = true;
                level[v]   = level[u] + 1;
                queue[tail++] = v;
            }
        }
    }

    /* Берём средний уровень BFS как сепаратор */
    int sep_lvl = max_lvl / 2;
    if (sep_lvl == 0 && max_lvl > 0) sep_lvl = 1;

    int *sep  = malloc(sub_n * sizeof(int));
    int *partA = malloc(sub_n * sizeof(int));
    int *partB = malloc(sub_n * sizeof(int));
    int ns = 0, na = 0, nb = 0;

    for (int i = 0; i < sub_n; i++) {
        int v = sub[i];
        if      (visited[v] && level[v] == sep_lvl) sep[ns++]   = v;
        else if (visited[v] && level[v] <  sep_lvl) partA[na++] = v;
        else                                         partB[nb++] = v;
    }

    /* Запасной вариант - если сепаратор пустой */
    if (ns == 0) { sep[ns++] = sub[0]; for (int i=1;i<sub_n;i++) partB[nb++]=sub[i]; }

    /* Сепаратор идёт в конец порядка */
    for (int i = 0; i < ns; i++) {
        if (!done[sep[i]]) {
            order[*idx] = sep[i];
            (*idx)--;
            done[sep[i]] = true;
        }
    }

    free(visited); free(level); free(queue); free(sep);
    run_nested(g, partB, nb, done, order, idx);
    run_nested(g, partA, na, done, order, idx);
    free(partA); free(partB);
}

/* -------------------------------------------------------
   Эвристика 4: Минимальный fill-in
   Для каждой вершины считаем сколько рёбер добавится
   при её удалении. Берём минимум.
   ------------------------------------------------------- */
int* order_min_fill(const MyGraph *g) {
    MyGraph *tmp  = copy_graph(g);
    int n = g->n;
    int *order    = malloc((n + 1) * sizeof(int));
    bool *removed = calloc(n + 1, sizeof(bool));

    for (int step = 1; step <= n; step++) {
        int best = -1, best_fill = -1;

        for (int v = 1; v <= n; v++) {
            if (removed[v]) continue;

            /* Собираем активных соседей v */
            int nbuf[tmp->verts[v].count + 1];
            int nc = 0;
            for (int i = 0; i < tmp->verts[v].count; i++) {
                int nb = tmp->verts[v].neighbors[i];
                if (!removed[nb]) nbuf[nc++] = nb;
            }

            /* Считаем сколько пар соседей ещё не соединены */
            int fill = 0;
            for (int i = 0; i < nc; i++)
                for (int j = i + 1; j < nc; j++)
                    if (!edge_exists(tmp, nbuf[i], nbuf[j]))
                        fill++;

            if (best_fill == -1 || fill < best_fill) {
                best_fill = fill;
                best = v;
            }
        }

        order[step] = best;
        removed[best] = true;

        /* Делаем fill-in для выбранной вершины */
        int nbuf[tmp->verts[best].count + 1];
        int nc = 0;
        for (int i = 0; i < tmp->verts[best].count; i++) {
            int nb = tmp->verts[best].neighbors[i];
            if (!removed[nb]) nbuf[nc++] = nb;
        }
        for (int i = 0; i < nc; i++)
            for (int j = i + 1; j < nc; j++)
                if (!edge_exists(tmp, nbuf[i], nbuf[j]))
                    connect_verts(tmp, nbuf[i], nbuf[j]);
    }

    free(removed);
    destroy_graph(tmp);
    return order;
}

/* -------------------------------------------------------
   Эвристика 5: Гибрид (Nested Dissection + MCS)
   Если кусок большой - делим через ND.
   Если кусок <= 20 вершин - применяем локальный MCS.
   ------------------------------------------------------- */
#define HYBRID_THRESHOLD 20

int* order_hybrid(const MyGraph *g) {
    int n = g->n;
    int *order = malloc((n + 1) * sizeof(int));
    bool *done = calloc(n + 1, sizeof(bool));

    int *all = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) all[i] = i + 1;

    int idx = n;
    run_hybrid(g, all, n, done, order, &idx);

    for (int v = 1; v <= n; v++)
        if (!done[v]) order[idx--] = v;

    free(all);
    free(done);
    return order;
}

/* MCS локально внутри подграфа */
static void local_mcs(const MyGraph *g, int *sub, int sub_n,
                      bool *done, int *order, int *idx) {
    bool *in_sub = calloc(g->n + 1, sizeof(bool));
    int  *weight = calloc(g->n + 1, sizeof(int));
    bool *picked = calloc(g->n + 1, sizeof(bool));

    for (int i = 0; i < sub_n; i++) in_sub[sub[i]] = true;

    for (int step = 0; step < sub_n; step++) {
        /* Ищем вершину с максимальным весом */
        int best = -1, best_w = -1;
        for (int i = 0; i < sub_n; i++) {
            int v = sub[i];
            if (!picked[v] && !done[v] && weight[v] > best_w) {
                best_w = weight[v]; best = v;
            }
        }
        if (best == -1) {
            for (int i = 0; i < sub_n; i++)
                if (!picked[sub[i]] && !done[sub[i]]) { best = sub[i]; break; }
        }
        if (best == -1) break;

        order[*idx] = best;
        (*idx)--;
        picked[best] = true;
        done[best]   = true;

        for (int i = 0; i < g->verts[best].count; i++) {
            int nb = g->verts[best].neighbors[i];
            if (in_sub[nb] && !picked[nb] && !done[nb])
                weight[nb]++;
        }
    }

    free(in_sub); free(weight); free(picked);
}

static void run_hybrid(const MyGraph *g, int *sub, int sub_n,
                       bool *done, int *order, int *idx) {
    if (sub_n == 0) return;

    /* Маленький кусок - переключаемся на MCS */
    if (sub_n <= HYBRID_THRESHOLD) {
        local_mcs(g, sub, sub_n, done, order, idx);
        return;
    }

    /* Иначе - то же самое что в Nested Dissection */
    bool *visited = calloc(g->n + 1, sizeof(bool));
    int  *level   = calloc(g->n + 1, sizeof(int));
    int  *queue   = malloc(sub_n * sizeof(int));
    int head = 0, tail = 0, max_lvl = 0;

    queue[tail++] = sub[0];
    visited[sub[0]] = true;

    while (head < tail) {
        int u = queue[head++];
        if (level[u] > max_lvl) max_lvl = level[u];
        for (int i = 0; i < g->verts[u].count; i++) {
            int v = g->verts[u].neighbors[i];
            bool in_sub = false;
            for (int k = 0; k < sub_n; k++)
                if (sub[k] == v) { in_sub = true; break; }
            if (in_sub && !visited[v] && !done[v]) {
                visited[v] = true;
                level[v]   = level[u] + 1;
                queue[tail++] = v;
            }
        }
    }

    int sep_lvl = max_lvl / 2;
    if (sep_lvl == 0 && max_lvl > 0) sep_lvl = 1;

    int *sep   = malloc(sub_n * sizeof(int));
    int *partA = malloc(sub_n * sizeof(int));
    int *partB = malloc(sub_n * sizeof(int));
    int ns = 0, na = 0, nb = 0;

    for (int i = 0; i < sub_n; i++) {
        int v = sub[i];
        if      (visited[v] && level[v] == sep_lvl) sep[ns++]   = v;
        else if (visited[v] && level[v] <  sep_lvl) partA[na++] = v;
        else                                         partB[nb++] = v;
    }
    if (ns == 0) { sep[ns++] = sub[0]; for (int i=1;i<sub_n;i++) partB[nb++]=sub[i]; }

    for (int i = 0; i < ns; i++) {
        if (!done[sep[i]]) {
            order[*idx] = sep[i];
            (*idx)--;
            done[sep[i]] = true;
        }
    }

    free(visited); free(level); free(queue); free(sep);
    run_hybrid(g, partB, nb, done, order, idx);
    run_hybrid(g, partA, na, done, order, idx);
    free(partA); free(partB);
}

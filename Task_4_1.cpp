#include <fstream>
#include <iostream>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

using namespace std;

#define INFTY 1000000

int details = 0;
int graph = 0;

// file di output per grafo
ofstream output_graph;
int n_operazione = 0;


// Definizione della struttura dati lista
typedef struct node {
    int val; 
    float w; 
    struct node *next;
} node_t;

typedef struct list {
    node *head;
} list_t;


// Definizione della struttura dati grafo 

int *V;          // elenco dei nodi del grafo
int *V_visitato; // nodo visitato
int *V_prev;     // nodo precedente dalla visita
float *V_dist;   // distanza da sorgente

list_t **E; // array di puntatori alle liste di adiacenza per ogni nodo
int n_nodi;


//min-heap
int *heap;      // heap[i] = indice del nodo di grafo in posizione i
int heap_size;  // numero di elementi attualmente nell'heap
int *pos;       // pos[v] = posizione del nodo v dentro heap[], -1 se v non e' nell'heap

int parent_idx(int n) {
    if (n == 0) return -1;
    return (n - 1) / 2;
}

int child_L_idx(int n) {
    if (2 * n + 1 >= heap_size) return -1;
    return 2 * n + 1;
}

int child_R_idx(int n) {
    if (2 * n + 2 >= heap_size) return -1;
    return 2 * n + 2;
}

int is_leaf(int n) {
    return (child_L_idx(n) == -1);
}


void heap_swap(int i, int j) {
    int t = heap[i];
    heap[i] = heap[j];
    heap[j] = t;

    pos[heap[i]] = i;
    pos[heap[j]] = j;
}

// fa risalire l'elemento in posizione i finche' non trova il suo posto
void bubble_up(int i) {
    while (i != 0) {
        if (V_dist[heap[parent_idx(i)]] <= V_dist[heap[i]]) {
            return;
        }
        heap_swap(parent_idx(i), i);
        i = parent_idx(i);
    }
}

void heap_insert(int v) {
    if (heap_size < n_nodi) {
        int i = heap_size;
        heap_size++;

        heap[i] = v;
        pos[v] = i;

        bubble_up(i);
    } else {
        printf("Heap pieno!\n");
    }
}

// diminuisce la distanza del nodo v e lo fa risalire nell'heap se necessario
void decrease_key(int v, float nuova_dist) {
    if (nuova_dist > V_dist[v]) {
        printf("Errore: decrease_key con valore maggiore!\n");
        return;
    }
    V_dist[v] = nuova_dist;
    bubble_up(pos[v]);
}

int heap_remove_min() {
    if (heap_size <= 0) {
        printf("Errore: heap vuoto\n");
        return -1;
    }

    int minimo = heap[0]; // nodo di grafo con distanza minima

    heap_swap(0, heap_size - 1); // porto l'ultimo elemento in radice
    heap_size--;              
    pos[minimo] = -1;            // il nodo estratto non e' piu' nell'heap

    int i = 0;
    while (!is_leaf(i)) {
        int migliore = i;
        int l = child_L_idx(i);
        int r = child_R_idx(i);

        if (l != -1 && V_dist[heap[l]] < V_dist[heap[migliore]])
            migliore = l;
        if (r != -1 && V_dist[heap[r]] < V_dist[heap[migliore]])
            migliore = r;

        if (migliore == i)
            break; // proprieta' rispettata, mi fermo

        heap_swap(i, migliore);
        i = migliore;
    }

    return minimo;
}

// Funzioni di stampa/costruzione grafo 
void list_print(list_t *l) {
    node_t *current = l->head;
    while (current != NULL) {
        printf("-> (%d, w:%.1f) ", current->val, current->w);
        current = current->next;
    }
    printf("\n");
}

list_t *list_new(void) {
    list_t *l = new list;
    l->head = NULL;
    return l;
}

void list_insert_front(list_t *l, int elem, float w) {
    node_t *new_node = new node_t;
    new_node->val = elem;
    new_node->w = w;
    new_node->next = l->head;
    l->head = new_node;
}


// Dijkstra con heap indicizzato
void shortest_path_heap(int s) {
    // allocazione heap
    heap = new int[n_nodi];
    pos = new int[n_nodi];
    heap_size = 0;

    // inizializzazione: tutte le distanze a INFTY, nessun nodo visitato
    for (int i = 0; i < n_nodi; i++) {
        V_dist[i] = INFTY;
        V_visitato[i] = 0;
        V_prev[i] = -1;
        pos[i] = -1;
    }

    // inserisco tutti i nodi nell'heap
    for (int i = 0; i < n_nodi; i++) {
        heap_insert(i);
    }

    decrease_key(s, 0); // la sorgente ha distanza 0

    int n_estratti = 0;

    while (heap_size > 0) {
        int u = heap_remove_min();
        V_visitato[u] = 1;
        n_estratti++;

        if (details)
            printf("Estraggo nodo %d (dist %.1f)\n", u, V_dist[u]);

        node_t *elem = E[u]->head;
        while (elem != NULL) {
            int v = elem->val;
            if (V_visitato[v] == 0) {
                float alt = V_dist[u] + elem->w;
                if (alt < V_dist[v]) {
                    decrease_key(v, alt);
                    V_prev[v] = u;
                }
            }
            elem = elem->next;
        }
    }

    if (details)
        printf("Nodi estratti in totale: %d (dovrebbero essere %d)\n", n_estratti, n_nodi);

    delete[] heap;
    delete[] pos;
}

int main(int argc, char **argv) {

    if (argc > 1 && strcmp(argv[1], "-v") == 0)
        details = 1;

  
    n_nodi = 10;

    V = new int[n_nodi];
    V_visitato = new int[n_nodi];
    V_prev = new int[n_nodi];
    V_dist = new float[n_nodi];
    E = new list_t *[n_nodi];

    for (int i = 0; i < n_nodi; i++) {
        V[i] = 2 * i;
        E[i] = list_new();
    }

    int partenza = 0;
    int arrivo = n_nodi - 1;
    int w_max = 100;

  
    for (int i = 0; i < n_nodi - 1; i++) {
        list_insert_front(E[i], arrivo, w_max - 2 * i); 
        if (i > 0)
            list_insert_front(E[i - 1], i, 1); 
    }

    printf("=== Lista di adiacenza ===\n");
    for (int i = 0; i < n_nodi; i++) {
        printf("Nodo %d: ", i);
        list_print(E[i]);
    }

    printf("\n=== Eseguo Dijkstra con heap indicizzato da sorgente %d ===\n", partenza);
    shortest_path_heap(partenza);

    printf("\n=== Risultati ===\n");
    for (int i = 0; i < n_nodi; i++) {
        if (V_dist[i] >= INFTY)
            printf("Nodo %d: distanza = INF, prev = %d\n", i, V_prev[i]);
        else
            printf("Nodo %d: distanza = %.1f, prev = %d\n", i, V_dist[i], V_prev[i]);
    }

    return 0;
}
/*Felipe Urbano Cristofoli
  Lucca Daniel Scremin
  Alessandro Inzaina*/  
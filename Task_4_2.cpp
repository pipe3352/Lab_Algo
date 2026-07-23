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

typedef struct node {
    int val; /// nodo di destinazione dell'arco
    float w; /// peso dell'arco (puo' essere negativo!)
    struct node *next;
} node_t;

typedef struct list {
    node *head;
} list_t;

int *V_prev;   // nodo precedente nel cammino minimo
float *V_dist; // distanza dalla sorgente

list_t **E; /// array di liste di adiacenza
int n_nodi;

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

// BELLMAN-FORD
// restituisce 1 se e' stato rilevato un ciclo di peso negativo, 0 altrimenti
int bellman_ford(int s) {

    for (int i = 0; i < n_nodi; i++) {
        V_dist[i] = INFTY;
        V_prev[i] = -1;
    }
    V_dist[s] = 0;

    // n_nodi - 1 passate: ad ogni passata rilasso TUTTI gli archi del grafo
    for (int passata = 0; passata < n_nodi - 1; passata++) {

        int qualcosa_e_cambiato = 0;

        for (int u = 0; u < n_nodi; u++) {
            if (V_dist[u] >= INFTY)
                continue;

            node_t *elem = E[u]->head;
            while (elem != NULL) {
                int v = elem->val;
                float alt = V_dist[u] + elem->w;

                if (alt < V_dist[v]) { // rilassamento
                    V_dist[v] = alt;
                    V_prev[v] = u;
                    qualcosa_e_cambiato = 1;
                }
                elem = elem->next;
            }
        }

        if (details)
            printf("Passata %d completata (cambiamenti: %s)\n", passata,
                   qualcosa_e_cambiato ? "si" : "no");

        // se in una passata non cambia nulla, possiamo fermarci prima
        if (!qualcosa_e_cambiato)
            break;
    }

    // PASSATA DI CONTROLLO (n-esima): se rilassa ancora qualcosa -> ciclo negativo
    for (int u = 0; u < n_nodi; u++) {
        if (V_dist[u] >= INFTY)
            continue;

        node_t *elem = E[u]->head;
        while (elem != NULL) {
            int v = elem->val;
            float alt = V_dist[u] + elem->w;

            if (alt < V_dist[v]) {
                return 1; // trovato ciclo di peso negativo raggiungibile da s
            }
            elem = elem->next;
        }
    }

    return 0; 
}

void stampa_risultati(int n_nodi_stampa) {
    for (int i = 0; i < n_nodi_stampa; i++) {
        if (V_dist[i] >= INFTY)
            printf("Nodo %d: distanza = INF, prev = %d\n", i, V_prev[i]);
        else
            printf("Nodo %d: distanza = %.1f, prev = %d\n", i, V_dist[i], V_prev[i]);
    }
}


void test_arco_negativo() {
    printf("\n========================================\n");
    printf("TEST 1: grafo con un arco negativo (senza ciclo negativo)\n");
    printf("========================================\n");

    n_nodi = 4;
    V_dist = new float[n_nodi];
    V_prev = new int[n_nodi];
    E = new list_t *[n_nodi];
    for (int i = 0; i < n_nodi; i++)
        E[i] = list_new();

    list_insert_front(E[0], 1, 4);
    list_insert_front(E[0], 2, 5);
    list_insert_front(E[1], 2, -3);
    list_insert_front(E[2], 3, 2);

    int ciclo_negativo = bellman_ford(0);

    if (ciclo_negativo) {
        printf("ATTENZIONE: rilevato ciclo di peso negativo!\n");
    } else {
        printf("Nessun ciclo negativo. Risultati:\n");
        stampa_risultati(n_nodi);
        printf("\nVerifica manuale attesa:\n");
        printf("Nodo 0: dist=0 (sorgente)\n");
        printf("Nodo 1: dist=4 (0->1)\n");
        printf("Nodo 2: dist=1 (0->1->2 = 4-3=1, migliore di 0->2=5)\n");
        printf("Nodo 3: dist=3 (0->1->2->3 = 1+2=3)\n");
    }
}

void test_ciclo_negativo() {
    printf("\n========================================\n");
    printf("TEST 2: grafo con un ciclo di peso TUTTO negativo\n");
    printf("========================================\n");

    n_nodi = 4;
    V_dist = new float[n_nodi];
    V_prev = new int[n_nodi];
    E = new list_t *[n_nodi];
    for (int i = 0; i < n_nodi; i++)
        E[i] = list_new();

    list_insert_front(E[0], 1, 1);
    list_insert_front(E[1], 2, -1);
    list_insert_front(E[2], 3, -1);
    list_insert_front(E[3], 1, -1); // richiude il ciclo su 1

    int ciclo_negativo = bellman_ford(0);

    if (ciclo_negativo) {
        printf("ATTENZIONE: rilevato ciclo di peso negativo raggiungibile dalla sorgente!\n");
        printf("(i nodi 1, 2, 3 non hanno una distanza minima ben definita:\n");
        printf(" si potrebbe girare nel ciclo all'infinito riducendo sempre di piu' la distanza)\n");
    } else {
        printf("Nessun ciclo negativo (INATTESO in questo test). Risultati:\n");
        stampa_risultati(n_nodi);
    }
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "-v") == 0)
        details = 1;

    test_arco_negativo();
    test_ciclo_negativo();

    return 0;
}

/*Felipe Urbano Cristofoli
  Lucca Daniel Scremin
  Alessandro Inzaina*/  
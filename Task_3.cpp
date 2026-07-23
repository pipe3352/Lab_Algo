#include <fstream>
#include <iostream>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

using namespace std;


// VARIABILI GLOBALI DI SUPPORTO


int max_dim = 0;
int ntests = 1;
int ndiv = 1;
int details = 0; // Flag per abilitare stampe di debug dettagliate
int graph = 0;   // Flag per abilitare la generazione del file .dot del grafo

int n = 0;       // Dimensione dell'array

ofstream output_graph; // Stream di output per il file graph.dot
int n_operazione = 0;  // Contatore per visualizzare i vari step del grafo

//  LISTA DI ADIACENZA 

// Struttura che rappresenta il singolo nodo (elemento) della lista concatenata
typedef struct node {
    int val;            
    struct node *next;  
} node_t;

// Struttura che rappresenta la lista vera e propria
typedef struct list {
    node *head;        
} list_t;



// STRUTTURE DATI: GRAFO

int *V;          // Array che memorizza i valori effettivi associati a ciascun nodo del grafo
int *V_visitato; // Array di flag (0 = non visitato, 1 = in visita/visitato, 2 = chiuso)
list_t **E;      // Array di puntatori a liste (Rappresenta gli archi tramite liste di adiacenza)
int n_nodi;      // Numero totale di nodi presenti nel grafo

// Puntatore globale usato come base per calcolare e stampare indirizzi di memoria leggibili
list_t *global_ptr_ref = NULL;

// Calcola un offset relativo per l'indirizzo di memoria (usato per debug visivo).
int get_address(void *node) {
    return (int)((long long)node - (long long)global_ptr_ref);
}


// FUNZIONI DI STAMPA E GRAFICA (Utility per Graphviz)

// Stampa le informazioni di un singolo nodo nel file graph.dot
void node_print(int n) {
    output_graph << "node_" << n << "_" << n_operazione << endl;
    output_graph << "[ shape = oval; ";

    // Colora il nodo in base allo stato di visita
    if (V_visitato[n] == 1) output_graph << "fillcolor = \"#ff0000\"; style=filled; ";
    if (V_visitato[n] == 2) output_graph << "fillcolor = \"#555555\"; style=filled; ";

    // Mostra l'indice del nodo e il valore in esso contenuto
    output_graph << "label = " << "\"Idx: " << n << ", val: " << V[n] << "\" ];\n";

    // Disegna gli archi verso i nodi adiacenti
    node_t *elem = E[n]->head;
    while (elem != NULL) {
        output_graph << "node_" << n << "_" << n_operazione << " -> ";
        output_graph << "node_" << elem->val << "_" << n_operazione << " [  color=gray ]\n";
        elem = elem->next;
    }
}

// Stampa l'intero stato corrente del grafo nel file graph.dot
void graph_print() {
    for (int i = 0; i < n_nodi; i++) node_print(i);
    n_operazione++;
}


// FUNZIONI DI GESTIONE DELLA LISTA 

// Stampa a video il contenuto di una lista
void list_print(list_t *l) {
    if (l->head == NULL) {
        printf("Lista vuota\n");
    } else {
        node_t *current = l->head;
        while (current != NULL) {
            if (!details) {
                printf("%d, ", current->val);
            } else {
                // Stampa avanzata con indirizzi di memoria e puntatori
                if (current->next == NULL)
                    printf("allocato in %d [Val: %d, Next: NULL]\n", get_address(current), current->val);
                else
                    printf("allocato in %d [Val: %d, Next: %d]\n", get_address(current), current->val, get_address(current->next));
            }
            current = current->next;
        }
        printf("\n");
    }
}

// Alloca in memoria una nuova lista vuota
list_t *list_new(void) {
    list_t *l = new list;
    if (details) printf("Lista creata\n");

    l->head = NULL;
    if (details) printf("Imposto a NULL head\n");

    return l;
}

// Inserisce un nuovo elemento in testa alla lista (inserimento in tempo O(1))
void list_insert_front(list_t *l, int elem) {
    node_t *new_node = new node_t; // Alloca il nuovo nodo
    new_node->val = elem;          // Assegna il valore (indice del nodo destinazione)
    new_node->next = l->head;      // Il vecchio primo elemento diventa il secondo
    l->head = new_node;            // Il nuovo nodo diventa la testa
}


// VISITA DFS CLASSICA 

// Esegue una ricerca in profondità standard a partire dal nodo 'n'
int DFS(int n) {
    if (details) printf("DFS: lavoro sul nodo %d (visitato %d)\n", n, V_visitato[n]);

    // Rilevamento ciclo: se incontro un nodo attualmente in visita
    if (V_visitato[n] == 1) return 1;

    // Rilevamento percorsi già esplorati: se il nodo è già stato chiuso
    if (V_visitato[n] == 2) return 0;

    V_visitato[n] = 1; // Marco il nodo come in corso di visita
    if (details) printf("Visito il nodo %d (val %d)\n", n, V[n]);

    int ret = 0;

    // Esploro la lista di adiacenza e scendo ricorsivamente nei vicini
    node_t *elem = E[n]->head;
    while (elem != NULL) {
        if(graph) graph_print();

        if (graph) {
            output_graph << "dfs_" << n << " -> dfs_" << elem->val;
            if (V_visitato[elem->val])
                output_graph << "[color=gray, label = \"" << ct_visit++ << "\"]\n";
            else
                output_graph << "[color=red, label = \"" << ct_visit++ << "\"]\n";
        }

        ret += DFS(elem->val);
        elem = elem->next;
    }

    V_visitato[n] = 2; // Visita completata per questo nodo (ramo chiuso)
    if(graph) graph_print();

    return ret;
}


// RICERCA CAMMINO CHE RISPETTA UNA SEQUENZA CON BACKTRACKING

bool DFS_sequenza(int u, int* seq, int len, int step) {

    // Verifico la corrispondenza col valore corrente della sequenza
    if (V[u] != seq[step]) {
        return false;
    }

    //  Condizione di terminazione. Se combacia ed è l'ultimo, abbiamo finito.
    if (step == len - 1) {
        return true;
    }
    // Esploro i vicini per cercare l'elemento successivo della sequenza
    node_t *elem = E[u]->head;
    while (elem != NULL) {
        if (DFS_sequenza(elem->val, seq, len, step + 1)) {
            return true;
        }
        elem = elem->next;
    }

    return false;
}

// Funzione wrapper per far partire la ricerca da ogni possibile nodo iniziale
bool esiste_cammino_sequenza(int* seq, int len) {
    if (len <= 0) return false;

    // Azzero completamente lo stato dei visitati per avere una ricerca pulita
    for (int i = 0; i < n_nodi; i++) {
        V_visitato[i] = 0;
    }

    for (int i = 0; i < n_nodi; i++) {
        if (DFS_sequenza(i, seq, len, 0)) {
            return true; // Appena trovo un cammino valido, mi fermo e restituisco successo
        }
    }

    return false; 
}



// GESTIONE ARGOMENTI LINEA DI COMANDO
int parse_cmd(int argc, char **argv) {
    int ok_parse = 0;
    for (int i = 1; i < argc; i++) {
        if (argv[i][1] == 'v') {
            details = 1;
            ok_parse = 1;
        }
        if (argv[i][1] == 'g') {
            graph = 1;
            ok_parse = 1;
        }
    }

    if (argc > 1 && !ok_parse) {
        printf("Usage: %s [Options]\n", argv[0]);
        printf("Options:\n");
        printf("  -verbose: Abilita stampe durante l'esecuzione dell'algoritmo\n");
        printf("  -graph: creazione file di dot con il grafo dell'esecuzione\n");
        return 1;
    }
    return 0;
}


int main(int argc, char **argv) {
    srand((unsigned)time(NULL));

    if (parse_cmd(argc, argv)) return 1;

    if (graph) {
        output_graph.open("graph.dot");
        output_graph << "digraph g {\nnode [shape=none]\nrankdir=\"LR\"\n";
    }

    n_nodi = 7;

  
    V = new int[n_nodi];
    V_visitato = new int[n_nodi];
    E = new list_t *[n_nodi];

    // Inizializzazione nodi: Assegno il valore V[i] = 2*i e inizializzo lo stato e la lista
    for (int i = 0; i < n_nodi; i++) {
        V[i] = 2 * i;  // I valori saranno: 0, 2, 4, 6, 8, 10, 12
        V_visitato[i] = 0;
        E[i] = list_new();
    }

    for (int i = 0; i < n_nodi; i++) {
        if (i == 0) global_ptr_ref = E[i];

        for (int j = 0; j < n_nodi; j++) {
            if (j == (i + 1) % n_nodi)
                list_insert_front(E[i], j);
        }
    }

    if (graph) graph_print();

    // Stampa stato di partenza
    for (int i = 0; i < n_nodi; i++) {
        printf("Sono il nodo %d. ", i);
        printf("Valore: %d. Lista di adiacenza: ", V[i]);
        list_print(E[i]);
    }

    
    // RICERCA CAMMINO (INPUT DA TASTIERA)

    cout << "\n--- TEST RICERCA CAMMINO CON SEQUENZA ---" << endl;

    int len_input;
    cout << "Inserisci la lunghezza della sequenza da cercare (es. 3): ";
    cin >> len_input;

    if (len_input > 0) {
        int* seq_input = new int[len_input]; // Allocazione manuale array
        cout << "Inserisci i " << len_input << " valori interi separati da spazio:" << endl;
        for (int i = 0; i < len_input; i++) {
            cin >> seq_input[i];
        }

        cout << "\nRicerca in corso della sequenza... ";
        if (esiste_cammino_sequenza(seq_input, len_input)) {
            cout << "TROVATA! (Esiste un cammino nel grafo)" << endl;
        } else {
            cout << "NON TROVATA." << endl;
        }

        delete[] seq_input; // Gestione corretta della memoria
    } else {
        cout << "Lunghezza non valida." << endl;
    }



    // Gestione chiusura file grafico
    if (graph) {
        output_graph << "}" << endl;
        output_graph.close();
        cout << "\nFile graph.dot scritto. Crea il grafo con: dot graph.dot -Tpdf -o graph.pdf" << endl;
    }

   
    delete[] V;
    delete[] V_visitato;
    for(int i = 0; i < n_nodi; i++) {
        // Logica base di deallocazione lista per evitare memory leaks
        node_t* current = E[i]->head;
        while(current != NULL) {
            node_t* next = current->next;
            delete current;
            current = next;
        }
        delete E[i];
    }
    delete[] E;

    return 0;
}
/*Felipe Urbano Cristofoli
  Lucca Daniel Scremin
  Alessandro Inzaina*/  
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

void stampaUnaCifraDecimale(ostream& out, float val) {
    long decimi = (long)(val * 10.0f + 0.5f); // arrotondamento a 1 decimale
    long parteIntera = decimi / 10;
    long parteDecimale = decimi % 10;
    out << parteIntera << "." << parteDecimale;
}



// Struttura minimale per rappresentare un arco (u,v,peso).
struct Edge {
    int u, v;
    float w;
};

int* parent_ds;
int* rank_ds;

int trova(int x) {
    while (parent_ds[x] != x) {
        parent_ds[x] = parent_ds[parent_ds[x]]; // path compression (halving)
        x = parent_ds[x];
    }
    return x;
}

// ritorna true se a e b erano in componenti diverse (arco accettato)
bool unisci(int a, int b) {
    a = trova(a);
    b = trova(b);
    if (a == b) return false;
    if (rank_ds[a] < rank_ds[b]) {
        int tmp = a; a = b; b = tmp;
    }
    parent_ds[b] = a;
    if (rank_ds[a] == rank_ds[b]) rank_ds[a]++;
    return true;
}


void stampaCluster(ostream& out, string nome[], int N, int radice) {
    bool primo = true;
    int conteggio = 0;
    for (int id = 1; id <= N; ++id) {
        if (nome[id].empty()) continue; // id non presente nel dataset
        if (trova(id) == radice) {
            if (!primo) out << ", ";
            out << nome[id];
            primo = false;
            ++conteggio;
        }
    }
    out << "  [" << conteggio << " citta']";
}



// Quicksort per ordinare l'array di archi per peso crescente

void scambia(Edge& a, Edge& b) {
    Edge tmp = a;
    a = b;
    b = tmp;
}

int partiziona(Edge arr[], int basso, int alto) {
    float pivot = arr[alto].w;
    int i = basso - 1;
    for (int j = basso; j < alto; ++j) {
        if (arr[j].w < pivot) {
            ++i;
            scambia(arr[i], arr[j]);
        }
    }
    scambia(arr[i + 1], arr[alto]);
    return i + 1;
}

void quicksort(Edge arr[], int basso, int alto) {
    if (basso < alto) {
        int p = partiziona(arr, basso, alto);
        quicksort(arr, basso, p - 1);
        quicksort(arr, p + 1, alto);
    }
}

int main() {
    const char* filename = "distanze_linea_aria_capoluoghi_con_id.csv";

    ifstream file(filename);
    if (!file) {
        cerr << "Errore apertura file\n";
        return 1;
    }

    const int N = 107; // numero capoluoghi

    // allocazione matrice 2D dinamica
    float** dist = new float*[N + 1];
    for (int i = 0; i <= N; ++i) {
        dist[i] = new float[N + 1];
        for (int j = 0; j <= N; ++j)
            dist[i][j] = 0.0f;
    }

   
    string* nome = new string[N + 1];

    int maxEdges = N * (N - 1) / 2;
    Edge* edges = new Edge[maxEdges];
    int numEdges = 0;

    string line;
    getline(file, line); // salta intestazione

    while (getline(file, line)) {
        stringstream ss(line);
        string field;

        int origine_id = 0;
        int destinazione_id = 0;
        float km = 0.0f;

        getline(ss, field, ',');
        origine_id = stoi(field);

        getline(ss, field, ',');
        destinazione_id = stoi(field);

        string origine_nome, destinazione_nome;
        getline(ss, field, ',');
        origine_nome = field;                       

        getline(ss, field, ',');
        destinazione_nome = field;                   

        // distanza km (ORIGINALE)
        getline(ss, field, ',');
        km = stof(field);

        dist[origine_id][destinazione_id] = km;
        dist[destinazione_id][origine_id] = km;

        
        // salvo i nomi la prima volta che incontro un id
        if (nome[origine_id].empty())      nome[origine_id] = origine_nome;
        if (nome[destinazione_id].empty()) nome[destinazione_id] = destinazione_nome;

        
        // il CSV contiene sia la riga A->B che B->A: prendo l'arco una
        // sola volta, altrimenti Kruskal vedrebbe ogni distanza due volte
        if (origine_id < destinazione_id) {
            edges[numEdges].u = origine_id;
            edges[numEdges].v = destinazione_id;
            edges[numEdges].w = km;
            ++numEdges;
        }
    }

    cout << "Distanza 1 -> 2: " << dist[1][2] << " km\n";
    cout << "Numero di archi caricati: " << numEdges << "\n\n";


    quicksort(edges, 0, numEdges - 1);

    parent_ds = new int[N + 1];
    rank_ds   = new int[N + 1];
    for (int i = 0; i <= N; ++i) {
        parent_ds[i] = i;
        rank_ds[i] = 0;
    }

    Edge* mst = new Edge[N - 1]; 
    int mstSize = 0;

    const int K = 10; // quanti ultimi archi mostrare

    ofstream fileCluster("cluster_finali.txt");
    if (!fileCluster) {
        cerr << "Attenzione: impossibile creare cluster_finali.txt, stampo solo a video\n";
    }

    for (int i = 0; i < numEdges && mstSize < N - 1; ++i) {
        int radiceU = trova(edges[i].u);
        int radiceV = trova(edges[i].v);
        if (radiceU == radiceV) continue; // scarterebbe un ciclo: arco non accettato

        bool eUltimoArco = (mstSize >= N - 1 - K);
        if (eUltimoArco && fileCluster) {
            fileCluster << "--- Fusione " << (mstSize + 1) << "/" << (N - 1) << ": "
                        << nome[edges[i].u] << " <-> " << nome[edges[i].v] << "   (";
            stampaUnaCifraDecimale(fileCluster, edges[i].w);
            fileCluster << " km) ---\n";
            fileCluster << "  Cluster A: ";
            stampaCluster(fileCluster, nome, N, radiceU);
            fileCluster << "\n  Cluster B: ";
            stampaCluster(fileCluster, nome, N, radiceV);
            fileCluster << "\n\n";
        }

        unisci(edges[i].u, edges[i].v); // fonde i due cluster (radiceU e radiceV diventano lo stesso)
        mst[mstSize] = edges[i];
        ++mstSize;
    }

    fileCluster.close(); 

    cout << "Archi nel Minimum Spanning Tree: " << mstSize
         << " (attesi " << N - 1 << ")\n\n";

   
    int daMostrare = (K < mstSize) ? K : mstSize;
    cout << "===== Ultimi " << daMostrare << " archi aggiunti da Kruskal =====\n";
    cout << "(i piu' costosi: collegano gruppi di citta' altrimenti isolati)\n\n";

    int start = mstSize - daMostrare;
    for (int i = mstSize - 1; i >= start; --i) {
        cout << " - " << nome[mst[i].u] << " <-> " << nome[mst[i].v] << "   (";
        stampaUnaCifraDecimale(cout, mst[i].w);
        cout << " km)\n";
    }
    cout << "\nDettaglio completo dei cluster (chi c'era in ciascun gruppo prima\n"
         << "di ogni fusione) scritto in: cluster_finali.txt\n";

    for (int i = 0; i <= N; ++i)
        delete[] dist[i];
    delete[] dist;

    delete[] nome;
    delete[] edges;
    delete[] mst;
    delete[] parent_ds;
    delete[] rank_ds;

    return 0;
}
/*Felipe Urbano Cristofoli
  Lucca Daniel Scremin
  Alessandro Inzaina*/  
#include <fstream>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
using namespace std;

int ct_read = 0;

int max_dim = 1000;
int ntests  = 100; //numero di serie da provare, nel file data.csv ci sono 100 righe
int n       = 0;

static const int DATA_MIN = -1676;
static const int BASE     = 128;   /* la base del radix sort(2^7=128).Determina quanti bucket usiamo per passata e quindi la dimensione di cnt[]
Scelto per minimizzare il costo totale con 2 passate */

/*
 * Radix Sort LSD a 2 passate, base 128 (7 bit).
 *
 *
 * SOLUZIONE: usare base 128 -> cnt[] ha solo 128 elementi.
 * La prefix sum costa solo 128 letture (running sum in registro).
 * Le 2 passate coprono 14 bit totali (7+7), sufficienti per il range.
 *
 * CONTEGGIO LETTURE per passata (n=1000, BASE=128):
 *
 *   Count:
 *     A[i] (o out[i])      per i=0..999    -> 1000 letture
 *     cnt[digit]++         legge cnt[digit] -> 1000 letture
 *
 *   Prefix sum (running sum in registro):
 *     cnt[k]               per k=0..127    ->  128 letture
 *     (il valore cumulativo sta in 'running', variabile registro)
 *
 *   Scatter:
 *     A[i] (o out[i])      lettura valore  -> 1000 letture
 *     cnt[digit]           legge posizione -> 1000 letture
 *     (poi cnt[digit]++ e out[pos]=val: scritture, gratis)
 *
 *   TOTALE per passata: 1000+1000+128+1000+1000 = 4128 letture
 *
 *   TOTALE 2 passate: 4128 + 4128 = 8256 letture per serie
 *   TOTALE 100 serie: 825600 letture
 *
 */

/* Cuore dell'algoritmo. Esegue una singola passata del radix sort: legge da src[], ordina per un gruppo di 7 bit e scrive in dst[]  */
void radix_pass(int *src, int *dst, int sz, int bit_shift)
{
    int cnt[BASE] = {};  /* azzerato, 0 reads */

    /* corre src[] una volta. Per ogni elemento: legge src[i] (1 read), calcola il digit con operazioni bitwise, legge cnt[digit] per incrementarlo (1 read).
     Formula digit: sposta i bit di interesse in posizione bassa con >> bit_shift, poi prende solo 7 bit con & 127.*/
    for (int i = 0; i < sz; i++) {
        ct_read++;                           /* lettura src[i]     */
        int digit = ((src[i] - DATA_MIN) >> bit_shift) & (BASE - 1);
        ct_read++;                           /* lettura cnt[digit] */
        cnt[digit]++; // scrittura, gratis
    }
    /* Cos'è >> bit_shift?
Lo shift a destra >> N sposta tutti i bit verso destra di N posizioni, buttando via i bit più bassi.
 È equivalente a dividere per 2^N senza resto.
9307 + 1676 = 10983
10983 in binario = 10 1010 1100 0111

10983 >> 0 = 10983        (non sposta nulla, prende i bit 0-6)
10983 >> 7 = 85           (sposta di 7, prende i bit 7-13)

Cos'è & 127?
127 in binario è 0111 1111 — sette uni di fila. L'AND bit a bit con 127 azzera tutti i bit sopra il settimo, tenendo solo i 7 bit bassi.
 È una maschera.
10983 & 127:
  10983 = ... 1010 1100 0111
    127 = ... 0000 0111 1111
  AND   = ... 0000 0100 0111  = 71*/

    /* ── prefix sum: 1 sola lettura per elemento di cnt[]t
         usando 'running' come accumulatore in registro ── */
    int running = 0;
    for (int k = 0; k < BASE; k++) {
        ct_read++;                           /* lettura cnt[k]     */
        int c  = cnt[k];
        cnt[k] = running;                    /* scrittura (gratis) */
        running += c;                        /* registro, gratis   */
    }

    /* ── scatter: legge src[i] e cnt[digit] (1 volta sola) ── */
    for (int i = 0; i < sz; i++) {
        ct_read++;                           /* lettura src[i]     */
        int digit = ((src[i] - DATA_MIN) >> bit_shift) & (BASE - 1);
        ct_read++;                           /* lettura cnt[digit] */
        int pos = cnt[digit];
        cnt[digit]++;                        /* scrittura (gratis) */
        dst[pos] = src[i];                   /* scrittura (gratis) */
    }
}

void radix_sort(int *A, int *out, int sz)
{
    radix_pass(A,   out, sz, 0);   /* passata 1: bit 0-6  */
    radix_pass(out, A,   sz, 7);   /* passata 2: bit 7-13 */
    /* dopo la passata 2 il risultato è già in A[] */
}

void print_array(int *A, int dim) {
    for (int j = 0; j < dim; j++) printf("%d ", A[j]);
    printf("\n");
}

int parse_cmd(int argc, char **argv) {
    max_dim = 1000;
    for (int i = 1; i < argc; i++) {
        if (argv[i][1] == 't') ntests = atoi(argv[i] + 3);
    }
    return 0;
}

int main(int argc, char **argv) {
    if (parse_cmd(argc, argv)) return 1;

    n = max_dim;

    int *A   = new int[n];
    int *out = new int[n];

    ifstream input_data;
    input_data.open("data.csv");
    if (!input_data.is_open()) {
        fprintf(stderr, "Errore: impossibile aprire data.csv\n");
        return 1;
    }

    int  read_min = -1;
    int  read_max = -1;
    long read_avg = 0;

    for (int test = 0; test < ntests; test++) {

        for (int i = 0; i < n; i++) {
            char comma;
            input_data >> A[i];
            input_data >> comma;
        }

        
        ct_read = 0;

        radix_sort(A, out, n);

        /* stampa array ordinato */
        printf("Array ordinato (serie %d):\n", test);
        print_array(A, n);

        /* stampa letture RAM */
        printf(">>> Letture in memoria RAM per questa serie: %d\n\n", ct_read);

        read_avg += ct_read;
        if (read_min < 0 || read_min > ct_read) read_min = ct_read;
        if (read_max < 0 || read_max < ct_read) read_max = ct_read;

        printf("Test %d %d\n", test, ct_read);
    }

    printf("N test: %d, Min: %d, Med: %.1f, Max: %d\n",
           ntests,
           read_min, (0.0 + read_avg) / ntests, read_max);

    printf(">>> TOTALE letture in memoria RAM (tutte le serie): %ld\n", read_avg);

    delete[] A;
    delete[] out;

    return 0;
}

/*I tre cicli non hanno nessun if, e utilizzano costanti: BASE e sz. 
sz = 1000, BASE = 128, 2 passate (14/2) il risultato è sempre (4*1000 +120) * 2 = 8256*/
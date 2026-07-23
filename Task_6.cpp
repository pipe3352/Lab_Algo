#include <ctype.h> 
#include <stdio.h>
#include <string.h>

int parse_cmd(int argc, char **argv) {
    /// controllo argomenti (validazione delle flag -v/-g)
    int ok_parse = 0;
    for (int i = 1; i < argc; i++) {
        if (argv[i][1] == 'v') {
            ok_parse = 1;
        }
        if (argv[i][1] == 'g') {
            ok_parse = 1;
        }
    }

    if (argc > 1 && !ok_parse) {
        printf("Usage: %s [Options]\n", argv[0]);
        printf("Options:\n");
        printf("  -verbose: Abilita stampe durante l'esecuzione dell'algoritmo\n");
        printf("  -graph: creazione file di dot con il grafo dell'esecuzione (forza d=1 t=1)\n");
        return 1;
    }

    return 0;
}

const int MAX_TOKEN_LEN = 64; // lunghezza massima testo di un token

// tipo di un token:
// 'I' identificatore/keyword   'N' numero
// 'S' stringa "..."            'C' carattere '...'
// 'B' parentesi graffa { }     (delimitatore di BLOCCO)
// 'P' altra punteggiatura ( ) [ ] ; , .
// 'O' operatore (anche multi-carattere: == != <= ...)
// 'M' commento                 'W' spazi/tab/a-capo
typedef struct {
    char type;
    char text[MAX_TOKEN_LEN];
} token_t;

int KEEP_WHITESPACE = 1; // se 1 gli spazi/tab diventano token 'W' possono essere aggiunti/tolti senza penalita

// legge un file sorgente e lo spezza in un array di token
//l'array va allocato dal chiamante con almeno "dimensione file" posizioni:nel caso peggiore ogni carattere e' un token
int tokenizza(const char *filename, token_t *tokens, int max_tokens) {

    FILE *f = fopen(filename, "rb");
    if (f == NULL) {
        printf("ERRORE: impossibile aprire il file %s\n", filename);
        return -1;
    }

    fseek(f, 0, SEEK_END);
    int fsize = (int)ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buf = new char[fsize + 1];
    int letti = (int)fread(buf, 1, fsize, f);
    buf[letti] = 0;
    fclose(f);

    static const char *op3[] = {"<<=", ">>=", "...", NULL};
    static const char *op2[] = {"==", "!=", "<=", ">=", "&&", "||", "->",
                                "::", "+=", "-=", "*=", "/=", "%=", "&=",
                                "|=", "^=", "++", "--", "<<", ">>", NULL};

    int pos = 0;
    int ntok = 0;

    while (pos < letti) {

        if (ntok >= max_tokens - 1) /// margine di sicurezza
            break;

        char c = buf[pos];

        // spazi / tab / a-capo
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            int start = pos;
            while (pos < letti && (buf[pos] == ' ' || buf[pos] == '\t' ||
                                    buf[pos] == '\r' || buf[pos] == '\n'))
                pos++;
            if (KEEP_WHITESPACE) {
                int len = pos - start;
                if (len > MAX_TOKEN_LEN - 1)
                    len = MAX_TOKEN_LEN - 1;
                tokens[ntok].type = 'W';
                strncpy(tokens[ntok].text, buf + start, len);
                tokens[ntok].text[len] = 0;
                ntok++;
            }
            continue;
        }

        // commento di linea
        if (c == '/' && pos + 1 < letti && buf[pos + 1] == '/') {
            int start = pos;
            while (pos < letti && buf[pos] != '\n')
                pos++;
            int len = pos - start;
            if (len > MAX_TOKEN_LEN - 1)
                len = MAX_TOKEN_LEN - 1;
            tokens[ntok].type = 'M';
            strncpy(tokens[ntok].text, buf + start, len);
            tokens[ntok].text[len] = 0;
            ntok++;
            continue;
        }

        // commento multilinea
        if (c == '/' && pos + 1 < letti && buf[pos + 1] == '*') {
            int start = pos;
            pos += 2;
            while (pos + 1 < letti && !(buf[pos] == '*' && buf[pos + 1] == '/'))
                pos++;
            pos = (pos + 1 < letti) ? pos + 2 : letti;
            int len = pos - start;
            if (len > MAX_TOKEN_LEN - 1)
                len = MAX_TOKEN_LEN - 1;
            tokens[ntok].type = 'M';
            strncpy(tokens[ntok].text, buf + start, len);
            tokens[ntok].text[len] = 0;
            ntok++;
            continue;
        }

        // stringa "..."
        if (c == '"') {
            int start = pos;
            pos++;
            while (pos < letti && buf[pos] != '"') {
                if (buf[pos] == '\\')
                    pos++;
                pos++;
            }
            if (pos < letti)
                pos++;
            int len = pos - start;
            if (len > MAX_TOKEN_LEN - 1)
                len = MAX_TOKEN_LEN - 1;
            tokens[ntok].type = 'S';
            strncpy(tokens[ntok].text, buf + start, len);
            tokens[ntok].text[len] = 0;
            ntok++;
            continue;
        }

        // carattere '...'
        if (c == '\'') {
            int start = pos;
            pos++;
            while (pos < letti && buf[pos] != '\'') {
                if (buf[pos] == '\\')
                    pos++;
                pos++;
            }
            if (pos < letti)
                pos++;
            int len = pos - start;
            if (len > MAX_TOKEN_LEN - 1)
                len = MAX_TOKEN_LEN - 1;
            tokens[ntok].type = 'C';
            strncpy(tokens[ntok].text, buf + start, len);
            tokens[ntok].text[len] = 0;
            ntok++;
            continue;
        }

        // numero 
        if (isdigit((unsigned char)c) ||
            (c == '.' && pos + 1 < letti && isdigit((unsigned char)buf[pos + 1]))) {
            int start = pos;
            while (pos < letti && (isalnum((unsigned char)buf[pos]) ||
                                    buf[pos] == '.'))
                pos++;
            int len = pos - start;
            if (len > MAX_TOKEN_LEN - 1)
                len = MAX_TOKEN_LEN - 1;
            tokens[ntok].type = 'N';
            strncpy(tokens[ntok].text, buf + start, len);
            tokens[ntok].text[len] = 0;
            ntok++;
            continue;
        }

        // identificatore / keyword
        if (isalpha((unsigned char)c) || c == '_') {
            int start = pos;
            while (pos < letti &&
                   (isalnum((unsigned char)buf[pos]) || buf[pos] == '_'))
                pos++;
            int len = pos - start;
            if (len > MAX_TOKEN_LEN - 1)
                len = MAX_TOKEN_LEN - 1;
            tokens[ntok].type = 'I';
            strncpy(tokens[ntok].text, buf + start, len);
            tokens[ntok].text[len] = 0;
            ntok++;
            continue;
        }

        // delimitatori di blocco: { }
        if (c == '{' || c == '}') {
            tokens[ntok].type = 'B';
            tokens[ntok].text[0] = c;
            tokens[ntok].text[1] = 0;
            ntok++;
            pos++;
            continue;
        }

        // operatori multi-carattere (3, poi 2 caratteri)
        {
            int fatto = 0;
            for (int k = 0; op3[k] != NULL && !fatto; k++) {
                int l = strlen(op3[k]);
                if (pos + l <= letti && strncmp(buf + pos, op3[k], l) == 0) {
                    tokens[ntok].type = 'O';
                    strncpy(tokens[ntok].text, op3[k], l);
                    tokens[ntok].text[l] = 0;
                    ntok++;
                    pos += l;
                    fatto = 1;
                }
            }
            if (fatto)
                continue;
            for (int k = 0; op2[k] != NULL && !fatto; k++) {
                int l = strlen(op2[k]);
                if (pos + l <= letti && strncmp(buf + pos, op2[k], l) == 0) {
                    tokens[ntok].type = 'O';
                    strncpy(tokens[ntok].text, op2[k], l);
                    tokens[ntok].text[l] = 0;
                    ntok++;
                    pos += l;
                    fatto = 1;
                }
            }
            if (fatto)
                continue;
        }

        // punteggiatura / operatore singolo carattere
        tokens[ntok].type = 'P';
        tokens[ntok].text[0] = c;
        tokens[ntok].text[1] = 0;
        ntok++;
        pos++;
    }

    delete[] buf;
    return ntok;
}

// punteggi usati dallo scoring dei token 
const int SCORE_BLOCCO_MATCH = 50;    // { con {, } con }: alta priorita' strutturale
const int SCORE_BLOCCO_MISMATCH = -50; // { con } (o viceversa): struttura incompatibile
const int SCORE_MATCH = 3;            // token identici
const int SCORE_MATCH_SOFT_ID = 1;    // stesso ruolo (identificatore) ma testo diverso -> rinomina
const int SCORE_MISMATCH = -2;        // mismatch normale
const int SCORE_MISMATCH_HARD = -30;  // identificatore vs numero

// costo di inserimento/cancellazione di un singolo token
int costo_indel_token(token_t &t) {
    if (t.type == 'W')
        return 0;  // spazi/tab si aggiungono/tolgono senza penalita'
    if (t.type == 'B')
        return -40; // cancellare/inserire una graffa altera la struttura: molto costoso
    return -3;
}

// punteggio di allineamento in diagonale fra due token 
int score_token(token_t &a, token_t &b) {

    // priorita' alla struttura a blocchi: le graffe si allineano per prime
    if (a.type == 'B' && b.type == 'B')
        return (strcmp(a.text, b.text) == 0) ? SCORE_BLOCCO_MATCH
                                              : SCORE_BLOCCO_MISMATCH;

    // spazi/tab: nessuna penalita' se combaciano
    if (a.type == 'W' && b.type == 'W')
        return 0;
    if (a.type == 'W' || b.type == 'W')
        return -1000;

    // tipi diversi 
    if (a.type != b.type) {
        if ((a.type == 'I' && b.type == 'N') || (a.type == 'N' && b.type == 'I'))
            return SCORE_MISMATCH_HARD;
        return SCORE_MISMATCH;
    }

    // stesso tipo
    if (strcmp(a.text, b.text) == 0)
        return SCORE_MATCH;

    if (a.type == 'I')
        return SCORE_MATCH_SOFT_ID; // tollerante alla rinomina di variabili/funzioni

    if (a.type == 'M')
        return 0; // commenti diversi

    return SCORE_MISMATCH;
}

//azione elementare del diff, ricostruita dal traceback della matrice P
typedef struct {
    char op;              // '=' invariato  '~' rinominato/modificato (stesso tipo)
                           // '!' sostituito (tipo diverso)  '-' cancellato  '+' aggiunto
    char testo_vecchio[MAX_TOKEN_LEN];
    char testo_nuovo[MAX_TOKEN_LEN];
} azione_t;


void stampa_azione(azione_t &a) {
    switch (a.op) {
    case '=':
        printf("  %s\n", a.testo_vecchio);
        break;
    case '-':
        printf("- %s\n", a.testo_vecchio);
        break;
    case '+':
        printf("+ %s\n", a.testo_nuovo);
        break;
    case '~':
        printf("~ %s -> %s\n", a.testo_vecchio, a.testo_nuovo);
        break;
    case '!':
        printf("! %s -> %s\n", a.testo_vecchio, a.testo_nuovo);
        break;
    }
}


void confronta_file(const char *file1, const char *file2) {

    FILE *ftmp = fopen(file1, "rb");
    if (ftmp == NULL) {
        printf("ERRORE: impossibile aprire %s\n", file1);
        return;
    }
    fseek(ftmp, 0, SEEK_END);
    int size1 = (int)ftell(ftmp);
    fclose(ftmp);

    ftmp = fopen(file2, "rb");
    if (ftmp == NULL) {
        printf("ERRORE: impossibile aprire %s\n", file2);
        return;
    }
    fseek(ftmp, 0, SEEK_END);
    int size2 = (int)ftell(ftmp);
    fclose(ftmp);

    token_t *tok1 = new token_t[size1 + 10];
    token_t *tok2 = new token_t[size2 + 10];

    int n1 = tokenizza(file1, tok1, size1 + 10);
    int n2 = tokenizza(file2, tok2, size2 + 10);

    printf("File 1: %s (%d token)\n", file1, n1);
    printf("File 2: %s (%d token)\n", file2, n2);

    // matrice dei punteggi
    int **M = new int *[n1 + 1];
    for (int i = 0; i < n1 + 1; i++)
        M[i] = new int[n2 + 1];

    // matrice del traceback: 0 sopra (cancellazione da file1)
    //                              1 sinistra (inserimento da file2)
    //                              2 diagonale (match/mismatch)
    char **P = new char *[n1 + 1];
    for (int i = 0; i < n1 + 1; i++)
        P[i] = new char[n2 + 1];

    M[0][0] = 0;
    P[0][0] = -1;
    for (int i = 1; i < n1 + 1; i++) {
        M[i][0] = M[i - 1][0] + costo_indel_token(tok1[i - 1]);
        P[i][0] = 0;
    }
    for (int j = 1; j < n2 + 1; j++) {
        M[0][j] = M[0][j - 1] + costo_indel_token(tok2[j - 1]);
        P[0][j] = 1;
    }

    for (int i = 1; i < n1 + 1; i++)
        for (int j = 1; j < n2 + 1; j++) {

            int diag = M[i - 1][j - 1] + score_token(tok1[i - 1], tok2[j - 1]);
            int sopra = M[i - 1][j] + costo_indel_token(tok1[i - 1]);
            int sinistra = M[i][j - 1] + costo_indel_token(tok2[j - 1]);

            int max = diag;
            M[i][j] = diag;
            P[i][j] = 2;

            if (max < sopra) {
                max = sopra;
                M[i][j] = sopra;
                P[i][j] = 0;
            }

            if (max < sinistra) {
                max = sinistra;
                M[i][j] = sinistra;
                P[i][j] = 1;
            }
        }

    printf("Punteggio di allineamento: %d\n\n", M[n1][n2]);

    azione_t *azioni = new azione_t[n1 + n2 + 2];
    int nazioni = 0;

    int i = n1;
    int j = n2;
    while (i > 0 || j > 0) {

        if (i > 0 && j > 0 && P[i][j] == 2) {

            token_t &a = tok1[i - 1];
            token_t &b = tok2[j - 1];

            if (a.type == 'W' && b.type == 'W')
                azioni[nazioni].op = '='; // spazi/tab 
            else if (a.type == b.type && strcmp(a.text, b.text) == 0)
                azioni[nazioni].op = '=';
            else if (a.type == b.type)
                azioni[nazioni].op = '~'; // stesso ruolo, testo diverso 
            else
                azioni[nazioni].op = '!'; // tipo diverso

            strncpy(azioni[nazioni].testo_vecchio, a.text, MAX_TOKEN_LEN);
            strncpy(azioni[nazioni].testo_nuovo, b.text, MAX_TOKEN_LEN);
            nazioni++;
            i--;
            j--;

        } else if (j == 0 || (i > 0 && P[i][j] == 0)) {

            azioni[nazioni].op = '-';
            strncpy(azioni[nazioni].testo_vecchio, tok1[i - 1].text, MAX_TOKEN_LEN);
            azioni[nazioni].testo_nuovo[0] = 0;
            nazioni++;
            i--;

        } else {

            azioni[nazioni].op = '+';
            azioni[nazioni].testo_vecchio[0] = 0;
            strncpy(azioni[nazioni].testo_nuovo, tok2[j - 1].text, MAX_TOKEN_LEN);
            nazioni++;
            j--;
        }
    }

    printf("========================================================================\n");
    printf("LEGENDA (ogni riga = un token del codice):\n");
    printf("  <token>              token invariato (identico in entrambi i file)\n");
    printf("- <token>              token cancellato (solo nel file 1)\n");
    printf("+ <token>              token aggiunto (solo nel file 2)\n");
    printf("~ <vecchio> -> <nuovo> modificato/rinominato (stesso ruolo, es. rinomina variabile)\n");
    printf("! <vecchio> -> <nuovo> cambiamento non tollerato (tipo diverso, es. identificatore/numero)\n");
    printf("========================================================================\n\n");

    int n_del = 0, n_add = 0, n_mod = 0;
    for (int k = nazioni - 1; k >= 0; k--) {
        stampa_azione(azioni[k]);
        if (azioni[k].op == '-')
            n_del++;
        else if (azioni[k].op == '+')
            n_add++;
        else if (azioni[k].op == '~' || azioni[k].op == '!')
            n_mod++;
    }

    printf("\n========================================================================\n");
    printf("Riepilogo cambiamenti: %d cancellazioni, %d aggiunte, %d modifiche\n",
           n_del, n_add, n_mod);

    delete[] azioni;
    for (int k = 0; k < n1 + 1; k++)
        delete[] M[k];
    delete[] M;
    for (int k = 0; k < n1 + 1; k++)
        delete[] P[k];
    delete[] P;
    delete[] tok1;
    delete[] tok2;
}

int main(int argc, char **argv) {

    const char *file1 = "test1.cpp";
    const char *file2 = "test2.cpp";

    if (argc == 3) {
        
        file1 = argv[1];
        file2 = argv[2];
    } else {
        if (parse_cmd(argc, argv))
            return 1;
    }

    confronta_file(file1, file2);

    return 0;
}
/*Felipe Urbano Cristofoli
  Lucca Daniel Scremin
  Alessandro Inzaina*/  
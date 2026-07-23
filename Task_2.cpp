#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>

using namespace std;

//Funzioni di supporto
int my_max(int a, int b) { return (a > b) ? a : b; }
int my_abs(int a) { return (a < 0) ? -a : a; }


// Struttura base del nodo dell'albero binario
struct TreeNode {
    int val;
    TreeNode* left;
    TreeNode* right;
    TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
};


// coda FIFO (First In, First Out) usando una lista concatenata unidirezionale.
struct QueueNode {
    TreeNode* data;  // Il payload è il puntatore al nodo dell'albero
    QueueNode* next; // Puntatore al prossimo elemento nella coda
    QueueNode(TreeNode* node) : data(node), next(nullptr) {}
};

struct CustomQueue {
    QueueNode* front; // Puntatore alla testa 
    QueueNode* rear;  // Puntatore alla coda 

    CustomQueue() : front(nullptr), rear(nullptr) {}

    bool isEmpty() { return front == nullptr; }

    void push(TreeNode* node) {
        QueueNode* temp = new QueueNode(node);
        if (rear == nullptr) {
            front = rear = temp;
            return;
        }
        rear->next = temp;
        rear = temp;
    }

    TreeNode* pop() {
        if (isEmpty()) return nullptr;

        // Salviamo il nodo temporaneamente per poterlo deallocare dalla memoria.
    
        QueueNode* temp = front;
        TreeNode* node = temp->data;

        front = front->next; // Spostiamo la testa in avanti

        // Se estraendo l'ultimo elemento la coda si svuota, dobbiamo resettare anche rear
        if (front == nullptr) rear = nullptr;

        delete temp; 
        return node;
    }
};


// FUNZIONI PER L'ESPORTAZIONE GRAPHVIZ (.DOT)

void writeDotNodes(TreeNode* root, ofstream& out) {
    if (root == nullptr) return;
    out << "    \"" << root << "\" [label=\"" << root->val << "\"];\n";

    // --- Gestione Figlio Sinistro ---
    if (root->left != nullptr) {
        out << "    \"" << root << "\" -> \"" << root->left << "\";\n";
        writeDotNodes(root->left, out);
    } else if (root->right != nullptr) {
        
        out << "    \"null_L_" << root << "\" [shape=point, style=invis];\n";
        out << "    \"" << root << "\" -> \"null_L_" << root << "\" [style=invis];\n";
    }

    // --- Gestione Figlio Destro ---
    if (root->right != nullptr) {
        out << "    \"" << root << "\" -> \"" << root->right << "\";\n";
        writeDotNodes(root->right, out);
    } else if (root->left != nullptr) {
        out << "    \"null_R_" << root << "\" [shape=point, style=invis];\n";
        out << "    \"" << root << "\" -> \"null_R_" << root << "\" [style=invis];\n";
    }
}

void generateDotFile(TreeNode* root, const char* filename) {
    ofstream out(filename);
    if (!out) {
        cout << "Errore: impossibile creare il file " << filename << endl;
        return;
    }
    out << "digraph BinaryTree {\n";
    out << "    node [fontname=\"Arial\", shape=circle];\n";
    if (root != nullptr) writeDotNodes(root, out);
    else out << "    \"Albero Vuoto\";\n";
    out << "}\n";
    out.close();
}


// 1. FLIP ALBERO

TreeNode* flipTree(TreeNode* root) {
    if (root == nullptr) return nullptr;

    // Qui scambiamo prima i figli del nodo corrente...
    TreeNode* temp = root->left;
    root->left = root->right;
    root->right = temp;

    flipTree(root->left);
    flipTree(root->right);

    return root;
}


// 2. CALCOLO PROFONDITÀ E ALTEZZA

int calcolaProfonditaAltezza(TreeNode* root, int depth = 0) {
    if (root == nullptr) return -1; 

    // La profondità viene passata dall'alto verso il basso
    // mentre l'altezza viene calcolata dal basso verso l'alto 
    int leftHeight = calcolaProfonditaAltezza(root->left, depth + 1);
    int rightHeight = calcolaProfonditaAltezza(root->right, depth + 1);

    int height = 1 + my_max(leftHeight, rightHeight);

    cout << "Nodo: " << root->val
         << "\t| Profondita': " << depth
         << "\t| Altezza: " << height << endl;

    return height;
}


// 3. IS BALANCED (Complessità O(n))

int checkBalance(TreeNode* root) {
    if (root == nullptr) return -1;

    // Se un sottoalbero rileva uno sbilanciamento, ritorna -2.
   
    int leftHeight = checkBalance(root->left);
    if (leftHeight == -2) return -2;

    int rightHeight = checkBalance(root->right);
    if (rightHeight == -2) return -2;

    // Il controllo effettivo del bilanciamento del nodo corrente
    if (my_abs(leftHeight - rightHeight) > 1) return -2;

    return 1 + my_max(leftHeight, rightHeight);
}

bool isBalanced(TreeNode* root) {
    // Se la funzione di supporto non ha ritornato l'errore -2, è bilanciato
    return checkBalance(root) != -2;
}


// 4. IS COMPLETE

bool isComplete(TreeNode* root) {
    if (root == nullptr) return true;

    CustomQueue q;
    q.push(root);

    // Flag fondamentale per la logica dell'albero completo
    bool seenNull = false;

    // Attraversamento in ampiezza (BFS - Livello per Livello)
    while (!q.isEmpty()) {
        TreeNode* curr = q.pop();

        if (curr == nullptr) {
            // Quando estraiamo il primo nodo nullptr dalla coda, attiviamo il flag.
            seenNull = true;
        } else {
           
            if (seenNull) {
                
                while (!q.isEmpty()) q.pop();
                return false;
            }
            
            q.push(curr->left);
            q.push(curr->right);
        }
    }
    return true;
}

// 5. LOWEST COMMON ANCESTOR (LCA)

TreeNode* lowestCommonAncestor(TreeNode* root, TreeNode* p, TreeNode* q) {

    if (root == nullptr || root == p || root == q) return root;

    
    TreeNode* leftLCA = lowestCommonAncestor(root->left, p, q);
    TreeNode* rightLCA = lowestCommonAncestor(root->right, p, q);

    if (leftLCA != nullptr && rightLCA != nullptr) return root;

    return (leftLCA != nullptr) ? leftLCA : rightLCA;
}


// FUNZIONI DI SUPPORTO E TESTING


void printTree(TreeNode* root, int space = 0) {
    if (root == nullptr) return;
    int COUNT = 5;
    space += COUNT;
    printTree(root->right, space);
    cout << endl;
    for (int i = COUNT; i < space; i++) cout << " ";
    cout << root->val << "\n";
    printTree(root->left, space);
}

TreeNode* generateRandomTree(int currentDepth, int maxDepth) {
    if (currentDepth >= maxDepth) return nullptr;
    if (currentDepth > 0 && (rand() % 100) > 70) return nullptr;

    TreeNode* node = new TreeNode(rand() % 100);
    node->left = generateRandomTree(currentDepth + 1, maxDepth);
    node->right = generateRandomTree(currentDepth + 1, maxDepth);

    return node;
}

void pickTwoNodes(TreeNode* root, TreeNode*& p, TreeNode*& q) {
    if (root == nullptr) return;
    if (p == nullptr && root->left != nullptr) p = root->left;
    else if (q == nullptr && root->right != nullptr) q = root->right;

    pickTwoNodes(root->left, p, q);
    pickTwoNodes(root->right, p, q);
}

// Pulizia ricorsiva per restituire la memoria allocata dinamicamente
void freeTree(TreeNode* root) {
    if (root == nullptr) return;
    freeTree(root->left);
    freeTree(root->right);
    delete root; // Libera la struct TreeNode
}


int main() {
    srand(time(NULL));

    cout << "=== GENERAZIONE ALBERO CASUALE ===" << endl;
    TreeNode* root = generateRandomTree(0, 4);

    generateDotFile(root, "albero_originale.dot");

    cout << "\nStruttura dell'Albero (su terminale):" << endl;
    printTree(root);
    cout << "\n==================================" << endl;

    cout << "\n1. Test Calcolo Profondita' e Altezza:" << endl;
    calcolaProfonditaAltezza(root);

    cout << "\n2. Test isBalanced:" << endl;
    if (isBalanced(root)) cout << "L'albero E' bilanciato." << endl;
    else cout << "L'albero NON E' bilanciato." << endl;

    cout << "\n3. Test isComplete:" << endl;
    if (isComplete(root)) cout << "L'albero E' completo." << endl;
    else cout << "L'albero NON E' completo." << endl;

    cout << "\n4. Test Lowest Common Ancestor (LCA):" << endl;
    TreeNode* p = nullptr;
    TreeNode* q = nullptr;
    pickTwoNodes(root, p, q);

    if (p && q) {
        cout << "Cerco LCA tra " << p->val << " e " << q->val << "..." << endl;
        TreeNode* lca = lowestCommonAncestor(root, p, q);
        if (lca) cout << "L'Antenato Comune Piu' Basso e': " << lca->val << endl;
    } else {
        cout << "L'albero generato e' troppo piccolo per testare il LCA." << endl;
    }

    cout << "\n5. Test Flip Albero:" << endl;
    root = flipTree(root);
    generateDotFile(root, "albero_flippato.dot");

    cout << "Albero dopo il Flip (Destra e Sinistra invertiti):" << endl;
    printTree(root);

    // Evita memory leaks prima della terminazione del programma
    freeTree(root);
    return 0;
}

/*Felipe Urbano Cristofoli
  Lucca Daniel Scremin
  Alessandro Inzaina*/  
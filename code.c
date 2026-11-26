/**********************************************************
   HUFFMAN CODING FOR DATA COMPRESSION
   - Builds a Huffman tree using a min-heap
   - Generates prefix codes, encodes and decodes text
   - Compares compressed size with ASCII, fixed-length
     codes and run-length encoding (RLE)
   Time complexity: O(n + k log k)
     n = input length, k = distinct characters
**********************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CHARS 256
#define MAX_TEXT  10000

typedef struct Node {
    unsigned char ch;
    int freq;
    struct Node *left, *right;
} Node;

typedef struct {
    Node *items[MAX_CHARS];
    int size;
} MinHeap;

char codes[MAX_CHARS][MAX_CHARS];   /* code string for each character */

/* ---------- min-heap ---------- */
void swap(Node **a, Node **b) { Node *t = *a; *a = *b; *b = t; }

void heapifyUp(MinHeap *h, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->items[p]->freq <= h->items[i]->freq) break;
        swap(&h->items[p], &h->items[i]);
        i = p;
    }
}

void heapifyDown(MinHeap *h, int i) {
    for (;;) {
        int l = 2 * i + 1, r = 2 * i + 2, m = i;
        if (l < h->size && h->items[l]->freq < h->items[m]->freq) m = l;
        if (r < h->size && h->items[r]->freq < h->items[m]->freq) m = r;
        if (m == i) break;
        swap(&h->items[m], &h->items[i]);
        i = m;
    }
}

void push(MinHeap *h, Node *n) {
    h->items[h->size] = n;
    heapifyUp(h, h->size++);
}

Node *pop(MinHeap *h) {
    Node *top = h->items[0];
    h->items[0] = h->items[--h->size];
    heapifyDown(h, 0);
    return top;
}

/* ---------- Huffman tree ---------- */
Node *newNode(unsigned char ch, int freq, Node *l, Node *r) {
    Node *n = (Node *)malloc(sizeof(Node));
    n->ch = ch; n->freq = freq; n->left = l; n->right = r;
    return n;
}

Node *buildTree(int freq[]) {
    MinHeap h; h.size = 0;
    int i;
    for (i = 0; i < MAX_CHARS; i++)
        if (freq[i] > 0) push(&h, newNode((unsigned char)i, freq[i], NULL, NULL));
    if (h.size == 0) return NULL;
    while (h.size > 1) {
        Node *a = pop(&h);
        Node *b = pop(&h);
        push(&h, newNode(0, a->freq + b->freq, a, b));
    }
    return pop(&h);
}

void generateCodes(Node *root, char *path, int depth) {
    if (!root) return;
    if (!root->left && !root->right) {
        if (depth == 0) { path[0] = '0'; depth = 1; }   /* single-character input */
        path[depth] = '\0';
        strcpy(codes[root->ch], path);
        return;
    }
    path[depth] = '0'; generateCodes(root->left, path, depth + 1);
    path[depth] = '1'; generateCodes(root->right, path, depth + 1);
}

void freeTree(Node *r) {
    if (!r) return;
    freeTree(r->left); freeTree(r->right); free(r);
}

/* ---------- decoding ---------- */
void decode(Node *root, const char *bits, char *out) {
    Node *cur = root;
    int k = 0, i;
    if (!root->left && !root->right) {            /* single distinct character */
        for (i = 0; bits[i]; i++) out[k++] = root->ch;
        out[k] = '\0';
        return;
    }
    for (i = 0; bits[i]; i++) {
        cur = (bits[i] == '0') ? cur->left : cur->right;
        if (!cur->left && !cur->right) { out[k++] = cur->ch; cur = root; }
    }
    out[k] = '\0';
}

/* ---------- other techniques (for comparison) ---------- */
int rleSizeBits(const char *s) {
    int i = 0, pairs = 0, n = (int)strlen(s);
    while (i < n) {
        int j = i;
        while (j < n && s[j] == s[i] && j - i < 255) j++;
        pairs++; i = j;
    }
    return pairs * 16;          /* 1 byte symbol + 1 byte count per run */
}

int fixedBitsPerSymbol(int distinct) {
    int b = 1;
    while ((1 << b) < distinct) b++;
    return distinct <= 1 ? 1 : b;
}

int main() {
    char text[MAX_TEXT], path[MAX_CHARS];
    static char encoded[MAX_TEXT * 16], decoded[MAX_TEXT];
    int freq[MAX_CHARS] = {0};
    int i, n, distinct = 0, enc = 0;
    Node *root;

    printf("Enter the text to compress: ");
    if (!fgets(text, sizeof(text), stdin)) return 1;
    text[strcspn(text, "\n")] = '\0';
    n = (int)strlen(text);
    if (n == 0) { printf("Empty input.\n"); return 1; }

    for (i = 0; i < n; i++) freq[(unsigned char)text[i]]++;
    for (i = 0; i < MAX_CHARS; i++) if (freq[i]) distinct++;

    root = buildTree(freq);
    generateCodes(root, path, 0);

    printf("\n--- Huffman Codes ---\n");
    printf("%-8s %-10s %s\n", "Symbol", "Frequency", "Code");
    for (i = 0; i < MAX_CHARS; i++) {
        if (freq[i]) {
            if (i == ' ') printf("%-8s", "' '"); else printf("%-8c", i);
            printf(" %-10d %s\n", freq[i], codes[i]);
        }
    }

    encoded[0] = '\0';
    for (i = 0; i < n; i++) {
        strcat(encoded + enc, codes[(unsigned char)text[i]]);
        enc += (int)strlen(codes[(unsigned char)text[i]]);
    }
    printf("\nEncoded bits : %s\n", encoded);

    decode(root, encoded, decoded);
    printf("Decoded text : %s\n", decoded);
    printf("Lossless check: %s\n", strcmp(text, decoded) == 0 ? "PASSED" : "FAILED");

    {
        int ascii = n * 8;
        int fixed = n * fixedBitsPerSymbol(distinct);
        int rle = rleSizeBits(text);
        printf("\n--- Size Comparison (%d characters) ---\n", n);
        printf("%-26s %6d bits  (100.0%%)\n", "ASCII (8 bits/char)", ascii);
        printf("%-26s %6d bits  (%.1f%%)\n", "Fixed-length codes", fixed, 100.0 * fixed / ascii);
        printf("%-26s %6d bits  (%.1f%%)\n", "Run-length encoding", rle, 100.0 * rle / ascii);
        printf("%-26s %6d bits  (%.1f%%)\n", "Huffman coding", enc, 100.0 * enc / ascii);
        printf("Space saved by Huffman: %.1f%%\n", 100.0 * (ascii - enc) / ascii);
        printf("(Huffman size excludes the code table stored with the data.)\n");
    }

    printf("\nTime complexity: O(n + k log k), n = %d, k = %d\n", n, distinct);

    freeTree(root);
    return 0;
}
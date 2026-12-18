#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

/* ---------- SHA-256 ---------- */
typedef struct { uint32_t h[8]; uint64_t len; uint8_t buf[64]; size_t n; } sha256_ctx;

static const uint32_t K[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };

#define ROTR(x,n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha256_bloc(sha256_ctx *c, const uint8_t *p) {
    uint32_t w[64], a, b, cc, d, e, f, g, h, t1, t2;
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[i*4] << 24 | (uint32_t)p[i*4+1] << 16 | (uint32_t)p[i*4+2] << 8 | p[i*4+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROTR(w[i-15],7) ^ ROTR(w[i-15],18) ^ (w[i-15] >> 3);
        uint32_t s1 = ROTR(w[i-2],17) ^ ROTR(w[i-2],19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a = c->h[0]; b = c->h[1]; cc = c->h[2]; d = c->h[3];
    e = c->h[4]; f = c->h[5]; g = c->h[6]; h = c->h[7];
    for (int i = 0; i < 64; i++) {
        t1 = h + (ROTR(e,6) ^ ROTR(e,11) ^ ROTR(e,25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        t2 = (ROTR(a,2) ^ ROTR(a,13) ^ ROTR(a,22)) + ((a & b) ^ (a & cc) ^ (b & cc));
        h = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += h;
}

static void sha256_init(sha256_ctx *c) {
    static const uint32_t i0[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                                   0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    memcpy(c->h, i0, sizeof i0); c->len = 0; c->n = 0;
}

static void sha256_update(sha256_ctx *c, const uint8_t *d, size_t n) {
    c->len += n;
    while (n--) {
        c->buf[c->n++] = *d++;
        if (c->n == 64) { sha256_bloc(c, c->buf); c->n = 0; }
    }
}

static void sha256_final(sha256_ctx *c, char hex[65]) {
    uint64_t bits = c->len * 8;
    uint8_t pad = 0x80;
    sha256_update(c, &pad, 1);
    pad = 0;
    while (c->n != 56) sha256_update(c, &pad, 1);
    for (int i = 7; i >= 0; i--) { uint8_t b = (uint8_t)(bits >> (i*8)); sha256_update(c, &b, 1); }
    for (int i = 0; i < 8; i++) sprintf(hex + i*8, "%08x", c->h[i]);
}

static void sha256_hex(const uint8_t *d, size_t n, char hex[65]) {
    sha256_ctx c; sha256_init(&c); sha256_update(&c, d, n); sha256_final(&c, hex);
}

/* ---------- Nettoyage HTML ---------- */
static int egal_ci(unsigned char a, unsigned char b) {
    if (a >= 'A' && a <= 'Z') a += 32;
    if (b >= 'A' && b <= 'Z') b += 32;
    return a == b;
}

/* le texte à partir de p commence-t-il par mot (sans tenir compte de la casse) ? */
static int prefixe_ci(const unsigned char *p, size_t reste, const char *mot) {
    size_t m = strlen(mot);
    if (reste < m) return 0;
    for (size_t i = 0; i < m; i++) if (!egal_ci(p[i], (unsigned char)mot[i])) return 0;
    return 1;
}

/* position de mot à partir de 'debut', ou n si absent */
static size_t trouver_ci(const unsigned char *in, size_t n, size_t debut, const char *mot) {
    for (size_t i = debut; i < n; i++) if (prefixe_ci(in + i, n - i, mot)) return i;
    return n;
}

static const struct { const char *nom; char c; } ENTITES[] = {
    {"&amp;",'&'}, {"&lt;",'<'}, {"&gt;",'>'}, {"&quot;",'"'},
    {"&#39;",'\''}, {"&apos;",'\''}, {"&nbsp;",' '} };

/* 'out' doit faire au moins n+1 octets ; renvoie la longueur du texte */
static size_t nettoyer(const unsigned char *in, size_t n, unsigned char *out) {
    size_t o = 0, i = 0;
    int espace = 0;
#define EMIT(ch) do { unsigned char c_ = (ch); \
    if (c_ == ' ' || c_ == '\t' || c_ == '\r' || c_ == '\n') espace = 1; \
    else { if (espace && o > 0) out[o++] = ' '; espace = 0; out[o++] = c_; } } while (0)

    while (i < n) {
        unsigned char c = in[i];
        if (c == '<' && i + 1 < n) {
            unsigned char s = in[i+1];
            int est_balise = (s >= 'a' && s <= 'z') || (s >= 'A' && s <= 'Z') || s == '/' || s == '!';
            if (est_balise) {
                if (prefixe_ci(in + i, n - i, "<!--")) {
                    size_t j = trouver_ci(in, n, i + 4, "-->");
                    i = (j == n) ? n : j + 3;
                } else {
                    const char *fin = NULL;
                    if (prefixe_ci(in + i, n - i, "<script")) fin = "</script";
                    else if (prefixe_ci(in + i, n - i, "<style")) fin = "</style";
                    size_t j = i + 1;
                    if (fin) { j = trouver_ci(in, n, i + 1, fin); if (j == n) break; }
                    while (j < n && in[j] != '>') j++;
                    i = (j < n) ? j + 1 : n;
                }
                espace = 1;   /* une balise sépare deux mots */
                continue;
            }
        }
        if (c == '&') {
            int trouve = 0;
            for (size_t k = 0; k < sizeof ENTITES / sizeof ENTITES[0]; k++) {
                size_t l = strlen(ENTITES[k].nom);
                if (prefixe_ci(in + i, n - i, ENTITES[k].nom)) {
                    EMIT((unsigned char)ENTITES[k].c); i += l; trouve = 1; break;
                }
            }
            if (trouve) continue;
        }
        EMIT(c);
        i++;
    }
#undef EMIT
    return o;
}

/* ---------- Programme ---------- */
int main(int argc, char **argv) {
    int texte_seul = 0;
    const char *chemin = NULL;
    for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--texte") == 0) texte_seul = 1;
        else if (strncmp(argv[i], "--", 2) == 0) {
            fprintf(stderr, "Option inconnue : %s\nUsage : moteur [--texte] [fichier]\n", argv[i]);
            return 2;
        }
        else chemin = argv[i];
    }

    FILE *f = stdin;
    if (chemin) {
        f = fopen(chemin, "rb");
        if (!f) { fprintf(stderr, "Impossible d'ouvrir %s\n", chemin); return 1; }
    }
#ifdef _WIN32
    _setmode(_fileno(f), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    size_t cap = 1 << 16, n = 0;
    unsigned char *in = malloc(cap);
    if (!in) return 1;
    size_t lu;
    while ((lu = fread(in + n, 1, cap - n, f)) > 0) {
        n += lu;
        if (n == cap) {
            cap *= 2;
            unsigned char *tmp = realloc(in, cap);
            if (!tmp) { free(in); return 1; }
            in = tmp;
        }
    }
    if (chemin) fclose(f);

    unsigned char *out = malloc(n + 1);
    if (!out) { free(in); return 1; }
    size_t m = nettoyer(in, n, out);

    if (texte_seul) {
        fwrite(out, 1, m, stdout);
        fputc('\n', stdout);
    } else {
        char h_brut[65], h_texte[65];
        sha256_hex(in, n, h_brut);
        sha256_hex(out, m, h_texte);
        printf("brut=%s\ntexte=%s\n", h_brut, h_texte);
    }
    free(in); free(out);
    return 0;
}
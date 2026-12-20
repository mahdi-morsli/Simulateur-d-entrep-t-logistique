#include "produit.h"
#include <stdlib.h>
#include <string.h>

Produit *produit_creer(const char *reference, const char *nom, double poids,
                       CATEGORIE_PRODUIT categorie, Position etagere,
                       Position prelevement, int stock)
{
    Produit *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    strncpy(p->reference, reference, sizeof p->reference - 1);
    strncpy(p->nom, nom, sizeof p->nom - 1);
    p->poids = poids;
    p->categorie = categorie;
    p->etagere = etagere;
    p->prelevement = prelevement;
    p->stock = stock;
    p->reserve = 0;
    return p;
}

void produit_liberer(void *p) { free(p); }

static int meme_reference(const void *donnee, const void *cle)
{
    return strcmp(((const Produit *)donnee)->reference, (const char *)cle) == 0;
}

Produit *produit_chercher(const Liste *catalogue, const char *reference)
{
    return liste_chercher(catalogue, meme_reference, reference);
}

int produit_disponible(const Produit *p) { return p->stock - p->reserve; }

int produit_categorie_depuis_texte(const char *s, CATEGORIE_PRODUIT *c)
{
    if (strcmp(s, "STANDARD") == 0) { *c = PRODUIT_STANDARD; return 1; }
    if (strcmp(s, "FRAGILE") == 0) { *c = FRAGILE; return 1; }
    if (strcmp(s, "VOLUMINEUX") == 0) { *c = VOLUMINEUX; return 1; }
    return 0;
}

const char *produit_categorie_nom(CATEGORIE_PRODUIT c)
{
    switch (c) {
    case PRODUIT_STANDARD: return "STANDARD";
    case FRAGILE: return "FRAGILE";
    case VOLUMINEUX: return "VOLUMINEUX";
    }
    return "?";
}

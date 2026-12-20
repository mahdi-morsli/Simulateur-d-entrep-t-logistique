#include "fichiers.h"
#include "entrepot.h"
#include "carte.h"
#include "robot.h"
#include "produit.h"
#include "commande.h"
#include "station.h"
#include "liste_triee.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAILLE_LIGNE 4096
#define TAILLE_CHEMIN 1024

/* ------------------------------------------------------------------ */
/* Outils de lecture                                                   */
/* ------------------------------------------------------------------ */

static void erreur(const char *fichier, int ligne, const char *cause)
{
    fprintf(stderr, "Erreur : fichier %s, ligne %d : %s\n", fichier, ligne, cause);
}

/* Lit une ligne sans le '\n' ni le '\r'. Renvoie 1 si une ligne est lue,
 * 0 en fin de fichier, -1 si la ligne est trop longue. */
static int lire_ligne(FILE *f, char *tampon, size_t taille)
{
    if (!fgets(tampon, (int)taille, f)) return 0;
    size_t n = strlen(tampon);
    if (n > 0 && tampon[n - 1] == '\n') {
        tampon[--n] = '\0';
    } else if (!feof(f)) {
        int ch;
        while ((ch = fgetc(f)) != EOF && ch != '\n') {}
        return -1;
    }
    if (n > 0 && tampon[n - 1] == '\r') tampon[--n] = '\0';
    return 1;
}

static char *rogner(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

static int est_vide(const char *s)
{
    for (; *s; s++)
        if (!isspace((unsigned char)*s)) return 0;
    return 1;
}

/* Decoupe s selon sep. Renvoie le nombre de champs (meme s'il depasse max). */
static int decouper(char *s, char sep, char **champs, int max)
{
    int n = 0;
    char *debut = s;
    for (;;) {
        char *p = strchr(debut, sep);
        if (p) *p = '\0';
        if (n < max) champs[n] = rogner(debut);
        n++;
        if (!p) break;
        debut = p + 1;
    }
    return n;
}

static int lire_entier(const char *s, int *valeur)
{
    if (!*s) return 0;
    char *fin;
    errno = 0;
    long v = strtol(s, &fin, 10);
    if (errno || *fin || v < INT_MIN || v > INT_MAX) return 0;
    *valeur = (int)v;
    return 1;
}

static int lire_reel(const char *s, double *valeur)
{
    if (!*s) return 0;
    char *fin;
    errno = 0;
    double v = strtod(s, &fin);
    if (errno || *fin || v != v) return 0;
    *valeur = v;
    return 1;
}

static void construire_chemin(char *chemin, const char *dossier, const char *nom)
{
    snprintf(chemin, TAILLE_CHEMIN, "%s/%s", dossier, nom);
}

/* Lit la ligne d'en-tete d'un CSV et verifie son nombre de champs et son premier champ. */
static int lire_entete(FILE *f, const char *chemin, int nb_champs, const char *premier,
                       const char *attendu)
{
    char tampon[TAILLE_LIGNE];
    char *champs[16];
    char message[256];
    int r = lire_ligne(f, tampon, sizeof tampon);
    if (r <= 0) {
        snprintf(message, sizeof message, "ligne d'en-tete absente (attendu : %s)", attendu);
        erreur(chemin, 1, message);
        return 0;
    }
    int n = decouper(tampon, ';', champs, 16);
    if (n != nb_champs || strcmp(champs[0], premier) != 0) {
        snprintf(message, sizeof message, "en-tete incorrect (attendu : %s)", attendu);
        erreur(chemin, 1, message);
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* carte.txt                                                           */
/* ------------------------------------------------------------------ */

static int charger_carte(Entrepot *e, const char *chemin)
{
    char tampon[TAILLE_LIGNE];
    char message[256];
    FILE *f = fopen(chemin, "r");
    if (!f) {
        erreur(chemin, 0, "impossible d'ouvrir le fichier");
        return 0;
    }
    int largeur, hauteur;
    char reste;
    int r = lire_ligne(f, tampon, sizeof tampon);
    if (r <= 0 || sscanf(tampon, "%d %d %c", &largeur, &hauteur, &reste) != 2 ||
        largeur < 5 || hauteur < 5 || largeur > 1000 || hauteur > 1000) {
        erreur(chemin, 1, "dimensions fausses : 'largeur hauteur' attendus (entiers de 5 a 1000)");
        fclose(f);
        return 0;
    }
    if (!carte_allouer(&e->carte, largeur, hauteur)) {
        erreur(chemin, 1, "memoire insuffisante");
        fclose(f);
        return 0;
    }
    for (int y = 0; y < hauteur; y++) {
        int no = y + 2;
        r = lire_ligne(f, tampon, sizeof tampon);
        if (r == 0) {
            snprintf(message, sizeof message,
                     "dimensions fausses : %d lignes de carte annoncees, %d trouvees", hauteur, y);
            erreur(chemin, no, message);
            fclose(f);
            return 0;
        }
        if (r < 0 || (int)strlen(tampon) != largeur) {
            snprintf(message, sizeof message,
                     "dimensions fausses : ligne de %d caracteres au lieu de %d",
                     r < 0 ? -1 : (int)strlen(tampon), largeur);
            erreur(chemin, no, message);
            fclose(f);
            return 0;
        }
        for (int x = 0; x < largeur; x++) {
            TYPE_CASE t;
            if (!carte_symbole_vers_type(tampon[x], &t)) {
                snprintf(message, sizeof message, "symbole inconnu '%c' en colonne %d", tampon[x], x);
                erreur(chemin, no, message);
                fclose(f);
                return 0;
            }
            e->carte.cases[y][x] = t;
        }
    }
    int no = hauteur + 2;
    while ((r = lire_ligne(f, tampon, sizeof tampon)) != 0) {
        if (r < 0 || !est_vide(tampon)) {
            erreur(chemin, no, "dimensions fausses : lignes en trop apres la carte");
            fclose(f);
            return 0;
        }
        no++;
    }
    fclose(f);

    int ligne;
    if (!carte_valider(&e->carte, &ligne, message, sizeof message)) {
        erreur(chemin, ligne, message);
        return 0;
    }

    /* Stations numerotees dans l'ordre de lecture : gauche a droite, puis haut en bas. */
    int nb_p = 0, nb_c = 0;
    for (int y = 0; y < hauteur; y++) {
        for (int x = 0; x < largeur; x++) {
            Position p = { x, y };
            TYPE_CASE t = e->carte.cases[y][x];
            if (!case_est_station(t)) continue;
            Position acces;
            carte_trouver_acces(&e->carte, p, &acces);
            int numero = (t == STATION_PREPARATION) ? ++nb_p : ++nb_c;
            Station *s = station_creer(t, numero, p, acces);
            if (!s || !liste_ajouter_queue(&e->stations, s)) {
                station_liberer(s);
                erreur(chemin, y + 2, "memoire insuffisante");
                return 0;
            }
        }
    }
    if (nb_p == 0) {
        erreur(chemin, 1, "aucune station de preparation (P) sur la carte");
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* produits.csv : reference;nom;poids_kg;categorie;x;y;stock            */
/* ------------------------------------------------------------------ */

static int charger_produits(Entrepot *e, const char *chemin)
{
    char tampon[TAILLE_LIGNE];
    char message[256];
    char *ch[8];
    FILE *f = fopen(chemin, "r");
    if (!f) {
        erreur(chemin, 0, "impossible d'ouvrir le fichier");
        return 0;
    }
    if (!lire_entete(f, chemin, 7, "reference", "reference;nom;poids_kg;categorie;x;y;stock")) {
        fclose(f);
        return 0;
    }
    int no = 1, r;
    while ((r = lire_ligne(f, tampon, sizeof tampon)) != 0) {
        no++;
        if (r < 0) { erreur(chemin, no, "ligne mal formee : ligne trop longue"); goto echec; }
        if (est_vide(tampon)) continue;
        int n = decouper(tampon, ';', ch, 8);
        if (n != 7) {
            snprintf(message, sizeof message, "ligne mal formee : 7 champs attendus, %d trouves", n);
            erreur(chemin, no, message);
            goto echec;
        }
        if (!*ch[0] || strlen(ch[0]) >= sizeof(((Produit *)0)->reference)) {
            erreur(chemin, no, "ligne mal formee : reference vide ou trop longue");
            goto echec;
        }
        if (produit_chercher(&e->produits, ch[0])) {
            snprintf(message, sizeof message, "reference %s en double", ch[0]);
            erreur(chemin, no, message);
            goto echec;
        }
        if (strlen(ch[1]) >= sizeof(((Produit *)0)->nom)) {
            erreur(chemin, no, "ligne mal formee : nom trop long");
            goto echec;
        }
        double poids;
        if (!lire_reel(ch[2], &poids) || poids <= 0) {
            erreur(chemin, no, "ligne mal formee : poids invalide (reel > 0 attendu)");
            goto echec;
        }
        CATEGORIE_PRODUIT cat;
        if (!produit_categorie_depuis_texte(ch[3], &cat)) {
            snprintf(message, sizeof message,
                     "ligne mal formee : categorie '%s' inconnue (STANDARD, FRAGILE, VOLUMINEUX)", ch[3]);
            erreur(chemin, no, message);
            goto echec;
        }
        Position pos;
        int stock;
        if (!lire_entier(ch[4], &pos.x) || !lire_entier(ch[5], &pos.y)) {
            erreur(chemin, no, "ligne mal formee : coordonnees entieres attendues");
            goto echec;
        }
        if (!carte_dans(&e->carte, pos)) {
            snprintf(message, sizeof message, "position (%d,%d) hors carte", pos.x, pos.y);
            erreur(chemin, no, message);
            goto echec;
        }
        if (carte_type(&e->carte, pos) != ETAGERE) {
            snprintf(message, sizeof message, "produit hors etagere : la case (%d,%d) n'est pas une etagere S",
                     pos.x, pos.y);
            erreur(chemin, no, message);
            goto echec;
        }
        if (!lire_entier(ch[6], &stock) || stock < 0) {
            erreur(chemin, no, "ligne mal formee : stock invalide (entier >= 0 attendu)");
            goto echec;
        }
        Position prelevement;
        carte_trouver_prelevement(&e->carte, pos, &prelevement);
        Produit *p = produit_creer(ch[0], ch[1], poids, cat, pos, prelevement, stock);
        if (!p || !liste_ajouter_queue(&e->produits, p)) {
            produit_liberer(p);
            erreur(chemin, no, "memoire insuffisante");
            goto echec;
        }
    }
    fclose(f);
    return 1;
echec:
    fclose(f);
    return 0;
}

/* ------------------------------------------------------------------ */
/* robots.csv : id;type;x;y;batterie                                    */
/* ------------------------------------------------------------------ */

static int charger_robots(Entrepot *e, const char *chemin)
{
    char tampon[TAILLE_LIGNE];
    char message[256];
    char *ch[6];
    FILE *f = fopen(chemin, "r");
    if (!f) {
        erreur(chemin, 0, "impossible d'ouvrir le fichier");
        return 0;
    }
    if (!lire_entete(f, chemin, 5, "id", "id;type;x;y;batterie")) {
        fclose(f);
        return 0;
    }
    int no = 1, r;
    while ((r = lire_ligne(f, tampon, sizeof tampon)) != 0) {
        no++;
        if (r < 0) { erreur(chemin, no, "ligne mal formee : ligne trop longue"); goto echec; }
        if (est_vide(tampon)) continue;
        int n = decouper(tampon, ';', ch, 6);
        if (n != 5) {
            snprintf(message, sizeof message, "ligne mal formee : 5 champs attendus, %d trouves", n);
            erreur(chemin, no, message);
            goto echec;
        }
        if (!*ch[0] || strlen(ch[0]) >= sizeof(((Robot *)0)->id)) {
            erreur(chemin, no, "ligne mal formee : identifiant vide ou trop long");
            goto echec;
        }
        if (entrepot_robot(e, ch[0])) {
            snprintf(message, sizeof message, "robot %s en double", ch[0]);
            erreur(chemin, no, message);
            goto echec;
        }
        TYPE_ROBOT type;
        if (!robot_type_depuis_texte(ch[1], &type)) {
            snprintf(message, sizeof message, "ligne mal formee : type '%s' inconnu (LEGER, STANDARD, LOURD)",
                     ch[1]);
            erreur(chemin, no, message);
            goto echec;
        }
        Position pos;
        if (!lire_entier(ch[2], &pos.x) || !lire_entier(ch[3], &pos.y)) {
            erreur(chemin, no, "ligne mal formee : coordonnees entieres attendues");
            goto echec;
        }
        if (!carte_dans(&e->carte, pos)) {
            snprintf(message, sizeof message, "position (%d,%d) hors carte", pos.x, pos.y);
            erreur(chemin, no, message);
            goto echec;
        }
        TYPE_CASE t = carte_type(&e->carte, pos);
        if (!case_est_fleche(t)) {
            snprintf(message, sizeof message, "robot sur %s en (%d,%d) : une case de circulation est attendue",
                     t == MUR ? "un mur" : t == ETAGERE ? "une etagere" : "une station", pos.x, pos.y);
            erreur(chemin, no, message);
            goto echec;
        }
        for (Maillon *m = e->robots.tete; m; m = m->suivant) {
            Robot *autre = m->donnee;
            if (position_egale(autre->pos, pos)) {
                snprintf(message, sizeof message, "case (%d,%d) deja occupee par %s", pos.x, pos.y, autre->id);
                erreur(chemin, no, message);
                goto echec;
            }
        }
        double batterie;
        if (!lire_reel(ch[4], &batterie) || batterie < 0 || batterie > 100) {
            erreur(chemin, no, "ligne mal formee : batterie invalide (0 a 100 attendu)");
            goto echec;
        }
        Robot *rb = robot_creer(ch[0], type, pos, batterie, carte_nb_cases(&e->carte));
        if (!rb || !liste_ajouter_queue(&e->robots, rb)) {
            robot_liberer(rb);
            erreur(chemin, no, "memoire insuffisante");
            goto echec;
        }
    }
    fclose(f);
    if (liste_est_vide(&e->robots)) {
        erreur(chemin, no, "aucun robot");
        return 0;
    }
    return 1;
echec:
    fclose(f);
    return 0;
}

/* ------------------------------------------------------------------ */
/* commandes.csv : id;tick_arrivee;priorite;echeance;lignes             */
/* lignes = REFxQTE|REFxQTE...                                         */
/* ------------------------------------------------------------------ */

static int lire_lignes_commande(Entrepot *e, Commande *c, char *texte, const char *chemin, int no)
{
    char message[256];
    if (est_vide(texte)) {
        erreur(chemin, no, "ligne mal formee : la commande ne contient aucun produit");
        return 0;
    }
    char *p = texte;
    while (p) {
        char *barre = strchr(p, '|');
        if (barre) *barre = '\0';
        char *element = rogner(p);
        char *x = strrchr(element, 'x');
        int quantite;
        if (!x || x == element || !lire_entier(rogner(x + 1), &quantite) || quantite <= 0) {
            snprintf(message, sizeof message,
                     "ligne mal formee : '%s' ne respecte pas le format REFERENCExQUANTITE", element);
            erreur(chemin, no, message);
            return 0;
        }
        *x = '\0';
        char *reference = rogner(element);
        Produit *produit = produit_chercher(&e->produits, reference);
        if (!produit) {
            snprintf(message, sizeof message, "reference inconnue : %s", reference);
            erreur(chemin, no, message);
            return 0;
        }
        if (!commande_ajouter_ligne(c, produit, quantite)) {
            erreur(chemin, no, "memoire insuffisante");
            return 0;
        }
        p = barre ? barre + 1 : NULL;
    }
    return 1;
}

static int charger_commandes(Entrepot *e, const char *chemin)
{
    char tampon[TAILLE_LIGNE];
    char message[256];
    char *ch[6];
    FILE *f = fopen(chemin, "r");
    if (!f) {
        erreur(chemin, 0, "impossible d'ouvrir le fichier");
        return 0;
    }
    if (!lire_entete(f, chemin, 5, "id", "id;tick_arrivee;priorite;echeance;lignes")) {
        fclose(f);
        return 0;
    }
    int no = 1, r;
    while ((r = lire_ligne(f, tampon, sizeof tampon)) != 0) {
        no++;
        if (r < 0) { erreur(chemin, no, "ligne mal formee : ligne trop longue"); goto echec; }
        if (est_vide(tampon)) continue;
        int n = decouper(tampon, ';', ch, 6);
        if (n != 5) {
            snprintf(message, sizeof message, "ligne mal formee : 5 champs attendus, %d trouves", n);
            erreur(chemin, no, message);
            goto echec;
        }
        if (!*ch[0] || strlen(ch[0]) >= sizeof(((Commande *)0)->id)) {
            erreur(chemin, no, "ligne mal formee : identifiant vide ou trop long");
            goto echec;
        }
        if (commande_chercher(e, ch[0])) {
            snprintf(message, sizeof message, "commande %s en double", ch[0]);
            erreur(chemin, no, message);
            goto echec;
        }
        int tick, echeance;
        if (!lire_entier(ch[1], &tick) || tick < 0) {
            erreur(chemin, no, "ligne mal formee : tick d'arrivee invalide (entier >= 0 attendu)");
            goto echec;
        }
        PRIORITE priorite;
        if (strcmp(ch[2], "STANDARD") == 0) priorite = PRIORITE_STANDARD;
        else if (strcmp(ch[2], "EXPRESS") == 0) priorite = EXPRESS;
        else {
            snprintf(message, sizeof message, "ligne mal formee : priorite '%s' inconnue (STANDARD, EXPRESS)",
                     ch[2]);
            erreur(chemin, no, message);
            goto echec;
        }
        if (!lire_entier(ch[3], &echeance) || echeance < 0) {
            erreur(chemin, no, "ligne mal formee : echeance invalide (entier >= 0 attendu)");
            goto echec;
        }
        Commande *c = commande_creer(ch[0], tick, priorite, echeance);
        if (!c) { erreur(chemin, no, "memoire insuffisante"); goto echec; }
        if (!lire_lignes_commande(e, c, ch[4], chemin, no)) {
            commande_liberer(c);
            goto echec;
        }
        if (!liste_inserer_triee(&e->commandes_a_venir, c, comparer_tick_arrivee)) {
            commande_liberer(c);
            erreur(chemin, no, "memoire insuffisante");
            goto echec;
        }
        e->nb_commandes++;
    }
    fclose(f);
    return 1;
echec:
    fclose(f);
    return 0;
}

int scenario_charger(Entrepot *e, const char *dossier)
{
    char chemin[TAILLE_CHEMIN];
    construire_chemin(chemin, dossier, "carte.txt");
    if (!charger_carte(e, chemin)) return 0;
    construire_chemin(chemin, dossier, "produits.csv");
    if (!charger_produits(e, chemin)) return 0;
    construire_chemin(chemin, dossier, "robots.csv");
    if (!charger_robots(e, chemin)) return 0;
    construire_chemin(chemin, dossier, "commandes.csv");
    if (!charger_commandes(e, chemin)) return 0;
    return 1;
}

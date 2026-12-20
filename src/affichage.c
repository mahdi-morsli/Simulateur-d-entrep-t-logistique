/* Affichage "tableau de bord" dans le terminal (sequences ANSI, 256 couleurs).
 *
 *  +-------------------------------------------------------------------+
 *  | EN-TETE : nom, scenario, tick, etat (lecture / pause / historique) |
 *  | INDICATEURS : progression des commandes, score, verificateur...    |
 *  +----------------------------------+--------------------------------+
 *  | CARTE (couleurs par type de case | FLOTTE (un robot par ligne)    |
 *  |  et par etat de robot) + legende | STATIONS (presence + file)     |
 *  |                                  | JOURNAL (derniers evenements)  |
 *  +----------------------------------+--------------------------------+
 *  | INFO (resultat de r ID / o ID)  et  TOUCHES disponibles            |
 *  +-------------------------------------------------------------------+
 *
 * Tout l'ecran est d'abord construit en memoire (type Bloc), puis ecrit en une
 * seule fois : l'image ne scintille pas pendant la lecture continue.
 * Si le terminal est trop etroit, les panneaux passent sous la carte et les
 * cases de la carte font 1 caractere au lieu de 2. */
#include "affichage.h"
#include "entrepot.h"
#include "robot.h"
#include "produit.h"
#include "commande.h"
#include "station.h"
#include "statistiques.h"
#include "simulation.h"
#include "clavier.h"
#include "config.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Couleurs (palette 256 couleurs : 16 = noir, 231/255 = blanc)        */
/* ------------------------------------------------------------------ */
#define RESET        "\033[0m"
#define GRAS         "\033[1m"
#define TEXTE(n)     "\033[38;5;" #n "m"
#define FOND(n)      "\033[48;5;" #n "m"
#define ACCUEIL      "\033[H"
#define EFFACER      "\033[2J\033[H"
#define FIN_LIGNE    "\033[K"
#define FIN_ECRAN    "\033[J"

#define C_ORANGE     TEXTE(208)
#define C_GRIS       TEXTE(244)
#define C_SOMBRE     TEXTE(240)
#define C_BLANC      TEXTE(255)
#define C_VERT       TEXTE(41)
#define C_JAUNE      TEXTE(220)
#define C_ROUGE      TEXTE(196)
#define C_CYAN       TEXTE(45)
#define C_CADRE      TEXTE(240)

#define PANNEAU_COMPLET   70   /* largeur des panneaux de droite (cadre compris) */
#define PANNEAU_COMPACT   61   /* sans la colonne TYPE, pour les terminaux etroits */
#define MAX_ROBOTS_LISTE  24
#define LARGEUR_LEGENDE   32   /* largeur minimale de la colonne de la carte (legende) */   /* au-dela : "+ N autres robots" */

/* ------------------------------------------------------------------ */
/* Caracteres : Unicode (cadres arrondis, fleches) ou ASCII de secours  */
/* ------------------------------------------------------------------ */
#if AFFICHAGE_UNICODE
static const char *const G_H = "─", *const G_V = "│", *const G_HG = "╭", *const G_HD = "╮", *const G_BG = "╰", *const G_BD = "╯";
static const char *const G_PLEIN = "█", *const G_VIDE = "░", *const G_ETAGERE = "▒", *const G_POINT = "●", *const G_COLIS = "•";
static const char *const G_HAUT = "↑", *const G_BAS = "↓", *const G_GAUCHE = "←", *const G_DROITE = "→";
static const char *const G_OK = "✔", *const G_KO = "✖", *const G_PLACE_PRISE = "■", *const G_PLACE_LIBRE = "□";
#else
static const char *const G_H = "-", *const G_V = "|", *const G_HG = "+", *const G_HD = "+", *const G_BG = "+", *const G_BD = "+";
static const char *const G_PLEIN = "#", *const G_VIDE = ".", *const G_ETAGERE = "S", *const G_POINT = "o", *const G_COLIS = "*";
static const char *const G_HAUT = "^", *const G_BAS = "v", *const G_GAUCHE = "<", *const G_DROITE = ">";
static const char *const G_OK = "OK", *const G_KO = "!!", *const G_PLACE_PRISE = "#", *const G_PLACE_LIBRE = ".";
#endif

/* ------------------------------------------------------------------ */
/* Bloc : tableau dynamique de lignes de texte (avec codes couleur)     */
/* ------------------------------------------------------------------ */
typedef struct {
    char **lignes;
    int nb;
    int capacite;
} Bloc;

static void bloc_init(Bloc *b) { b->lignes = NULL; b->nb = 0; b->capacite = 0; }

static void bloc_liberer(Bloc *b)
{
    for (int i = 0; i < b->nb; i++) free(b->lignes[i]);
    free(b->lignes);
    bloc_init(b);
}

/* Ajoute une ligne formatee comme printf. */
static void bloc_ajouter(Bloc *b, const char *format, ...)
{
    char tmp[4096];
    va_list args;
    va_start(args, format);
    vsnprintf(tmp, sizeof tmp, format, args);
    va_end(args);
    if (b->nb == b->capacite) {
        int cap = b->capacite ? b->capacite * 2 : 32;
        char **nouv = realloc(b->lignes, (size_t)cap * sizeof *nouv);
        if (!nouv) return;
        b->lignes = nouv;
        b->capacite = cap;
    }
    size_t n = strlen(tmp) + 1;
    char *copie = malloc(n);
    if (!copie) return;
    memcpy(copie, tmp, n);
    b->lignes[b->nb++] = copie;
}

/* Nombre de colonnes occupees a l'ecran : on saute les codes ANSI et on
 * compte un caractere UTF-8 (plusieurs octets) comme une seule colonne. */
static int largeur_visible(const char *s)
{
    int n = 0;
    while (*s) {
        if (*s == '\033') {
            s++;
            if (*s == '[') {
                s++;
                while (*s && !(*s >= '@' && *s <= '~')) s++;
                if (*s) s++;
            }
            continue;
        }
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
        s++;
    }
    return n;
}

/* Ecrit `n` fois le motif `m` a la fin de `dst` (taille totale `taille`). */
static void repeter(char *dst, size_t taille, const char *m, int n)
{
    size_t l = strlen(dst), lm = strlen(m);
    for (int i = 0; i < n && l + lm < taille; i++, l += lm) memcpy(dst + l, m, lm + 1);
}

/* ---- Cadres : ╭─ TITRE ──────╮ / │ contenu │ / ╰──────────╯ ---- */
static void cadre_haut(Bloc *b, int largeur, const char *titre)
{
    char ligne[1024] = "";
    snprintf(ligne, sizeof ligne, C_CADRE "%s%s " RESET GRAS C_ORANGE "%s" RESET C_CADRE " ", G_HG, G_H, titre);
    repeter(ligne, sizeof ligne, G_H, largeur - 5 - largeur_visible(titre));
    repeter(ligne, sizeof ligne, G_HD, 1);
    bloc_ajouter(b, "%s" RESET, ligne);
}

static void cadre_bas(Bloc *b, int largeur)
{
    char ligne[1024] = C_CADRE;
    repeter(ligne, sizeof ligne, G_BG, 1);
    repeter(ligne, sizeof ligne, G_H, largeur - 2);
    repeter(ligne, sizeof ligne, G_BD, 1);
    bloc_ajouter(b, "%s" RESET, ligne);
}

/* Ligne encadree : le contenu est complete par des espaces jusqu'au bord. */
static void cadre_ligne(Bloc *b, int largeur, const char *format, ...)
{
    char contenu[2048];
    va_list args;
    va_start(args, format);
    vsnprintf(contenu, sizeof contenu, format, args);
    va_end(args);
    int vide = largeur - 4 - largeur_visible(contenu);
    bloc_ajouter(b, C_CADRE "%s" RESET " %s" RESET "%*s " C_CADRE "%s" RESET, G_V, contenu, vide > 0 ? vide : 0, "",
                 G_V);
}

/* Barre de progression : `pleines` cases sur `total`, dans la couleur donnee. */
static void barre(char *dst, size_t taille, double ratio, int total, const char *couleur)
{
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    int pleines = (int)(ratio * total + 0.5);
    snprintf(dst, taille, "%s", couleur);
    repeter(dst, taille, G_PLEIN, pleines);
    size_t l = strlen(dst);
    snprintf(dst + l, taille - l, C_SOMBRE);
    repeter(dst, taille, G_VIDE, total - pleines);
    l = strlen(dst);
    snprintf(dst + l, taille - l, RESET);
}

/* ------------------------------------------------------------------ */
/* Couleurs des robots selon leur etat                                 */
/* ------------------------------------------------------------------ */
static const char *fond_etat(ETAT_ROBOT e)
{
    switch (e) {
    case LIBRE: return FOND(250) TEXTE(16);
    case EN_MISSION: return FOND(41) TEXTE(16);
    case EN_ATTENTE: return FOND(220) TEXTE(16);
    case EN_CHARGE: return FOND(45) TEXTE(16);
    case EN_PANNE: return FOND(196) TEXTE(231);
    }
    return RESET;
}

static const char *texte_etat(ETAT_ROBOT e)
{
    switch (e) {
    case LIBRE: return C_BLANC;
    case EN_MISSION: return C_VERT;
    case EN_ATTENTE: return C_JAUNE;
    case EN_CHARGE: return C_CYAN;
    case EN_PANNE: return C_ROUGE;
    }
    return RESET;
}

static const char *nom_etat(ETAT_ROBOT e)
{
    switch (e) {
    case LIBRE: return "LIBRE";
    case EN_MISSION: return "MISSION";
    case EN_ATTENTE: return "ATTENTE";
    case EN_CHARGE: return "CHARGE";
    case EN_PANNE: return "PANNE";
    }
    return "?";
}

/* ------------------------------------------------------------------ */
/* Donnees d'un robot : etat courant ou etat enregistre (historique)   */
/* ------------------------------------------------------------------ */
typedef struct {
    const Robot *robot;
    Position pos;
    ETAT_ROBOT etat;
    double batterie;
    double charge;
    int colis;              /* produits dans le bac (inconnu dans l'historique : 0) */
    const char *commande;   /* commande en cours (NULL dans l'historique) */
} VueRobot;

static VueRobot vue_robot(const Robot *r, const Instantane *inst, int i)
{
    VueRobot v;
    v.robot = r;
    v.pos = inst ? inst->robots[i].pos : r->pos;
    v.etat = inst ? inst->robots[i].etat : r->etat;
    v.batterie = inst ? inst->robots[i].batterie : r->batterie;
    v.charge = inst ? inst->robots[i].charge : r->charge;
    v.colis = inst ? 0 : r->bac.taille;
    v.commande = (!inst && r->commande) ? r->commande->id : NULL;
    return v;
}

/* ------------------------------------------------------------------ */
/* Carte                                                               */
/* ------------------------------------------------------------------ */
/* Ecrit une case de la carte dans `dst` sur `lc` colonnes (1 ou 2). */
static void dessiner_case(char *dst, size_t taille, const Entrepot *e, Position p, const VueRobot *v, int lc)
{
    const Carte *c = &e->carte;
    TYPE_CASE t = c->cases[p.y][p.x];
    if (v) { /* un robot occupe la case : fond = couleur de son etat */
        snprintf(dst, taille, "%s" GRAS "%c%s" RESET, fond_etat(v->etat), robot_symbole(v->robot),
                 lc == 2 ? (v->colis > 0 ? G_COLIS : " ") : "");
        return;
    }
    const Station *s = e->grille_stations ? e->grille_stations[carte_index(c, p)] : NULL;
    switch (t) {
    case MUR: snprintf(dst, taille, FOND(234) "%*s" RESET, lc, ""); break;
    case ETAGERE:
        snprintf(dst, taille, FOND(237) TEXTE(242) "%s%s" RESET, G_ETAGERE, lc == 2 ? G_ETAGERE : "");
        break;
    case STATION_PREPARATION:
    case STATION_CHARGE: {
        const char *fond = t == STATION_PREPARATION ? FOND(208) TEXTE(16) : FOND(31) TEXTE(231);
        const char *id = s ? s->id : (t == STATION_PREPARATION ? "P" : "C");
        snprintf(dst, taille, "%s" GRAS "%-*.*s" RESET, fond, lc, lc, id);
        break;
    }
    default: {
        /* Couloirs (droite, gauche, haut) en orange sombre, allees (bas) en gris. */
        const char *f = t == VERS_HAUT ? G_HAUT : t == VERS_BAS ? G_BAS : t == VERS_GAUCHE ? G_GAUCHE : G_DROITE;
        snprintf(dst, taille, FOND(233) "%s%s%s" RESET, t == VERS_BAS ? TEXTE(239) : TEXTE(130), f,
                 lc == 2 ? " " : "");
        break;
    }
    }
}

static void construire_carte(Bloc *b, const Entrepot *e, const VueRobot *vues, int lc)
{
    const Carte *c = &e->carte;
    int nc = carte_nb_cases(c);
    int *occupe = malloc((size_t)nc * sizeof *occupe);
    if (!occupe) return;
    for (int k = 0; k < nc; k++) occupe[k] = -1;
    for (int i = 0; i < e->nb_robots; i++) occupe[carte_index(c, vues[i].pos)] = i;

    int largeur = c->largeur * lc + 4;
    char titre[64];
    snprintf(titre, sizeof titre, "CARTE %d x %d", c->largeur, c->hauteur);
    cadre_haut(b, largeur, titre);
    for (int y = 0; y < c->hauteur; y++) {
        char ligne[8192] = "";
        size_t l = 0;
        for (int x = 0; x < c->largeur && l < sizeof ligne - 64; x++) {
            Position p = { x, y };
            int k = occupe[carte_index(c, p)];
            dessiner_case(ligne + l, sizeof ligne - l, e, p, k >= 0 ? &vues[k] : NULL, lc);
            l = strlen(ligne);
        }
        cadre_ligne(b, largeur, "%s", ligne);
    }
    cadre_bas(b, largeur);

    /* Legende (sur deux lignes si la carte est etroite). */
    char l1[512], l2[512];
    snprintf(l1, sizeof l1, " %s %c " RESET " libre  %s %c " RESET " mission  %s %c " RESET " attente  ", fond_etat(LIBRE),
             '0', fond_etat(EN_MISSION), '0', fond_etat(EN_ATTENTE), '0');
    snprintf(l2, sizeof l2, "%s %c " RESET " charge  %s %c " RESET " panne  " C_GRIS "%s colis" RESET,
             fond_etat(EN_CHARGE), '0', fond_etat(EN_PANNE), '0', G_COLIS);
    if (largeur_visible(l1) + largeur_visible(l2) <= largeur) bloc_ajouter(b, "%s%s", l1, l2);
    else {
        bloc_ajouter(b, "%s", l1);
        bloc_ajouter(b, " %s", l2);
    }
    free(occupe);
}

/* ------------------------------------------------------------------ */
/* Panneaux de droite : flotte, stations, journal                      */
/* ------------------------------------------------------------------ */
static void construire_flotte(Bloc *b, const VueRobot *vues, int n, int lp)
{
    int compact = lp < PANNEAU_COMPLET; /* compact : on retire la colonne TYPE */
    char titre[64];
    snprintf(titre, sizeof titre, "FLOTTE %s %d robots", G_POINT, n);
    cadre_haut(b, lp, titre);
    cadre_ligne(b, lp, C_GRIS "%-1s %-4s %-*s%s%-7s %-7s %-13s %-9s %s" RESET, "", "ID", compact ? 0 : 8,
                compact ? "" : "TYPE", compact ? "" : " ", "ETAT", "POS", "BATTERIE", "CHARGE kg", "CMD");
    for (int i = 0; i < n && i < MAX_ROBOTS_LISTE; i++) {
        const VueRobot *v = &vues[i];
        const Robot *r = v->robot;
        const char *cb = v->batterie > 50 ? C_VERT : v->batterie > 20 ? C_JAUNE : C_ROUGE;
        char bar[256];
        barre(bar, sizeof bar, v->batterie / 100.0, 8, cb);
        cadre_ligne(b, lp, "%s" GRAS "%c" RESET " %-4.4s %-*s%s%s%-7s" RESET " (%2d,%2d) %s %s%3.0f%%" RESET " %5.1f/%-3.0f %s%-5.5s" RESET,
                    fond_etat(v->etat), robot_symbole(r), r->id, compact ? 0 : 8, compact ? "" : robot_type_nom(r->type),
                    compact ? "" : " ", texte_etat(v->etat),
                    nom_etat(v->etat), v->pos.x, v->pos.y, bar, cb, v->batterie, v->charge, robot_charge_max(r->type),
                    v->commande ? C_BLANC : C_SOMBRE, v->commande ? v->commande : "-");
    }
    if (n > MAX_ROBOTS_LISTE)
        cadre_ligne(b, lp, C_GRIS "+ %d autres robots (r ID pour le detail)" RESET, n - MAX_ROBOTS_LISTE);
    cadre_bas(b, lp);
}

static void construire_stations(Bloc *b, const Entrepot *e, int lp)
{
    cadre_haut(b, lp, "STATIONS");
    for (const Maillon *m = e->stations.tete; m; m = m->suivant) {
        const Station *s = m->donnee;
        int prepa = s->type == STATION_PREPARATION;
        char places[128] = "";
        int nf = file_taille(&s->file);
        for (int k = 0; k < CAPACITE_FILE_STATION; k++) {
            size_t l = strlen(places);
            snprintf(places + l, sizeof places - l, "%s%s" RESET, k < nf ? C_JAUNE : C_SOMBRE,
                     k < nf ? G_PLACE_PRISE : G_PLACE_LIBRE);
        }
        char file_ids[64] = "";
        for (const ElementFile *f = s->file.tete; f; f = f->suivant) {
            size_t l = strlen(file_ids);
            snprintf(file_ids + l, sizeof file_ids - l, " %s", ((const Robot *)f->donnee)->id);
        }
        char extra[48] = "";
        if (prepa) snprintf(extra, sizeof extra, "%d cmd", s->commandes_actives);
        /* [P1] preparation  R03     file ■■□  R05 R07       2 cmd */
        cadre_ligne(b, lp, "%s" GRAS " %-3s" RESET " %-11s %s%-6s" RESET " file %s" C_GRIS "%-16s" RESET " %s",
                    prepa ? FOND(208) TEXTE(16) : FOND(31) TEXTE(231), s->id, prepa ? "preparation" : "charge",
                    s->present ? C_BLANC : C_SOMBRE, s->present ? s->present->id : "libre", places, file_ids, extra);
    }
    cadre_bas(b, lp);
}

static void construire_journal(Bloc *b, const Entrepot *e, int lp)
{
    cadre_haut(b, lp, "JOURNAL");
    if (e->journal.nb == 0) cadre_ligne(b, lp, C_SOMBRE "aucun evenement" RESET);
    for (int i = 0; i < e->journal.nb; i++) {
        const char *msg = journal_message(&e->journal, i);
        /* "[tick] texte" : le tick en orange, le texte tronque a la largeur. */
        const char *fin = msg[0] == '[' ? strchr(msg, ']') : NULL;
        int max = lp - 6;
        if (fin) {
            int lt = (int)(fin - msg) + 1;
            int reste = max - lt - 1;
            cadre_ligne(b, lp, C_ORANGE "%.*s" RESET " %.*s", lt, msg, reste > 0 ? reste : 0, fin + 1 + (fin[1] == ' '));
        } else {
            cadre_ligne(b, lp, "%.*s", max, msg);
        }
    }
    cadre_bas(b, lp);
}

/* ------------------------------------------------------------------ */
/* En-tete et indicateurs                                              */
/* ------------------------------------------------------------------ */
static void construire_entete(Bloc *b, const Entrepot *e, const Instantane *inst, int en_pause, int delai_ms,
                              int largeur)
{
    char badge[128];
    if (inst) snprintf(badge, sizeof badge, FOND(171) TEXTE(16) GRAS " HISTORIQUE " RESET);
    else if (simulation_terminee(e)) snprintf(badge, sizeof badge, FOND(208) TEXTE(16) GRAS " TERMINEE " RESET);
    else if (en_pause) snprintf(badge, sizeof badge, FOND(220) TEXTE(16) GRAS " PAUSE " RESET);
    else snprintf(badge, sizeof badge, FOND(41) TEXTE(16) GRAS " LECTURE " RESET);

    char gauche[512], droite[512];
    snprintf(gauche, sizeof gauche, FOND(208) TEXTE(16) GRAS " SMART WAREHOUSE " RESET "  " C_GRIS "%s" RESET,
             DOSSIER_SCENARIO);
    if (inst)
        snprintf(droite, sizeof droite, C_GRIS "tick " RESET GRAS C_BLANC "%d" RESET C_GRIS " / %d  " RESET "%s",
                 inst->tick, e->tick, badge);
    else
        snprintf(droite, sizeof droite, C_GRIS "tick " RESET GRAS C_BLANC "%d" RESET C_GRIS "  %d ms/tick  " RESET "%s",
                 e->tick, delai_ms, badge);
    int vide = largeur - largeur_visible(gauche) - largeur_visible(droite);
    bloc_ajouter(b, "%s%*s%s", gauche, vide > 1 ? vide : 1, "", droite);

    /* Progression des commandes */
    long term = e->stats.terminees, retard = e->stats.en_retard, refus = e->stats.refusees;
    int total = e->nb_commandes > 0 ? e->nb_commandes : 1;
    char bar[512];
    barre(bar, sizeof bar, (double)(term + refus) / total, 24, C_ORANGE);
    int attente = liste_taille(&e->commandes_express) + file_taille(&e->commandes_standard);
    bloc_ajouter(b, C_GRIS "COMMANDES " RESET "%s " GRAS C_BLANC "%ld" RESET C_GRIS "/%d" RESET
                    "   " C_VERT "%ld a l'heure" RESET "  " C_JAUNE "%ld en retard" RESET "  %s%ld refusees" RESET,
                 bar, term, e->nb_commandes, term - retard, retard, refus ? C_ROUGE : C_GRIS, refus);
    bloc_ajouter(b, C_GRIS "FLUX      " RESET "en preparation " C_BLANC "%d" RESET "   en attente " C_BLANC "%d" RESET
                    C_GRIS " (express %d)" RESET "   a venir " C_BLANC "%d" RESET,
                 liste_taille(&e->commandes_en_preparation), attente, liste_taille(&e->commandes_express),
                 liste_taille(&e->commandes_a_venir));
    long err = e->verificateur.erreurs;
    char verif[128];
    if (err == 0) snprintf(verif, sizeof verif, C_VERT "%s verificateur : 0 erreur" RESET, G_OK);
    else snprintf(verif, sizeof verif, C_ROUGE GRAS "%s verificateur : %ld erreur(s)" RESET, G_KO, err);
    bloc_ajouter(b, C_GRIS "SCORE     " RESET GRAS C_ORANGE "%ld" RESET "     %s     " C_GRIS "pannes " RESET "%s%ld" RESET
                    "     " C_GRIS "distance " RESET C_BLANC "%ld cases" RESET,
                 statistiques_score(e), verif, e->stats.pannes ? C_ROUGE : C_BLANC, e->stats.pannes,
                 statistiques_distance_totale(e));
}

/* Zone INFO (resultat des commandes r / o) : chaque ligne du message,
 * coupee a la largeur de l'ecran. */
static void construire_info(Bloc *b, const char *message, int largeur)
{
    if (!message || !*message) return;
    int max = largeur - 4;
    cadre_haut(b, largeur, "INFO");
    const char *p = message;
    while (*p) {
        const char *nl = strchr(p, '\n');
        int l = nl ? (int)(nl - p) : (int)strlen(p);
        do {
            int morceau = l > max ? max : l;
            cadre_ligne(b, largeur, "%.*s", morceau, p);
            p += morceau;
            l -= morceau;
        } while (l > 0);
        p = nl ? nl + 1 : p + l;
    }
    cadre_bas(b, largeur);
}

static void construire_touches(Bloc *b, int en_pause, int historique, int largeur)
{
#define TOUCHE(k) FOND(238) C_BLANC GRAS " " k " " RESET
    static const char *pause[] = { TOUCHE("Entree") " pas", TOUCHE("c") " lecture", TOUCHE("a N") " avancer",
                                   TOUCHE("v MS") " vitesse", TOUCHE("r ID") " robot", TOUCHE("o ID") " commande",
                                   TOUCHE("b") TOUCHE("f") " historique", TOUCHE("q") " quitter" };
    static const char *lecture[] = { TOUCHE("p") " pause", TOUCHE("+") " plus vite", TOUCHE("-") " moins vite",
                                     TOUCHE("q") " quitter" };
#undef TOUCHE
    const char **items = en_pause ? pause : lecture;
    int nb = en_pause ? (int)(sizeof pause / sizeof *pause) : (int)(sizeof lecture / sizeof *lecture);
    /* On remplit une ligne tant que la largeur le permet, puis on passe a la suivante. */
    char ligne[2048] = "";
    for (int i = 0; i < nb; i++) {
        if (ligne[0] && largeur_visible(ligne) + 2 + largeur_visible(items[i]) > largeur) {
            bloc_ajouter(b, "%s", ligne);
            ligne[0] = '\0';
        }
        size_t l = strlen(ligne);
        snprintf(ligne + l, sizeof ligne - l, "%s%s", ligne[0] ? "  " : "", items[i]);
    }
    if (historique) {
        size_t l = strlen(ligne);
        snprintf(ligne + l, sizeof ligne - l, C_GRIS "  (historique : c pour reprendre)" RESET);
    }
    if (ligne[0]) bloc_ajouter(b, "%s", ligne);
}

/* ------------------------------------------------------------------ */
/* Assemblage de l'ecran                                               */
/* ------------------------------------------------------------------ */
static int largeur_terminal(void)
{
    if (LARGEUR_TERMINAL > 0) return LARGEUR_TERMINAL;
    int l = clavier_largeur_terminal();
    if (l <= 0) {
        const char *env = getenv("COLUMNS");
        l = env ? atoi(env) : 0;
    }
    return l > 40 ? l : 120;
}

/* Ajoute une ligne a l'ecran final, avec effacement de la fin de ligne. */
static void ecrire_ligne(Bloc *ecran, const char *gauche, int largeur_gauche, const char *droite)
{
    if (!droite) {
        bloc_ajouter(ecran, "%s" FIN_LIGNE, gauche ? gauche : "");
        return;
    }
    int vide = largeur_gauche - (gauche ? largeur_visible(gauche) : 0);
    bloc_ajouter(ecran, "%s%*s  %s" FIN_LIGNE, gauche ? gauche : "", vide > 0 ? vide : 0, "", droite);
}

void affichage_rendu(const Entrepot *e, const Instantane *inst, int en_pause, int delai_ms, const char *message)
{
    int n = e->nb_robots;
    VueRobot *vues = malloc((size_t)(n > 0 ? n : 1) * sizeof *vues);
    if (!vues) return;
    int i = 0;
    for (const Maillon *m = e->robots.tete; m && i < n; m = m->suivant, i++) vues[i] = vue_robot(m->donnee, inst, i);

    /* Choix de la mise en page selon la largeur du terminal. */
    int lt = largeur_terminal();
    int w = e->carte.largeur;
    int g2 = w * 2 + 4 > LARGEUR_LEGENDE ? w * 2 + 4 : LARGEUR_LEGENDE; /* colonne de gauche, cases de 2 */
    int g1 = w + 4 > LARGEUR_LEGENDE ? w + 4 : LARGEUR_LEGENDE;         /* colonne de gauche, cases de 1 */
    /* On essaie, dans l'ordre : cases de 2 puis de 1, panneau complet puis compact,
     * carte et panneaux cote a cote ; sinon les panneaux passent sous la carte. */
    int lc = 1, lp = PANNEAU_COMPLET, cote_a_cote = 0;
    const int essais[4][2] = { { 2, PANNEAU_COMPLET }, { 1, PANNEAU_COMPLET }, { 2, PANNEAU_COMPACT }, { 1, PANNEAU_COMPACT } };
    for (int k = 0; k < 4 && !cote_a_cote; k++) {
        int g = essais[k][0] == 2 ? g2 : g1;
        if (g + 2 + essais[k][1] <= lt) {
            lc = essais[k][0];
            lp = essais[k][1];
            cote_a_cote = 1;
        }
    }
    if (!cote_a_cote) {
        lc = (w * 2 + 4 <= lt) ? 2 : 1;
        lp = lt >= PANNEAU_COMPLET ? PANNEAU_COMPLET : PANNEAU_COMPACT;
    }
    int largeur_carte = lc == 2 ? g2 : g1;
    int largeur = cote_a_cote ? largeur_carte + 2 + lp : (largeur_carte > lp ? largeur_carte : lp);
    if (largeur < 100 && lt >= 100) largeur = 100;
    if (largeur > lt) largeur = lt;

    Bloc carte, panneau, haut, bas, ecran;
    bloc_init(&carte); bloc_init(&panneau); bloc_init(&haut); bloc_init(&bas); bloc_init(&ecran);
    construire_entete(&haut, e, inst, en_pause, delai_ms, largeur);
    construire_carte(&carte, e, vues, lc);
    construire_flotte(&panneau, vues, n, lp);
    construire_stations(&panneau, e, lp);
    construire_journal(&panneau, e, lp);
    construire_info(&bas, message, largeur);
    construire_touches(&bas, en_pause, inst != NULL, largeur);

    for (i = 0; i < haut.nb; i++) ecrire_ligne(&ecran, haut.lignes[i], 0, NULL);
    ecrire_ligne(&ecran, "", 0, NULL);
    if (cote_a_cote) {
        for (i = 0; i < carte.nb; i++)
            if (largeur_visible(carte.lignes[i]) > largeur_carte) largeur_carte = largeur_visible(carte.lignes[i]);
        int lignes = carte.nb > panneau.nb ? carte.nb : panneau.nb;
        for (i = 0; i < lignes; i++)
            ecrire_ligne(&ecran, i < carte.nb ? carte.lignes[i] : "", largeur_carte, i < panneau.nb ? panneau.lignes[i] : "");
    } else {
        for (i = 0; i < carte.nb; i++) ecrire_ligne(&ecran, carte.lignes[i], 0, NULL);
        for (i = 0; i < panneau.nb; i++) ecrire_ligne(&ecran, panneau.lignes[i], 0, NULL);
    }
    for (i = 0; i < bas.nb; i++) ecrire_ligne(&ecran, bas.lignes[i], 0, NULL);

    /* Ecriture en une seule fois : retour en haut, lignes, effacement du reste. */
    fputs(ACCUEIL, stdout);
    for (i = 0; i < ecran.nb; i++) {
        fputs(ecran.lignes[i], stdout);
        fputc('\n', stdout);
    }
    fputs(FIN_ECRAN, stdout);
    fflush(stdout);

    bloc_liberer(&carte); bloc_liberer(&panneau); bloc_liberer(&haut); bloc_liberer(&bas); bloc_liberer(&ecran);
    free(vues);
}

void affichage_effacer_ecran(void) { printf(EFFACER); }

void affichage_curseur(int visible)
{
    fputs(visible ? "\033[?25h" : "\033[?25l", stdout);
    fflush(stdout);
}

/* ------------------------------------------------------------------ */
/* Details (commandes r ID et o ID) : affiches dans la zone INFO       */
/* ------------------------------------------------------------------ */
void affichage_detail_robot(const Entrepot *e, const Robot *r, char *tampon, int taille)
{
    int n = snprintf(tampon, (size_t)taille,
                     "Robot %s : %s, %s, position (%d,%d), batterie %.1f %%, charge %.1f / %.0f kg, distance %ld\n"
                     "  commande : %s | station visee : %s | dans la station : %s | doit charger : %s\n  bac (dessus -> dessous) :",
                     r->id, robot_type_nom(r->type), robot_etat_nom(r->etat), r->pos.x, r->pos.y, r->batterie, r->charge,
                     robot_charge_max(r->type), r->distance, r->commande ? r->commande->id : "-",
                     r->station_cible ? r->station_cible->id : "-", r->station_presente ? r->station_presente->id : "-",
                     r->doit_charger ? "oui" : "non");
    for (const ElementPile *p = r->bac.sommet; p && n < taille; p = p->dessous)
        n += snprintf(tampon + n, (size_t)(taille - n), " %s", ((const Produit *)p->donnee)->reference);
    if (n < taille) n += snprintf(tampon + n, (size_t)(taille - n), "\n  arrets :");
    for (const Maillon *m = r->arrets.tete; m && n < taille; m = m->suivant) {
        const Arret *a = m->donnee;
        n += snprintf(tampon + n, (size_t)(taille - n), " %sx%d@(%d,%d)", a->produit->reference, a->quantite,
                      a->case_prelevement.x, a->case_prelevement.y);
    }
    if (n < taille) n += snprintf(tampon + n, (size_t)(taille - n), "\n  trajet restant : %d cases", liste_taille(&r->trajet));
    int k = 0;
    for (const Maillon *m = r->trajet.tete; m && n < taille && k < 8; m = m->suivant, k++) {
        const Position *p = m->donnee;
        n += snprintf(tampon + n, (size_t)(taille - n), " (%d,%d)", p->x, p->y);
    }
    (void)e;
}

void affichage_detail_commande(const Commande *c, char *tampon, int taille)
{
    int n = snprintf(tampon, (size_t)taille,
                     "Commande %s : %s, %s, arrivee %d, echeance %d, station %s, lancee %d, fin %d, robots actifs %d\n  lignes :",
                     c->id, commande_priorite_nom(c->priorite), commande_etat_nom(c->etat), c->tick_arrivee, c->echeance,
                     c->station ? c->station->id : "-", c->tick_lancement, c->tick_fin, c->robots_actifs);
    for (const Maillon *m = c->lignes.tete; m && n < taille; m = m->suivant) {
        const LigneCommande *l = m->donnee;
        n += snprintf(tampon + n, (size_t)(taille - n), "\n    %s (%s, %.1f kg) demande %d / confie %d / depose %d",
                      l->produit->reference, produit_categorie_nom(l->produit->categorie), l->produit->poids,
                      l->quantite, l->affectee, l->deposee);
    }
}

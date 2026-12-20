#include "carte.h"
#include <stdio.h>
#include <stdlib.h>

int carte_allouer(Carte *c, int largeur, int hauteur)
{
    c->largeur = largeur;
    c->hauteur = hauteur;
    c->cases = malloc((size_t)hauteur * sizeof *c->cases);
    if (!c->cases) return 0;
    for (int y = 0; y < hauteur; y++) {
        c->cases[y] = malloc((size_t)largeur * sizeof **c->cases);
        if (!c->cases[y]) {
            for (int k = 0; k < y; k++) free(c->cases[k]);
            free(c->cases);
            c->cases = NULL;
            return 0;
        }
        for (int x = 0; x < largeur; x++) c->cases[y][x] = MUR;
    }
    return 1;
}

void carte_liberer(Carte *c)
{
    if (c->cases) {
        for (int y = 0; y < c->hauteur; y++) free(c->cases[y]);
        free(c->cases);
    }
    c->cases = NULL;
    c->largeur = 0;
    c->hauteur = 0;
}

int carte_dans(const Carte *c, Position p)
{
    return p.x >= 0 && p.y >= 0 && p.x < c->largeur && p.y < c->hauteur;
}

TYPE_CASE carte_type(const Carte *c, Position p)
{
    if (!carte_dans(c, p)) return MUR;
    return c->cases[p.y][p.x];
}

int carte_index(const Carte *c, Position p) { return p.y * c->largeur + p.x; }

int carte_nb_cases(const Carte *c) { return c->largeur * c->hauteur; }

int case_est_fleche(TYPE_CASE t)
{
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

int case_est_station(TYPE_CASE t) { return t == STATION_PREPARATION || t == STATION_CHARGE; }

int carte_symbole_vers_type(char s, TYPE_CASE *t)
{
    switch (s) {
    case '#': *t = MUR; return 1;
    case 'S': *t = ETAGERE; return 1;
    case '^': *t = VERS_HAUT; return 1;
    case 'v': *t = VERS_BAS; return 1;
    case '<': *t = VERS_GAUCHE; return 1;
    case '>': *t = VERS_DROITE; return 1;
    case 'P': *t = STATION_PREPARATION; return 1;
    case 'C': *t = STATION_CHARGE; return 1;
    default: return 0;
    }
}

char carte_type_vers_symbole(TYPE_CASE t)
{
    switch (t) {
    case MUR: return '#';
    case ETAGERE: return 'S';
    case VERS_HAUT: return '^';
    case VERS_BAS: return 'v';
    case VERS_GAUCHE: return '<';
    case VERS_DROITE: return '>';
    case STATION_PREPARATION: return 'P';
    case STATION_CHARGE: return 'C';
    }
    return '?';
}

Position carte_suivant_fleche(const Carte *c, Position p)
{
    Position s = p;
    switch (carte_type(c, p)) {
    case VERS_HAUT: s.y--; break;
    case VERS_BAS: s.y++; break;
    case VERS_GAUCHE: s.x--; break;
    case VERS_DROITE: s.x++; break;
    default: break;
    }
    return s;
}

int carte_peut_descendre(const Carte *c, Position p)
{
    Position dessous = { p.x, 2 };
    return p.y == 1 && p.x >= 1 && p.x <= c->largeur - 2 && carte_type(c, dessous) == VERS_BAS;
}

int carte_dans_allee(const Carte *c, Position p)
{
    return carte_dans(c, p) && p.y >= 2 && p.y <= c->hauteur - 3 && carte_type(c, p) == VERS_BAS;
}

int carte_est_acces(const Carte *c, Position p)
{
    return case_est_fleche(carte_type(c, p)) && (p.x == 1 || p.y == c->hauteur - 2);
}

static const int DX[4] = { 1, 0, -1, 0 };
static const int DY[4] = { 0, -1, 0, 1 };

int carte_trouver_acces(const Carte *c, Position station, Position *acces)
{
    for (int d = 0; d < 4; d++) {
        Position v = { station.x + DX[d], station.y + DY[d] };
        if (carte_dans(c, v) && carte_est_acces(c, v)) {
            *acces = v;
            return 1;
        }
    }
    return 0;
}

int carte_trouver_prelevement(const Carte *c, Position etagere, Position *prelevement)
{
    int nb = 0;
    Position cotes[2] = { { etagere.x - 1, etagere.y }, { etagere.x + 1, etagere.y } };
    for (int i = 0; i < 2; i++) {
        if (carte_dans_allee(c, cotes[i])) {
            if (nb == 0 && prelevement) *prelevement = cotes[i];
            nb++;
        }
    }
    return nb;
}

/* Type attendu pour une case interieure (hors bord) selon l'organisation imposee. */
static int type_attendu(const Carte *c, int x, int y, TYPE_CASE *attendu)
{
    int W = c->largeur, H = c->hauteur;
    if (y == 1) { *attendu = (x == W - 2) ? VERS_BAS : VERS_DROITE; return 1; }
    if (y == H - 2) { *attendu = (x == 1) ? VERS_HAUT : VERS_GAUCHE; return 1; }
    if (x == 1) { *attendu = VERS_HAUT; return 1; }
    if (x == W - 2) { *attendu = VERS_BAS; return 1; }
    return 0; /* colonne interieure : allee ou etageres/murs */
}

int carte_valider(const Carte *c, int *ligne, char *message, size_t taille)
{
    int W = c->largeur, H = c->hauteur;
    if (W < 5 || H < 5) {
        *ligne = 1;
        snprintf(message, taille, "carte trop petite (minimum 5 x 5)");
        return 0;
    }
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            Position p = { x, y };
            TYPE_CASE t = c->cases[y][x];
            int bord = (x == 0 || y == 0 || x == W - 1 || y == H - 1);
            *ligne = y + 2; /* ligne 1 = dimensions */

            if (bord) {
                if (t != MUR && !case_est_station(t)) {
                    snprintf(message, taille,
                             "bord de carte en (%d,%d) : seuls murs et stations sont permis", x, y);
                    return 0;
                }
                Position acces;
                if (case_est_station(t) && !carte_trouver_acces(c, p, &acces)) {
                    snprintf(message, taille,
                             "station en (%d,%d) sans case d'acces sur la colonne de retour ou le couloir bas",
                             x, y);
                    return 0;
                }
                continue;
            }
            if (case_est_station(t)) {
                snprintf(message, taille, "station en (%d,%d) a l'interieur de la carte", x, y);
                return 0;
            }
            TYPE_CASE attendu;
            if (type_attendu(c, x, y, &attendu)) {
                if (t != attendu) {
                    snprintf(message, taille, "flechage incoherent en (%d,%d) : '%c' au lieu de '%c'",
                             x, y, carte_type_vers_symbole(t), carte_type_vers_symbole(attendu));
                    return 0;
                }
            } else {
                /* Colonne interieure : allee complete ou etageres et murs. */
                int allee = (c->cases[2][x] == VERS_BAS);
                if (allee && t != VERS_BAS) {
                    snprintf(message, taille,
                             "flechage incoherent en (%d,%d) : l'allee x=%d doit etre faite de 'v'", x, y, x);
                    return 0;
                }
                if (!allee && t != ETAGERE && t != MUR) {
                    snprintf(message, taille,
                             "flechage incoherent en (%d,%d) : la colonne x=%d doit contenir seulement S ou #",
                             x, y, x);
                    return 0;
                }
            }
            if (t == ETAGERE) {
                int nb = carte_trouver_prelevement(c, p, NULL);
                if (nb == 0) {
                    snprintf(message, taille, "etagere en (%d,%d) sans case de prelevement", x, y);
                    return 0;
                }
                if (nb > 1) {
                    snprintf(message, taille, "etagere en (%d,%d) touchant deux allees", x, y);
                    return 0;
                }
            }
        }
    }
    return 1;
}

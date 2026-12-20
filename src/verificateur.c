/* Verificateur independant : ce module n'utilise ni deplacement.c ni trajet.c.
 * Il refait ses propres controles a partir de la carte et des positions. */
#include "verificateur.h"
#include "entrepot.h"
#include "robot.h"
#include <stdlib.h>

static int abs_entier(int v) { return v < 0 ? -v : v; }

static int est_circulation(TYPE_CASE t)
{
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

static int est_station(TYPE_CASE t) { return t == STATION_PREPARATION || t == STATION_CHARGE; }

static TYPE_CASE type_case(const Carte *c, Position p)
{
    if (p.x < 0 || p.y < 0 || p.x >= c->largeur || p.y >= c->hauteur) return MUR;
    return c->cases[p.y][p.x];
}

/* Une case d'acces de station : colonne de retour (x = 1) ou couloir bas (y = H-2). */
static int est_acces(const Carte *c, Position p)
{
    return est_circulation(type_case(c, p)) && (p.x == 1 || p.y == c->hauteur - 2);
}

/* Le deplacement a -> b est-il permis par les regles de circulation ? */
static int mouvement_autorise(const Carte *c, Position a, Position b)
{
    if (abs_entier(a.x - b.x) + abs_entier(a.y - b.y) != 1) return 0;
    TYPE_CASE ta = type_case(c, a), tb = type_case(c, b);
    if (tb == MUR || tb == ETAGERE) return 0;
    if (est_station(ta)) return est_acces(c, b);     /* sortie vers la case d'acces */
    if (est_station(tb)) return est_acces(c, a);     /* entree depuis la case d'acces */
    if (!est_circulation(ta)) return 0;
    int dx = 0, dy = 0;
    switch (ta) {
    case VERS_HAUT: dy = -1; break;
    case VERS_BAS: dy = 1; break;
    case VERS_GAUCHE: dx = -1; break;
    case VERS_DROITE: dx = 1; break;
    default: break;
    }
    if (b.x == a.x + dx && b.y == a.y + dy) return 1;  /* sens de la fleche */
    /* Exception : sur le couloir haut, descendre dans une allee. */
    if (a.y == 1 && b.x == a.x && b.y == 2 && tb == VERS_BAS) return 1;
    return 0;
}

static void signaler(Verificateur *v, Entrepot *e, const char *robot, const char *texte, Position p)
{
    v->erreurs++;
    journal_ecrire(&e->journal, e->tick, "VERIFICATEUR : %s %s en (%d,%d)", robot, texte, p.x, p.y);
}

int verificateur_init(Verificateur *v, const Entrepot *e)
{
    int n = e->nb_robots > 0 ? e->nb_robots : 1;
    int nc = e->carte.largeur * e->carte.hauteur;
    v->nb_robots = e->nb_robots;
    v->erreurs = 0;
    v->positions = malloc((size_t)n * sizeof *v->positions);
    v->dernier_mouvement = malloc((size_t)n * sizeof *v->dernier_mouvement);
    v->en_panne = malloc((size_t)n * sizeof *v->en_panne);
    v->occupation = malloc((size_t)nc * sizeof *v->occupation);
    if (!v->positions || !v->dernier_mouvement || !v->en_panne || !v->occupation) return 0;
    int i = 0;
    for (const Maillon *m = e->robots.tete; m; m = m->suivant, i++) {
        const Robot *r = m->donnee;
        v->positions[i] = r->pos;
        v->dernier_mouvement[i] = -2;
        v->en_panne[i] = (r->etat == EN_PANNE);
    }
    return 1;
}

void verificateur_controler(Verificateur *v, Entrepot *e)
{
    const Carte *c = &e->carte;
    int nc = c->largeur * c->hauteur;
    if (!v->occupation) return;

    /* Occupation au debut du tick (copie propre au verificateur). */
    for (int k = 0; k < nc; k++) v->occupation[k] = -1;
    for (int i = 0; i < v->nb_robots; i++)
        v->occupation[v->positions[i].y * c->largeur + v->positions[i].x] = i;

    int i = 0;
    for (const Maillon *m = e->robots.tete; m; m = m->suivant, i++) {
        const Robot *r = m->donnee;
        Position a = v->positions[i], b = r->pos;
        if (r->charge > robot_charge_max(r->type) + 1e-6) signaler(v, e, r->id, "depasse sa charge maximale", b);
        if (a.x == b.x && a.y == b.y) continue;
        if (v->en_panne[i]) signaler(v, e, r->id, "en panne a bouge", b);
        if (!mouvement_autorise(c, a, b)) signaler(v, e, r->id, "deplacement interdit", b);
        int occupant = v->occupation[b.y * c->largeur + b.x];
        if (occupant >= 0 && occupant != i) signaler(v, e, r->id, "entre dans une case occupee", b);
        if (r->type == LOURD && e->tick - v->dernier_mouvement[i] < 2)
            signaler(v, e, r->id, "robot lourd trop rapide", b);
        v->dernier_mouvement[i] = e->tick;
    }

    /* Pas deux robots sur une case (stations comprises). */
    for (int k = 0; k < nc; k++) v->occupation[k] = -1;
    i = 0;
    for (const Maillon *m = e->robots.tete; m; m = m->suivant, i++) {
        const Robot *r = m->donnee;
        int k = r->pos.y * c->largeur + r->pos.x;
        if (v->occupation[k] >= 0) signaler(v, e, r->id, "partage sa case avec un autre robot", r->pos);
        v->occupation[k] = i;
        TYPE_CASE t = type_case(c, r->pos);
        if (!est_circulation(t) && !est_station(t)) signaler(v, e, r->id, "hors circulation", r->pos);
        v->positions[i] = r->pos;
        v->en_panne[i] = (r->etat == EN_PANNE);
    }
}

void verificateur_liberer(Verificateur *v)
{
    free(v->positions);
    free(v->dernier_mouvement);
    free(v->en_panne);
    free(v->occupation);
    v->positions = NULL;
    v->dernier_mouvement = NULL;
    v->en_panne = NULL;
    v->occupation = NULL;
}

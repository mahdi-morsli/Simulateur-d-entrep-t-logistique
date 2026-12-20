#include "interface.h"
#include "entrepot.h"
#include "robot.h"
#include "commande.h"
#include "simulation.h"
#include "affichage.h"
#include "historique.h"
#include "clavier.h"
#include "config.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAILLE_MESSAGE 2048

typedef struct {
    int en_pause;
    int delai;
    int quitter;
    MaillonDouble *curseur;   /* position dans l'historique (NULL : etat courant) */
    char message[TAILLE_MESSAGE];
} EtatInterface;

static void rendu(const Entrepot *e, const EtatInterface *ui)
{
    const Instantane *inst = ui->curseur ? ui->curseur->donnee : NULL;
    affichage_rendu(e, inst, ui->en_pause, ui->delai, ui->message);
}

static void avancer(Entrepot *e, EtatInterface *ui, int nb)
{
    ui->curseur = NULL;
    for (int i = 0; i < nb && !simulation_terminee(e); i++) simulation_tick(e);
}

/* Commandes tapees en pause (lecture d'une ligne). */
static void executer_commande(Entrepot *e, EtatInterface *ui, char *ligne)
{
    char cmd = 0;
    char arg[128] = "";
    char *p = ligne;
    while (isspace((unsigned char)*p)) p++;
    if (*p) cmd = (char)tolower((unsigned char)*p++);
    while (isspace((unsigned char)*p)) p++;
    snprintf(arg, sizeof arg, "%s", p);
    size_t n = strlen(arg);
    while (n > 0 && isspace((unsigned char)arg[n - 1])) arg[--n] = '\0';
    ui->message[0] = '\0';

    switch (cmd) {
    case 0:
    case 'n': avancer(e, ui, 1); break;
    case 'c':
        ui->curseur = NULL;
        ui->en_pause = 0;
        break;
    case 'a': {
        int nb = atoi(arg);
        avancer(e, ui, nb > 0 ? nb : 1);
        break;
    }
    case 'v': {
        int d = atoi(arg);
        if (d >= 0) ui->delai = d;
        snprintf(ui->message, sizeof ui->message, "Vitesse : %d ms par tick", ui->delai);
        break;
    }
    case 'r': {
        const Robot *r = entrepot_robot(e, arg);
        if (r) affichage_detail_robot(e, r, ui->message, sizeof ui->message);
        else snprintf(ui->message, sizeof ui->message, "Robot '%s' inconnu", arg);
        break;
    }
    case 'o': {
        const Commande *c = commande_chercher(e, arg);
        if (c) affichage_detail_commande(c, ui->message, sizeof ui->message);
        else snprintf(ui->message, sizeof ui->message, "Commande '%s' inconnue", arg);
        break;
    }
    case 'b': /* reculer d'un tick dans l'historique */
        if (!ui->curseur) ui->curseur = e->historique.queue;
        if (ui->curseur && ui->curseur->precedent) ui->curseur = ui->curseur->precedent;
        else snprintf(ui->message, sizeof ui->message, "Debut de l'historique (%d ticks gardes)", e->historique.taille);
        break;
    case 'f': /* avancer d'un tick dans l'historique */
        if (ui->curseur) ui->curseur = ui->curseur->suivant;
        if (!ui->curseur) snprintf(ui->message, sizeof ui->message, "Retour a l'etat courant");
        break;
    case 'q': ui->quitter = 1; break;
    default: snprintf(ui->message, sizeof ui->message, "Commande inconnue : %c", cmd); break;
    }
}

void interface_executer(Entrepot *e)
{
    EtatInterface ui;
    ui.en_pause = 1; /* on demarre en pause pour voir l'etat initial */
    ui.delai = DELAI_AFFICHAGE_MS;
    ui.quitter = 0;
    ui.curseur = NULL;
    snprintf(ui.message, sizeof ui.message, "Pret. Tapez c puis Entree pour lancer la simulation.");
    clavier_initialiser();
    affichage_effacer_ecran();

    while (!ui.quitter && !simulation_terminee(e)) {
        if (ui.en_pause) {
            rendu(e, &ui);
            printf("\033[38;5;208m\033[1m> \033[0m");
            fflush(stdout);
            char ligne[128];
            if (!fgets(ligne, sizeof ligne, stdin)) break;
            executer_commande(e, &ui, ligne);
            if (!ui.en_pause) {
                ui.message[0] = '\0';
                clavier_mode_direct(1);
                affichage_curseur(0); /* pas de curseur qui clignote pendant la lecture */
            }
            affichage_effacer_ecran();
        } else {
            simulation_tick(e);
            rendu(e, &ui);
            clavier_attendre_ms(ui.delai);
            int t = clavier_touche();
            if (t == 'p' || t == 'P' || t == ' ') {
                ui.en_pause = 1;
                clavier_mode_direct(0);
                affichage_curseur(1);
            } else if (t == '+') {
                ui.delai /= 2;
            } else if (t == '-') {
                ui.delai = ui.delai > 0 ? ui.delai * 2 : 10;
                if (ui.delai > 5000) ui.delai = 5000;
            } else if (t == 'q' || t == 'Q') {
                ui.quitter = 1;
            }
        }
    }
    clavier_mode_direct(0);
    affichage_curseur(1);
    ui.curseur = NULL;
    ui.en_pause = 0;
    snprintf(ui.message, sizeof ui.message, "Simulation %s au tick %d.", ui.quitter ? "interrompue" : "terminee", e->tick);
    rendu(e, &ui);
}

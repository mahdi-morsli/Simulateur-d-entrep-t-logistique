#ifndef STATION_H
#define STATION_H

#include "types.h"
#include "file.h"

struct Station {
    char id[8];               /* P1, P2... ou C1, C2... */
    TYPE_CASE type;           /* STATION_PREPARATION ou STATION_CHARGE */
    int numero;
    Position pos;
    Position acces;           /* case voisine d'ou l'on entre et ou l'on ressort */
    File file;                /* Robot* : file d'attente (3 robots au plus) */
    Robot *present;           /* robot dans la station (NULL si libre) */
    int commandes_actives;    /* commandes lancees non terminees affectees ici */
};

Station *station_creer(TYPE_CASE type, int numero, Position pos, Position acces);
void     station_liberer(void *station);

int      station_rejoindre(Station *s, Robot *r);      /* 0 si la file est pleine */
void     station_quitter_file(Station *s, Robot *r);
int      station_admet(const Station *s, const Robot *r); /* c'est son tour et c'est libre */

int      station_charge_attendue(const Entrepot *e, const Station *s);
Station *station_choisir_preparation(const Entrepot *e);
Station *station_choisir_charge(Entrepot *e, const Robot *r);
Station *station_parking_libre(Entrepot *e, const Robot *r);
Station *station_chercher(const Entrepot *e, const char *id);

#endif /* STATION_H */

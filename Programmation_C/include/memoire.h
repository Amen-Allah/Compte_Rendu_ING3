/*
 * memoire.h - Gestion de la memoire (ressource) par partitions
 *
 * La memoire est decoupee en blocs (partitions) stockes dans un
 * TABLEAU DYNAMIQUE qui s'agrandit avec realloc().
 * Un bloc est attribue en entier a un seul processus :
 * la partie non utilisee est la fragmentation interne.
 */
#ifndef MEMOIRE_H
#define MEMOIRE_H

#define TAILLE_BLOC_MAX 1048576   /* 1 Go exprime en Ko */

typedef struct {
    int id;          /* identifiant du bloc                     */
    int taille;      /* taille du bloc en Ko                    */
    int pid;         /* processus occupant, -1 si le bloc est libre */
    int utilise;     /* Ko reellement utilises par le processus */
} Bloc;

typedef struct {
    Bloc *blocs;     /* tableau dynamique                       */
    int nb;          /* nombre de blocs utilises dans le tableau */
    int capacite;    /* taille allouee du tableau               */
    int prochain_id;
} Memoire;

typedef enum {
    STRAT_FIRST_FIT = 1,   /* premier bloc libre assez grand   */
    STRAT_BEST_FIT,        /* plus petit bloc libre suffisant   */
    STRAT_WORST_FIT        /* plus grand bloc libre             */
} Strategie;

const char *strategie_texte(Strategie s);

int  memoire_init(Memoire *m, int capacite_initiale);
void memoire_liberer(Memoire *m);

int  memoire_ajouter_bloc(Memoire *m, int taille);
int  memoire_ajouter_bloc_complet(Memoire *m, int id, int taille, int pid, int utilise);
int  memoire_supprimer_bloc(Memoire *m, int id);
Bloc *memoire_chercher_bloc(Memoire *m, int id);

int  memoire_allouer(Memoire *m, int pid, int besoin, Strategie s);
int  memoire_liberer_pid(Memoire *m, int pid);
void memoire_tout_liberer(Memoire *m);

int  memoire_totale(const Memoire *m);
int  memoire_plus_grand_libre(const Memoire *m);

void memoire_afficher(const Memoire *m);
void memoire_statistiques(const Memoire *m);

#endif

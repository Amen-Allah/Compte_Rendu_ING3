/*
 * systeme.h - Etat global du simulateur : file d'attente + memoire
 *
 * Ce module fait le lien entre la file de processus et la memoire :
 * un processus ajoute recoit un bloc s'il en existe un assez grand,
 * sinon il est BLOQUE jusqu'a ce qu'un bloc se libere.
 */
#ifndef SYSTEME_H
#define SYSTEME_H

#include "processus.h"
#include "memoire.h"

typedef struct {
    FileAttente file;       /* processus en attente (PRET ou BLOQUE) */
    FileAttente termines;   /* historique des processus executes     */
    Memoire memoire;        /* blocs memoire (tableau dynamique)     */
    Strategie strategie;    /* strategie d'allocation courante       */
    int prochain_pid;
    int modifie;            /* 1 si des changements ne sont pas sauvegardes */
} Systeme;

void systeme_init(Systeme *s);
void systeme_liberer(Systeme *s);

int  systeme_ajouter_processus(Systeme *s, const char *nom, int priorite,
                               int arrivee, int duree, int memoire);
int  systeme_executer_suivant(Systeme *s, Processus *execute);
int  systeme_supprimer_processus(Systeme *s, int pid, Processus *supprime);
int  systeme_modifier_processus(Systeme *s, int pid, const char *nom, int priorite,
                                int arrivee, int duree, int memoire);
int  systeme_reallouer_bloques(Systeme *s);
int  systeme_reallouer_tout(Systeme *s);

void systeme_charger_exemple(Systeme *s);
void systeme_statistiques(const Systeme *s);

#endif

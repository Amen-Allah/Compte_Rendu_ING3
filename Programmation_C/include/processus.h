/*
 * processus.h - Structure Processus et file d'attente (liste chainee FIFO)
 */
#ifndef PROCESSUS_H
#define PROCESSUS_H

#define TAILLE_NOM   21      /* 20 caracteres + '\0' */
#define PRIO_MIN     1       /* 1 = priorite la plus haute */
#define PRIO_MAX     5       /* 5 = priorite la plus basse */
#define ARRIVEE_MAX  10000
#define DUREE_MAX    1000

typedef enum {
    ETAT_PRET,      /* memoire allouee, peut etre execute        */
    ETAT_BLOQUE,    /* en attente d'un bloc memoire suffisant    */
    ETAT_TERMINE    /* execute, se trouve dans l'historique      */
} EtatProcessus;

typedef struct {
    int pid;                 /* identifiant unique               */
    char nom[TAILLE_NOM];
    int priorite;            /* 1 (haute) .. 5 (basse)           */
    int arrivee;             /* instant d'arrivee                */
    int duree;               /* temps CPU necessaire (burst)     */
    int memoire;             /* memoire demandee en Ko           */
    int bloc_id;             /* bloc memoire alloue, -1 si aucun */
    EtatProcessus etat;
} Processus;

/* Maillon de la liste chainee */
typedef struct Noeud {
    Processus proc;
    struct Noeud *suivant;
} Noeud;

/* File d'attente FIFO : ajout en queue, retrait en tete, O(1) */
typedef struct {
    Noeud *tete;
    Noeud *queue;
    int taille;
} FileAttente;

typedef enum {
    TRI_PID = 1, TRI_PRIORITE, TRI_ARRIVEE, TRI_DUREE, TRI_MEMOIRE, TRI_NOM
} CritereTri;

const char *etat_texte(EtatProcessus e);

void file_init(FileAttente *f);
int  file_est_vide(const FileAttente *f);
int  file_enfiler(FileAttente *f, Processus p);
int  file_defiler(FileAttente *f, Processus *sortie);
int  file_supprimer(FileAttente *f, int pid, Processus *sortie);
void file_vider(FileAttente *f);

Processus *file_chercher_pid(FileAttente *f, int pid);
Processus *file_premier_pret(FileAttente *f);
int  file_chercher_nom(const FileAttente *f, const char *motif);
int  file_afficher_priorite(const FileAttente *f, int priorite);
int  file_compter_etat(const FileAttente *f, EtatProcessus e);
int  file_pid_max(const FileAttente *f);

void file_trier(FileAttente *f, CritereTri critere, int croissant);
Processus *file_vers_tableau(const FileAttente *f, int *n);

void processus_afficher_entete(void);
void processus_afficher_ligne(const Processus *p);
void processus_afficher_pied(void);
void file_afficher(const FileAttente *f, const char *titre_file);

#endif

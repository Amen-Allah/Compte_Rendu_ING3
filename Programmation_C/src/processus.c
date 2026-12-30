/*
 * processus.c - File d'attente de processus implementee par liste chainee
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "processus.h"
#include "saisie.h"

const char *etat_texte(EtatProcessus e)
{
    switch (e) {
    case ETAT_PRET:    return "PRET";
    case ETAT_BLOQUE:  return "BLOQUE";
    case ETAT_TERMINE: return "TERMINE";
    }
    return "?";
}

/* ------------------------------------------------------------------ */
/*  Operations de base de la file                                      */
/* ------------------------------------------------------------------ */

void file_init(FileAttente *f)
{
    f->tete = NULL;
    f->queue = NULL;
    f->taille = 0;
}

int file_est_vide(const FileAttente *f)
{
    return f->tete == NULL;
}

/* Ajout en queue. Renvoie 1 si succes, 0 si l'allocation echoue. */
int file_enfiler(FileAttente *f, Processus p)
{
    Noeud *n = malloc(sizeof *n);
    if (n == NULL)
        return 0;
    n->proc = p;
    n->suivant = NULL;
    if (f->queue != NULL)
        f->queue->suivant = n;
    else
        f->tete = n;
    f->queue = n;
    f->taille++;
    return 1;
}

/* Retrait en tete. Renvoie 1 si un processus a ete retire, 0 si file vide. */
int file_defiler(FileAttente *f, Processus *sortie)
{
    Noeud *n = f->tete;
    if (n == NULL)
        return 0;
    if (sortie != NULL)
        *sortie = n->proc;
    f->tete = n->suivant;
    if (f->tete == NULL)
        f->queue = NULL;
    free(n);
    f->taille--;
    return 1;
}

/* Suppression d'un processus quelconque par son PID. */
int file_supprimer(FileAttente *f, int pid, Processus *sortie)
{
    Noeud *prec = NULL;
    Noeud *cour = f->tete;

    while (cour != NULL && cour->proc.pid != pid) {
        prec = cour;
        cour = cour->suivant;
    }
    if (cour == NULL)
        return 0;

    if (sortie != NULL)
        *sortie = cour->proc;
    if (prec != NULL)
        prec->suivant = cour->suivant;
    else
        f->tete = cour->suivant;
    if (f->queue == cour)
        f->queue = prec;
    free(cour);
    f->taille--;
    return 1;
}

void file_vider(FileAttente *f)
{
    while (file_defiler(f, NULL))
        ;
}

/* ------------------------------------------------------------------ */
/*  Recherche                                                          */
/* ------------------------------------------------------------------ */

Processus *file_chercher_pid(FileAttente *f, int pid)
{
    Noeud *n;
    for (n = f->tete; n != NULL; n = n->suivant)
        if (n->proc.pid == pid)
            return &n->proc;
    return NULL;
}

Processus *file_premier_pret(FileAttente *f)
{
    Noeud *n;
    for (n = f->tete; n != NULL; n = n->suivant)
        if (n->proc.etat == ETAT_PRET)
            return &n->proc;
    return NULL;
}

static void en_minuscules(const char *src, char *dst, size_t taille)
{
    size_t i;
    for (i = 0; i + 1 < taille && src[i] != '\0'; i++)
        dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

static int comparer_noms(const char *a, const char *b)
{
    char la[TAILLE_NOM], lb[TAILLE_NOM];
    en_minuscules(a, la, sizeof la);
    en_minuscules(b, lb, sizeof lb);
    return strcmp(la, lb);
}

/* Affiche les processus dont le nom contient le motif (sans tenir compte
 * des majuscules). Renvoie le nombre de resultats. */
int file_chercher_nom(const FileAttente *f, const char *motif)
{
    char lnom[TAILLE_NOM], lmotif[TAILLE_NOM];
    const Noeud *n;
    int nb = 0;

    en_minuscules(motif, lmotif, sizeof lmotif);
    for (n = f->tete; n != NULL; n = n->suivant) {
        en_minuscules(n->proc.nom, lnom, sizeof lnom);
        if (strstr(lnom, lmotif) != NULL) {
            if (nb == 0)
                processus_afficher_entete();
            processus_afficher_ligne(&n->proc);
            nb++;
        }
    }
    if (nb > 0)
        processus_afficher_pied();
    return nb;
}

int file_afficher_priorite(const FileAttente *f, int priorite)
{
    const Noeud *n;
    int nb = 0;
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (n->proc.priorite == priorite) {
            if (nb == 0)
                processus_afficher_entete();
            processus_afficher_ligne(&n->proc);
            nb++;
        }
    }
    if (nb > 0)
        processus_afficher_pied();
    return nb;
}

int file_compter_etat(const FileAttente *f, EtatProcessus e)
{
    const Noeud *n;
    int nb = 0;
    for (n = f->tete; n != NULL; n = n->suivant)
        if (n->proc.etat == e)
            nb++;
    return nb;
}

int file_pid_max(const FileAttente *f)
{
    const Noeud *n;
    int max = 0;
    for (n = f->tete; n != NULL; n = n->suivant)
        if (n->proc.pid > max)
            max = n->proc.pid;
    return max;
}

/* ------------------------------------------------------------------ */
/*  Tri (tri par insertion directement sur les maillons de la liste)   */
/* ------------------------------------------------------------------ */

static int comparer(const Processus *a, const Processus *b, CritereTri c)
{
    int r = 0;
    switch (c) {
    case TRI_PID:      r = a->pid - b->pid; break;
    case TRI_PRIORITE: r = a->priorite - b->priorite; break;
    case TRI_ARRIVEE:  r = a->arrivee - b->arrivee; break;
    case TRI_DUREE:    r = a->duree - b->duree; break;
    case TRI_MEMOIRE:  r = a->memoire - b->memoire; break;
    case TRI_NOM:      r = comparer_noms(a->nom, b->nom); break;
    }
    if (r == 0)
        r = a->pid - b->pid;   /* departage stable par PID */
    return r;
}

void file_trier(FileAttente *f, CritereTri critere, int croissant)
{
    Noeud *trie = NULL;
    Noeud *cour = f->tete;
    int sens = croissant ? 1 : -1;

    while (cour != NULL) {
        Noeud *suivant = cour->suivant;
        if (trie == NULL || sens * comparer(&cour->proc, &trie->proc, critere) < 0) {
            cour->suivant = trie;
            trie = cour;
        } else {
            Noeud *p = trie;
            while (p->suivant != NULL &&
                   sens * comparer(&p->suivant->proc, &cour->proc, critere) <= 0)
                p = p->suivant;
            cour->suivant = p->suivant;
            p->suivant = cour;
        }
        cour = suivant;
    }

    f->tete = trie;
    f->queue = trie;
    if (f->queue != NULL)
        while (f->queue->suivant != NULL)
            f->queue = f->queue->suivant;
}

/* Copie la file dans un tableau dynamique (a liberer avec free). */
Processus *file_vers_tableau(const FileAttente *f, int *n)
{
    Processus *tab;
    const Noeud *nd;
    int i = 0;

    *n = 0;
    if (f->taille == 0)
        return NULL;
    tab = malloc(f->taille * sizeof *tab);
    if (tab == NULL)
        return NULL;
    for (nd = f->tete; nd != NULL; nd = nd->suivant)
        tab[i++] = nd->proc;
    *n = i;
    return tab;
}

/* ------------------------------------------------------------------ */
/*  Affichage                                                          */
/* ------------------------------------------------------------------ */

#define LIGNE_SEP "  +------+----------------------+------+---------+-------+---------+-------+---------+\n"

void processus_afficher_entete(void)
{
    printf(LIGNE_SEP);
    printf("  | PID  | Nom                  | Prio | Arrivee | Duree | Mem(Ko) | Bloc  | Etat    |\n");
    printf(LIGNE_SEP);
}

void processus_afficher_ligne(const Processus *p)
{
    char bloc[12];
    const char *couleur = C_VERT;

    if (p->bloc_id >= 0)
        snprintf(bloc, sizeof bloc, "B%d", p->bloc_id);
    else
        strcpy(bloc, "-");
    if (p->etat == ETAT_BLOQUE)
        couleur = C_ROUGE;
    else if (p->etat == ETAT_TERMINE)
        couleur = C_BLEU;

    printf("  | %-4d | %-20s | %-4d | %-7d | %-5d | %-7d | %-5s | %s%-7s%s |\n",
           p->pid, p->nom, p->priorite, p->arrivee, p->duree, p->memoire,
           bloc, couleur, etat_texte(p->etat), C_RESET);
}

void processus_afficher_pied(void)
{
    printf(LIGNE_SEP);
}

void file_afficher(const FileAttente *f, const char *titre_file)
{
    const Noeud *n;

    printf("  %s%s%s\n", C_GRAS, titre_file, C_RESET);
    if (file_est_vide(f)) {
        printf("  (vide)\n");
        return;
    }
    processus_afficher_entete();
    for (n = f->tete; n != NULL; n = n->suivant)
        processus_afficher_ligne(&n->proc);
    processus_afficher_pied();
    printf("  Total : %d processus   (tete = P%d, queue = P%d)\n",
           f->taille, f->tete->proc.pid, f->queue->proc.pid);
}

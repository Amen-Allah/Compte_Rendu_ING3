/*
 * systeme.c - Operations de haut niveau : file d'attente + allocation memoire
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "systeme.h"
#include "fichier.h"
#include "saisie.h"

void systeme_init(Systeme *s)
{
    file_init(&s->file);
    file_init(&s->termines);
    memoire_init(&s->memoire, 4);
    s->strategie = STRAT_FIRST_FIT;
    s->prochain_pid = 1;
    s->modifie = 0;
}

void systeme_liberer(Systeme *s)
{
    file_vider(&s->file);
    file_vider(&s->termines);
    memoire_liberer(&s->memoire);
}

/* Essaie de donner un bloc memoire au processus ; met a jour son etat. */
static void tenter_allocation(Systeme *s, Processus *p)
{
    int id = memoire_allouer(&s->memoire, p->pid, p->memoire, s->strategie);
    if (id >= 0) {
        p->bloc_id = id;
        p->etat = ETAT_PRET;
    } else {
        p->bloc_id = -1;
        p->etat = ETAT_BLOQUE;
    }
}

/* Cree un processus, lui alloue de la memoire et l'ajoute en queue de file.
 * Renvoie son PID, ou -1 en cas d'erreur d'allocation dynamique. */
int systeme_ajouter_processus(Systeme *s, const char *nom, int priorite,
                              int arrivee, int duree, int memoire)
{
    Processus p;

    memset(&p, 0, sizeof p);
    p.pid = s->prochain_pid;
    strncpy(p.nom, nom, TAILLE_NOM - 1);
    p.nom[TAILLE_NOM - 1] = '\0';
    p.priorite = priorite;
    p.arrivee = arrivee;
    p.duree = duree;
    p.memoire = memoire;
    tenter_allocation(s, &p);

    if (!file_enfiler(&s->file, p)) {
        memoire_liberer_pid(&s->memoire, p.pid);
        return -1;
    }
    s->prochain_pid++;
    s->modifie = 1;
    journal("AJOUT     P%d \"%s\" prio=%d arrivee=%d duree=%d mem=%dKo -> %s",
            p.pid, p.nom, priorite, arrivee, duree, memoire, etat_texte(p.etat));
    return p.pid;
}

/* Retire de la file le premier processus PRET (ordre de la file),
 * l'execute, libere sa memoire et le place dans l'historique.
 * Renvoie 1 si un processus a ete execute, 0 sinon. */
int systeme_executer_suivant(Systeme *s, Processus *execute)
{
    Processus copie;
    Processus *p = file_premier_pret(&s->file);

    if (p == NULL)
        return 0;
    if (!file_supprimer(&s->file, p->pid, &copie))
        return 0;

    memoire_liberer_pid(&s->memoire, copie.pid);
    copie.etat = ETAT_TERMINE;
    copie.bloc_id = -1;
    file_enfiler(&s->termines, copie);

    if (execute != NULL)
        *execute = copie;
    s->modifie = 1;
    journal("EXECUTION P%d \"%s\" termine, memoire liberee", copie.pid, copie.nom);
    return 1;
}

int systeme_supprimer_processus(Systeme *s, int pid, Processus *supprime)
{
    Processus copie;
    if (!file_supprimer(&s->file, pid, &copie))
        return 0;
    memoire_liberer_pid(&s->memoire, pid);
    if (supprime != NULL)
        *supprime = copie;
    s->modifie = 1;
    journal("SUPPRIME  P%d \"%s\"", copie.pid, copie.nom);
    return 1;
}

/* Modifie un processus. Si sa memoire change, il est realloue.
 * Renvoie 1 si succes, 0 si le PID n'existe pas. */
int systeme_modifier_processus(Systeme *s, int pid, const char *nom, int priorite,
                               int arrivee, int duree, int memoire)
{
    Processus *p = file_chercher_pid(&s->file, pid);
    if (p == NULL)
        return 0;

    strncpy(p->nom, nom, TAILLE_NOM - 1);
    p->nom[TAILLE_NOM - 1] = '\0';
    p->priorite = priorite;
    p->arrivee = arrivee;
    p->duree = duree;
    if (memoire != p->memoire) {
        memoire_liberer_pid(&s->memoire, pid);
        p->memoire = memoire;
        tenter_allocation(s, p);
    }
    s->modifie = 1;
    journal("MODIFIE   P%d \"%s\" prio=%d arrivee=%d duree=%d mem=%dKo -> %s",
            p->pid, p->nom, priorite, arrivee, duree, memoire, etat_texte(p->etat));
    return 1;
}

/* Essaie d'allouer de la memoire aux processus BLOQUES (dans l'ordre de la file).
 * Renvoie le nombre de processus debloques. */
int systeme_reallouer_bloques(Systeme *s)
{
    Noeud *n;
    int nb = 0;
    for (n = s->file.tete; n != NULL; n = n->suivant) {
        if (n->proc.etat == ETAT_BLOQUE) {
            tenter_allocation(s, &n->proc);
            if (n->proc.etat == ETAT_PRET) {
                nb++;
                journal("DEBLOQUE  P%d -> bloc B%d", n->proc.pid, n->proc.bloc_id);
            }
        }
    }
    if (nb > 0)
        s->modifie = 1;
    return nb;
}

/* Libere toute la memoire puis realloue tous les processus de la file avec
 * la strategie courante. Renvoie le nombre de processus restes bloques. */
int systeme_reallouer_tout(Systeme *s)
{
    Noeud *n;
    int bloques = 0;

    memoire_tout_liberer(&s->memoire);
    for (n = s->file.tete; n != NULL; n = n->suivant) {
        tenter_allocation(s, &n->proc);
        if (n->proc.etat == ETAT_BLOQUE)
            bloques++;
    }
    s->modifie = 1;
    journal("REALLOCATION complete avec %s : %d processus bloques",
            strategie_texte(s->strategie), bloques);
    return bloques;
}

/* Jeu de donnees de demonstration (exemple classique du cours de systemes :
 * blocs 100/500/200/300/600 Ko, demandes 212/417/112/426 Ko). */
void systeme_charger_exemple(Systeme *s)
{
    static const int blocs[] = { 100, 500, 200, 300, 600 };
    static const struct {
        const char *nom; int prio, arrivee, duree, mem;
    } procs[] = {
        { "navigateur",    2, 0, 8, 212 },
        { "editeur",       3, 1, 4, 417 },
        { "compilateur",   1, 2, 9, 112 },
        { "antivirus",     4, 3, 5, 426 },
        { "lecteur_audio", 2, 5, 3,  90 },
        { "sauvegarde",    5, 6, 6, 250 },
        { "terminal",      1, 8, 2,  50 },
    };
    size_t i;

    systeme_liberer(s);
    systeme_init(s);
    for (i = 0; i < sizeof blocs / sizeof blocs[0]; i++)
        memoire_ajouter_bloc(&s->memoire, blocs[i]);
    for (i = 0; i < sizeof procs / sizeof procs[0]; i++)
        systeme_ajouter_processus(s, procs[i].nom, procs[i].prio, procs[i].arrivee,
                                  procs[i].duree, procs[i].mem);
    s->modifie = 1;
    journal("EXEMPLE   jeu de donnees de demonstration charge");
}

void systeme_statistiques(const Systeme *s)
{
    const Noeud *n;
    int nb_prio[PRIO_MAX + 1] = { 0 };
    long duree_totale = 0;
    int p;

    printf("  %sProcessus%s\n", C_GRAS, C_RESET);
    printf("  En file d'attente            : %d\n", s->file.taille);
    printf("    - prets (memoire allouee)  : %d\n", file_compter_etat(&s->file, ETAT_PRET));
    printf("    - bloques (attente memoire): %d\n", file_compter_etat(&s->file, ETAT_BLOQUE));
    printf("  Termines (historique)        : %d\n", s->termines.taille);

    for (n = s->file.tete; n != NULL; n = n->suivant) {
        nb_prio[n->proc.priorite]++;
        duree_totale += n->proc.duree;
    }
    if (s->file.taille > 0) {
        printf("  Charge CPU restante          : %ld unites de temps\n", duree_totale);
        printf("  Duree moyenne                : %.2f\n", (double)duree_totale / s->file.taille);
        printf("  Repartition par priorite     :");
        for (p = PRIO_MIN; p <= PRIO_MAX; p++)
            printf("  P%d=%d", p, nb_prio[p]);
        printf("\n");
    }

    printf("\n  %sMemoire (strategie : %s)%s\n", C_GRAS, strategie_texte(s->strategie), C_RESET);
    memoire_statistiques(&s->memoire);
}

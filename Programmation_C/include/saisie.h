/*
 * saisie.h - Saisies securisees au clavier et affichage console
 *
 * Toutes les lectures passent par fgets() puis sont verifiees :
 * aucune saisie invalide ne peut faire planter le programme.
 */
#ifndef SAISIE_H
#define SAISIE_H

/* Couleurs ANSI (activees sous Windows 10/11 par console_init) */
#define C_RESET  "\033[0m"
#define C_GRAS   "\033[1m"
#define C_ROUGE  "\033[31m"
#define C_VERT   "\033[32m"
#define C_JAUNE  "\033[33m"
#define C_BLEU   "\033[34m"
#define C_CYAN   "\033[36m"

void console_init(void);
void effacer_ecran(void);
void pause_ecran(void);

/* Lit un entier compris entre min et max (redemande tant que c'est invalide) */
int lire_entier(const char *invite, int min, int max);

/* Idem, mais une ligne vide renvoie la valeur par defaut (utile pour "modifier") */
int lire_entier_defaut(const char *invite, int min, int max, int defaut);

/* Lit une chaine non vide d'au plus taille-1 caracteres */
void lire_chaine(const char *invite, char *dest, int taille);

/* Idem, mais une ligne vide conserve la valeur par defaut */
void lire_chaine_defaut(const char *invite, char *dest, int taille, const char *defaut);

/* Pose une question oui/non : renvoie 1 pour oui, 0 pour non */
int confirmer(const char *question);

/* Messages formates et colores */
void msg_erreur(const char *fmt, ...);
void msg_succes(const char *fmt, ...);
void msg_info(const char *fmt, ...);
void msg_attention(const char *fmt, ...);
void titre(const char *texte);

#endif

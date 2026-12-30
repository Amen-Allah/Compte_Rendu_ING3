# Simulateur de gestion de processus et de mémoire (langage C)

Projet du module « Programmation C » — Thème 3 : implémentation d'un algorithme de gestion de processus/mémoire.

## Contenu du dossier

```
.
├── README.md                  Ce fichier : présentation, compilation, démo
├── build.bat                  Compile le projet  -> bin\gestion_processus.exe
├── lancer.bat                 Lance le programme (sauvegardes dans donnees\)
│
├── bin\
│   └── gestion_processus.exe  L'exécutable (terminal Windows)
│
├── include\                   En-têtes : structures et prototypes
│   ├── processus.h            struct Processus, Noeud, FileAttente
│   ├── memoire.h              struct Bloc, Memoire, Strategie
│   ├── systeme.h              struct Systeme (file + historique + mémoire)
│   ├── ordonnancement.h       struct Simulation, ResultatProc, Tranche
│   ├── fichier.h              Noms des fichiers de sauvegarde
│   └── saisie.h               Saisies sécurisées, couleurs
│
├── src\                       Code source
│   ├── main.c                 Programme principal : menus itératifs
│   ├── processus.c            File d'attente (liste chaînée)
│   ├── memoire.c              Blocs mémoire (tableau dynamique), First/Best/Worst-Fit
│   ├── systeme.c              Lien file <-> mémoire (allocation, déblocage)
│   ├── ordonnancement.c       FCFS, SJF, Priorité, Round Robin, Gantt, attentes
│   ├── fichier.c              Sauvegarde / chargement + journal
│   └── saisie.c               Lecture fgets + strtol, contrôle des bornes
│
├── presentation\
│   ├── presentation_projet.pptx   Les 3 diapositives (avec notes de l'orateur)
│   └── generer_diapos.py          Script qui régénère le .pptx (python-pptx)
│
└── donnees\                   Créé au 1er lancement par lancer.bat
    ├── processus.txt          File d'attente sauvegardée
    ├── historique.txt         Processus terminés
    ├── memoire.txt            Blocs mémoire + stratégie
    └── journal.log            Journal horodaté des opérations
```

## Compiler et lancer

1. Double-cliquer sur **`build.bat`** (ou le lancer dans un terminal).
2. Double-cliquer sur **`lancer.bat`**.

Compilation manuelle, depuis le dossier du projet :
```
gcc -Wall -Wextra -O2 -std=c99 -Iinclude -o bin\gestion_processus.exe src\*.c
```
gcc doit être dans le PATH, par exemple celui de Code::Blocks : `C:\Program Files\CodeBlocks\MinGW\bin`.

> Si on lance directement `bin\gestion_processus.exe`, les fichiers de sauvegarde sont créés dans `bin\`.
> Avec `lancer.bat`, ils sont rangés dans `donnees\`.

## Fonctionnalités

| Menu | Traitements |
|---|---|
| 1. File d'attente | Ajouter (enfiler), exécuter le prochain processus prêt (retrait), supprimer, modifier, rechercher (PID / nom / priorité), afficher, trier (6 critères), historique, statistiques |
| 2. Mémoire (ressources) | Afficher la carte mémoire, ajouter / supprimer un bloc, choisir First-Fit / Best-Fit / Worst-Fit, débloquer les processus en attente, comparer les 3 stratégies, statistiques |
| 3. Ordonnancement | FCFS, SJF, Priorité non préemptive, Priorité préemptive, Round Robin : diagramme de Gantt, temps d'attente / rotation / réponse, **temps d'attente moyen par priorité**, comparaison des 5 algorithmes |
| 4 / 5. Fichiers | Sauvegarder / charger (rechargement automatique au démarrage) |
| 6. Exemple | Jeu de démonstration : 5 blocs (100/500/200/300/600 Ko) et 7 processus |

## Structures de données

- **Liste chaînée** (`FileAttente`) : la file d'attente FIFO, avec pointeurs `tete` et `queue` (ajout et retrait en O(1)). Une deuxième liste sert d'historique.
- **Tableau dynamique** (`Memoire`) : les blocs mémoire, agrandis par `realloc` (capacité doublée).
- **Tableaux dynamiques** dans `Simulation` : résultats par processus et tranches du diagramme de Gantt.

## Gestion des erreurs

- Saisies non numériques, vides ou hors bornes redemandées ; confirmation o/n avant suppression ou écrasement.
- File vide, PID inexistant, bloc occupé, aucun processus prêt, échec de `malloc` / `realloc`.
- Fichiers absents, ou lignes corrompues ignorées au chargement, avec vérification de la cohérence file / mémoire.
- Sauvegarde proposée en quittant si des modifications ne sont pas enregistrées.

## Scénario de démonstration (≈ 5 min)

1. Menu principal → **6** : charger l'exemple (2 processus sont bloqués faute de mémoire).
2. **2 → 6** : comparer First-Fit / Best-Fit / Worst-Fit.
3. **3 → 3** : priorité non préemptive → Gantt + attente moyenne par priorité.
4. **3 → 6** (quantum 2) : tableau comparatif des 5 algorithmes.
5. **1 → 2** : exécuter un processus → sa mémoire est libérée et un processus bloqué obtient un bloc.
6. **1 → 1 / 3 / 4 / 5 / 7** : ajouter, supprimer, modifier, rechercher, trier (montrer aussi une saisie invalide comme `abc`).
7. **4** : sauvegarder, quitter, relancer → les données sont rechargées automatiquement.

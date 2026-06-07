# 🃏 6 qui prend — Jeu client-serveur en C

![C](https://img.shields.io/badge/C-C99-blue?logo=c) ![Sockets](https://img.shields.io/badge/Sockets-UNIX-lightgrey) ![Réseau](https://img.shields.io/badge/Réseau-TCP%2FIP-orange) ![Multijoueur](https://img.shields.io/badge/Multijoueur-oui-green)

Implémentation du jeu de cartes **6 qui prend** en architecture **client-serveur** en C, avec support multi-clients via sockets UNIX, gestion des timeouts et journalisation des parties.

---

## Architecture

```
┌─────────────┐        sockets UNIX        ┌─────────────────┐
│ joueur_humain│ ◄──────────────────────── │                 │
│ joueur_robot │ ◄──────────────────────── │ gestionnaire_jeu│
│ joueur_robot │ ◄──────────────────────── │    (serveur)    │
└─────────────┘    protocole texte + select └─────────────────┘
```

---

## Fonctionnalités

- Serveur de jeu (`gestionnaire_jeu`) gérant plusieurs clients simultanément
- Client humain interactif (`joueur_humain`)
- Client robot avec IA automatique (`joueur_robot`)
- Multiplexage I/O avec `select()` + gestion des timeouts
- Journal CSV des parties analysable avec AWK
- Génération de statistiques en PDF via scripts Shell

---

## Structure

```
6quiprend/
├── src/
│   ├── gestionnaire_jeu.c   # Serveur principal — logique du jeu
│   ├── joueur_humain.c      # Client joueur humain
│   ├── joueur_robot.c       # Client IA automatique
│   ├── regles.c             # Règles du jeu (placement, tas)
│   ├── messages.c           # Protocole de communication
│   ├── io_unix.c            # Abstraction sockets
│   ├── journal.c            # Enregistrement CSV des parties
│   └── util.c               # Utilitaires
├── include/                 # Headers
├── scripts/                 # Scripts AWK/Shell pour stats
├── stats/                   # Statistiques générées
├── journal.csv              # Journal des parties
└── Makefile
```

---

## Compilation & Lancement

```bash
# Compiler
make

# Lancer le serveur (ex: port 4242, 4 joueurs)
./bin/gestionnaire_jeu 4242 4

# Connecter un joueur humain
./bin/joueur_humain localhost 4242 Alice

# Connecter un robot
./bin/joueur_robot localhost 4242 Bot1
```

---

## Règles du jeu

6 qui prend est un jeu de cartes (1 à 104) où chaque joueur pose une carte par tour.
Les cartes sont placées sur 4 tas selon des règles de proximité.
La 6ème carte d'un tas pénalise le joueur qui la pose.
Objectif : accumuler le moins de points de pénalité possible.

---

## Contexte

Projet académique — Licence 3 Informatique, Université de Bourgogne (Systèmes Répartis, 2025-2026).

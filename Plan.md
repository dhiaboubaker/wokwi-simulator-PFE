# Plan du projet Wokwi - Convoyeur automatise ESP32

## 1. Objectif

Realiser une simulation Wokwi d'un convoyeur automatise pilote par ESP32. Le convoyeur est simule par un moteur pas a pas NEMA 17 commande avec un driver A4988. Un LCD 20x4 I2C affiche les informations de production en temps reel.

Le systeme gere 4 postes : P1, P2, P3 et P4. A P4, une operation d'etiquetage est simulee avec une LED bleue. La quantite produite est incrementee apres chaque etiquetage. Le cycle s'arrete automatiquement quand la quantite cible atteint 5.

## 2. Architecture

```text
ESP32
|-- A4988
|   |-- Moteur pas a pas NEMA 17
|
|-- LCD 20x4 I2C
|   |-- Poste actuel
|   |-- Etat d'etiquetage
|   |-- Quantite actuelle / cible
|
|-- LED verte : moteur en marche
|-- LED rouge : attente, pause, arret ou fin de cycle
|-- LED bleue : etiquetage
|-- Relais : commande moteur simulee
|-- Recepteur IR : entree disponible
|-- Serial Monitor
```

## 3. Brochage retenu

| Element | Broche ESP32 | Description |
|---|---:|---|
| A4988 STEP | GPIO19 | Signal de pas moteur |
| A4988 DIR | GPIO5 | Sens de rotation |
| LCD SDA | GPIO21 | Donnees I2C |
| LCD SCL | GPIO22 | Horloge I2C |
| LED verte | GPIO25 | Convoyeur en marche |
| LED rouge | GPIO26 | Pause, attente, arret |
| LED bleue | GPIO27 | Etiquetage |
| Relais IN | GPIO23 | Commande moteur simulee |
| IR Receiver DAT | GPIO18 | Entree IR disponible |

GPIO21 est utilise par le LCD comme SDA. Le signal DIR ne doit donc pas utiliser GPIO21 ; il est connecte a GPIO5.

## 4. Machine a etats

La logique principale est organisee avec une FSM :

| Etat | Role |
|---|---|
| `INITIALISATION` | Preparation du systeme, LCD et sorties |
| `ATTENTE_DEMARRAGE` | Etat pret avant demarrage automatique |
| `MARCHE_CONVOYEUR` | Moteur actif pendant 2 secondes |
| `PAUSE_CONVOYEUR` | Arret au poste pendant 5 secondes |
| `ETIQUETAGE` | Etiquetage au poste P4 pendant 1 seconde |
| `CYCLE_TERMINE` | Quantite cible atteinte, moteur arrete |
| `DEFAUT` | Etat de securite, LED rouge clignotante |

Toutes les temporisations utilisent `millis()`. Le code ne contient pas de `delay()`.

## 5. Cycle de fonctionnement

1. Initialisation du LCD, des broches, des LEDs et du Serial Monitor.
2. Affichage de l'etat initial : P1, etiquetage NON, QTE `0 / 5`.
3. Demarrage automatique du convoyeur.
4. Moteur actif pendant 2 secondes.
5. Passage au poste suivant et pause de 5 secondes.
6. Repetition jusqu'au poste P4.
7. A P4, activation de l'etiquetage pendant 1 seconde.
8. Incrementation de la quantite produite.
9. Retour au poste P1 si la cible n'est pas atteinte.
10. Passage en `CYCLE_TERMINE` lorsque `QTE: 5 / 5`.

## 6. Logique des sorties

| Situation | LED verte | LED rouge | LED bleue | Relais |
|---|---|---|---|---|
| Initialisation | OFF | ON | OFF | OFF |
| Attente | OFF | ON | OFF | OFF |
| Marche moteur | ON | OFF | OFF | ON |
| Pause | OFF | ON | OFF | OFF |
| Etiquetage | OFF | OFF | ON | OFF |
| Cycle termine | OFF | ON | OFF | OFF |
| Defaut | OFF | Clignote | OFF | OFF |

## 7. Affichage

Le LCD 20x4 affiche :

```text
Convoyeur ESP32
Poste: P1
Etiquetage: NON
QTE: 0 / 5
```

Le Serial Monitor affiche les memes informations, plus l'etat FSM courant, a 115200 bauds.

## 8. Tests de validation

| Test | Resultat attendu |
|---|---|
| Demarrage | LCD initialise avec P1, NON, `0 / 5` |
| Attente | LED rouge allumee |
| Marche | LED verte allumee, relais actif, moteur tourne |
| Pause | Moteur arrete, LED rouge allumee |
| Passage poste | P1 puis P2 puis P3 puis P4 |
| Poste P4 | Etiquetage declenche apres la pause |
| Etiquetage | LED bleue allumee, LCD affiche OUI |
| Fin etiquetage | Quantite produite incrementee |
| Quantite cible | A `5 / 5`, moteur arrete et LED rouge allumee |

## 9. Evolutions possibles

- Ajouter des boutons START, STOP et RESET.
- Utiliser le recepteur IR pour demarrer, mettre en pause ou reinitialiser le cycle.
- Ajouter un capteur produit reel ou simule.
- Rendre la quantite cible configurable.
- Ajouter une communication MQTT ou une supervision Node-RED.

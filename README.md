# Convoyeur automatise ESP32 - Simulation Wokwi

Ce projet simule un convoyeur industriel multi-postes avec un ESP32 DevKit C V4. Le convoyeur est represente par un moteur pas a pas NEMA 17 pilote par un driver A4988. Un LCD 20x4 I2C affiche le poste courant, l'etat d'etiquetage, la quantite produite et la quantite cible.

## Materiel simule

- ESP32 DevKit C V4
- Driver A4988
- Moteur pas a pas NEMA 17
- LCD 20x4 I2C
- LED verte pour la marche moteur
- LED rouge pour attente, pause, arret et fin de cycle
- LED bleue pour l'etiquetage
- Module relais pour la commande moteur simulee
- Recepteur IR cable comme entree disponible
- Serial Monitor a 115200 bauds

## Brochage

| Element | Broche ESP32 | Role |
|---|---:|---|
| A4988 STEP | GPIO19 | Impulsions moteur |
| A4988 DIR | GPIO5 | Sens de rotation |
| LCD SDA | GPIO21 | Donnees I2C |
| LCD SCL | GPIO22 | Horloge I2C |
| LED verte | GPIO25 | Moteur en marche |
| LED rouge | GPIO26 | Attente, pause, arret |
| LED bleue | GPIO27 | Etiquetage |
| Relais IN | GPIO23 | Commande moteur simulee |
| IR Receiver DAT | GPIO18 | Entree IR disponible |

GPIO21 est reserve au SDA du LCD. Le signal DIR du A4988 utilise donc GPIO5.

## Fonctionnement

Le systeme utilise une machine a etats non bloquante basee sur `millis()` :

- `INITIALISATION`
- `ATTENTE_DEMARRAGE`
- `MARCHE_CONVOYEUR`
- `PAUSE_CONVOYEUR`
- `ETIQUETAGE`
- `CYCLE_TERMINE`
- `DEFAUT`

Le cycle demarre automatiquement apres l'initialisation. Le moteur tourne pendant 2 secondes, puis s'arrete pendant 5 secondes au poste suivant. Les postes sont P1, P2, P3 et P4. Quand le systeme atteint P4, l'etiquetage est active pendant 1 seconde, la quantite produite augmente, puis le convoyeur revient a P1.

La quantite cible par defaut est `5`. Quand `QTE: 5 / 5` est atteinte, le moteur reste arrete et le cycle passe a l'etat `CYCLE_TERMINE`.

## Affichage LCD

Le LCD affiche en permanence :

```text
Convoyeur ESP32
Poste: P1
Etiquetage: NON
QTE: 0 / 5
```

Pendant l'etiquetage :

```text
Convoyeur ESP32
Poste: P4
Etiquetage: OUI
QTE: 4 / 5
```

Les memes informations sont envoyees au Serial Monitor, avec l'etat FSM courant.

## Lancement dans Wokwi

1. Creer un nouveau projet Wokwi avec une carte ESP32.
2. Remplacer le contenu du projet par les fichiers `sketch.ino` et `diagram.json`.
3. Verifier que la bibliotheque `LiquidCrystal_I2C` est disponible dans le Library Manager Wokwi si elle n'est pas deja chargee automatiquement.
4. Lancer la simulation.
5. Ouvrir le Serial Monitor et regler la vitesse a `115200`.

Dans `diagram.json`, `VMOT` du A4988 est connecte au 5V uniquement pour simplifier la simulation Wokwi. Sur un montage reel, le moteur doit utiliser une alimentation externe adaptee et une masse commune avec l'ESP32.

## Fichiers

- `sketch.ino` : programme Arduino avec FSM, moteur, LCD, LEDs et Serial Monitor.
- `diagram.json` : schema Wokwi complet.
- `README.md` : documentation d'utilisation.
- `Plan.md` : plan technique du projet.

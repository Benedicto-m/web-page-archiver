# Archiveur de pages web

[English](README.md)

Outil qui garde une trace datée et vérifiable des modifications et des
disparitions de pages web. Il fonctionne sur une machine modeste, sans
infrastructure lourde.

## Comment ça marche

1. `archiver.py` lit une liste d'URLs (`urls.txt`).
2. `curl.exe` télécharge chaque page (3 essais avant de conclure à un échec).
3. `moteur.exe`, écrit en C sans dépendance, retire les balises, les scripts
   et les styles, normalise les espaces, puis calcule deux empreintes SHA-256 :
   celle de la page brute et celle du texte nettoyé.
4. L'empreinte du texte est comparée à la dernière connue (`state.json`).
   Chaque page reçoit un état :
   - `NEW` : première observation ;
   - `UNCHANGED` : texte identique (rien n'est enregistré) ;
   - `CHANGED` : texte modifié ;
   - `GONE` : page disparue (erreur 404 ou 410) ;
   - `ERROR` : problème technique (réseau, serveur), qui n'est pas une preuve
     de disparition.
5. Chaque événement est ajouté à `journal.jsonl`, un journal chaîné : chaque
   ligne contient l'empreinte de la précédente. Modifier ou supprimer une
   ligne au milieu casse la chaîne, et `python journal.py verify` indique
   où.
6. Chaque cycle est commité dans Git puis poussé vers tous les dépôts
   distants configurés.

## Prérequis

- Windows 10 ou 11 (le script utilise `curl.exe` de `System32`)
- Python 3
- MinGW (`gcc`) et `make`
- Git

## Installation

```
mingw32-make
```

Cette commande compile `moteur.exe` (si `make` seul est reconnu, utilise-le).

## Utilisation

1. Copie `urls.exemple.txt` en `urls.txt` et mets-y tes URLs, une par ligne
   (les lignes qui commencent par `#` sont ignorées).
2. Lance un cycle :

```
python archiver.py
```

3. Vérifie l'intégrité du journal :

```
python journal.py verify
```

**Important** : le script écrit ses données (`archive/`, `journal.jsonl`,
`state.json`) et ses commits dans son propre dossier. Utilise-le dans un
dossier de travail à toi, initialisé avec `git init` et relié à tes propres
dépôts distants (`git remote add ...`). Ne le lance pas dans un clone de ce
dépôt de code.

## Limites

- Les pages rendues par JavaScript ne sont pas visibles : `curl` ne
  l'exécute pas.
- Les pages qui changent à chaque visite (publicités, compteurs, dates)
  produisent de faux `CHANGED`. Il vaut mieux surveiller des pages précises
  (un article) plutôt qu'une page d'accueil.
- Le journal prouve la cohérence interne, pas la complétude : si l'on coupe
  les dernières lignes, le début reste cohérent. Seules des copies
  distantes indépendantes permettent de le détecter.
- La date vient de l'horloge de la machine, donc elle est falsifiable. Un
  horodatage par un tiers (RFC 3161, OpenTimestamps) serait plus solide, mais
  n'est pas implémenté ici.
- Les preuves sont difficiles à supprimer sans que cela se remarque,
  pas impossibles à supprimer.
- Republier les copies intégrales de pages tierces peut poser des problèmes
  de droits d'auteur : vérifie avant de publier tes archives.

## Licence

MIT
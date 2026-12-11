# Casino Royal — 17 jeux pour calculatrice NumWorks

Casino à **jetons fictifs** (aucun argent réel) sous forme d'application externe `.nwa`.
Fichier prêt à installer : [`output/casino.nwa`](output/casino.nwa).

![Aperçu](docs/apercu.png)

## Jeux

| Jeu | Principe | Touches |
|---|---|---|
| Fusée | encaisser avant l'explosion | OK : décoller / encaisser |
| Roulette | européenne, plusieurs mises | flèches, OK : jeton, EXE : lancer, Suppr : vider |
| Blackjack | tirer, rester, doubler ; blackjack 3:2 | gauche/droite + OK |
| Machine à sous | 3 rouleaux, jusqu'à x300 | OK, Toolbox : tirage automatique |
| Mines | grille 5×5, 1 à 20 mines | flèches, OK : ouvrir, EXE : encaisser |
| Plinko | jusqu'à 10 billes à la fois | OK |
| Vidéo poker | valets ou mieux | OK : garder, EXE : tirer |
| Plus ou moins | série multiplicative | haut/bas, OK : encaisser |
| Roue de la fortune | 24 secteurs, jusqu'à x5 | OK |
| Dés : le 7 | moins, pile ou plus de 7 | gauche/droite, OK |
| Pile ou face | quitte ou double | gauche/droite, OK, EXE : encaisser |
| Courses | six chevaux avec cotes | haut/bas : cheval, OK |
| Keno | 1 à 6 numéros sur 40 | flèches, OK : choisir, EXE : tirer |
| Grattage | 3 symboles identiques, jusqu'à x200 | flèches, OK : gratter, EXE : tout |
| Baccarat | joueur, banque ou égalité | gauche/droite, OK |
| La tour | 8 étages, un piège par étage | gauche/droite, OK : monter, EXE : encaisser |
| Funky Disco | roue de 64 cases inspirée de Funky Time : 1, lettres PLAY FUNK TIME, bonus Bar, Stayin' Alive, Disco et VIP Disco | flèches : case, OK : jeton, EXE : lancer |

La mise se change avec +/− (et haut/bas quand les flèches sont libres). Retour revient au menu,
Home quitte. On démarre avec 1000 jetons ; sous 5 jetons la banque en redonne 1000.
**Le solde n'est pas sauvegardé** quand on quitte l'application.

## Installer

Déposer `output/casino.nwa` sur https://my.numworks.com/apps, ou, calculatrice branchée :

```bash
npx nwlink install-nwa output/casino.nwa
```

L'installation **remplace les applications externes déjà installées** : pour en garder, passer
tous les `.nwa` dans la même commande.

## Compiler

Prérequis : `arm-none-eabi-gcc`, `arm-none-eabi-newlib`, Node.js.

```bash
npm install --prefix tools nwlink
make              # output/casino.nwa + vérification des symboles
make sim          # simulateur PC (SDL2), puis ./build/casino-sim
tools/shots.sh    # captures de tous les jeux (Pillow)
tools/fuzz.sh     # touches au hasard avec les sanitizers
```

Simulateur : flèches, Entrée = OK, E = EXE, Échap = Retour, +/−, T = Toolbox, Origine = quitter.

## Crédits

Police [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) (licence OFL, voir
`tools/OFL-jetbrainsmono.txt`) ; symboles de cartes rendus avec DejaVu Sans.

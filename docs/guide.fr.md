# Guide de l'utilisateur de RookStudio

Ce guide décrit chaque page, chaque réglage et chaque fichier de RookStudio : des moteurs qui jouent des tournois,
et l'étude des parties (bases de parties, notation, arbre d'ouvertures, répertoires, Lichess et un assistant local).
Le [README](../README.md) dit ce qu'est le programme, où le télécharger et comment le compiler. Dans le programme, F1
ouvre ce guide à côté de la page, à la section de ce qui est sous la souris, dans la langue de l'interface (voir
[Aide dans le programme](#aide-dans-le-programme)).

## Démarrage rapide
<!-- en: quick-start 92353f2c -->

### Étudier vos parties
<!-- en: studying-your-games 9a78e41c -->

1. **Une base.** Dans la barre, *Bases*, puis *Nouvelle base*, nommée sur place, et *Importer un fichier…* : un
   fichier PGN, ou un fichier `.zst`, `.gz` ou `.zip` qui en contient un (un fichier déposé sur la page fait de
   même). Les parties arrivent en arrière-plan, puis l'arbre d'ouvertures de la base est construit.
2. **Une partie.** Un clic sur une partie de la liste la montre à côté ; Entrée ou un double clic l'ouvre sur
   l'*Échiquier*. Ctrl+O y ouvre un fichier PGN, Ctrl+V colle une partie ou un FEN.
3. **Un moteur.** L'analyse a besoin d'un moteur : avec une bibliothèque vide, l'onglet *Analyse* propose de
   télécharger Gaia en un clic (voir [Moteurs populaires](#moteurs-populaires)). A lance et arrête l'analyse de la
   position, G analyse toute la partie (Alt+A et Alt+G sur l'Échiquier d'étude).
4. **Vos notes.** Entrée écrit un commentaire après le coup, `!` et `?` posent des symboles, un coup autre que celui de
   la partie commence une variante, le bouton droit dessine des flèches et des cases ; Ctrl+S enregistre la partie dans
   sa base.

### Votre premier tournoi
<!-- en: your-first-tournament 75e9a891 -->

1. **Moteurs.** Dans la barre de gauche, *Moteurs*, puis *Ajouter…* et choisissez le programme d'un moteur (un
   exécutable UCI ou WinBoard) : il est lancé une fois pour lire son nom et ses options. *Importer…* > *Une liste de
   moteurs…* reprend les moteurs d'un autre programme (cutechess, Banksia, Arena, ChessGUI), *Importer…* > *Tous les
   moteurs d'un dossier…* tous les programmes d'un dossier. *Vérifier* dit si un moteur fonctionne.
2. **Nouveau tournoi.** *Tournois* > *Nouveau tournoi*. Choisissez un *Format* dans sa liste (*Toutes rondes*,
   *Gauntlet*…) et une *Cadence* (*10+0.1* pour un premier essai), et laissez les autres lignes telles quelles.
3. **Participants.** Double-cliquez sur des moteurs dans la *Bibliothèque*, à côté des participants, ou
   sélectionnez-en plusieurs et appuyez sur Entrée.
4. **Lancer.** Le tournoi s'ouvre dans son espace de travail : *Vue d'ensemble* pour le classement et le temps
   restant, *Direct* pour les parties en cours.

Le résumé, à droite de la configuration, indique combien de parties seront jouées et combien de temps elles
prendront, et ce qui n'irait pas (un programme introuvable, trop de threads, un livre manquant), chaque fois avec un
bouton qui le corrige.

### Tester une nouvelle version d'un moteur
<!-- en: testing-a-new-version-of-an-engine 300dc828 -->

1. Ajoutez les deux versions à la bibliothèque.
2. *Nouveau tournoi*, *Format* : *SPRT gain [0, 3]* (la nouvelle version gagne-t-elle ?) ou *SPRT non-régression
   [-5, 0]* (n'est-elle pas plus faible ?).
3. Choisissez la nouvelle version comme **A** et l'ancienne comme **B**, une cadence courte (*10+0.1*) et, dans
   *Ouvertures*, un livre de positions équilibrées (EPD), puis **Lancer**.

Le match s'arrête de lui-même dès que le SPRT tranche : H1 acceptée (A est plus fort, au sens des bornes) ou H0
acceptée (il ne l'est pas). La *Vue d'ensemble* montre l'Elo, le LLR et ses bornes au fil des parties. La
configuration est gardée : la prochaine fois, choisissez la version suivante comme A, puis **Lancer**, ou cliquez sur
*Relancer avec…* sur le match terminé.

### Pour aller plus loin
<!-- en: where-to-go-next d21be582 -->

- [Nouveau tournoi](#nouveau-tournoi) : chaque réglage, et des [conseils](#conseils-pour-les-réglages) pour les
  choisir ;
- [Un tournoi en cours](#un-tournoi-en-cours) : ce que montrent les onglets, la pause, la modification d'un tournoi
  pendant qu'il se joue ;
- [Classements](#classements) : une seule liste de classement sur toutes les parties jouées ;
- [Bases](#bases), [l'Échiquier d'étude](#léchiquier-détude), [la page Ouvertures](#la-page-ouvertures), [la page
  Lichess](#la-page-lichess) et [l'assistant](#lassistant) pour vos propres parties ;
- [Vues](#vues) : les pages de la barre, comme vous les voulez ;
- [Diffusion](#diffusion) : les parties en direct sur une page web, dans TLCV ou sur lichess ;
- [Dépannage](#dépannage) quand quelque chose ne va pas, et le [Glossaire](#glossaire) pour les mots des testeurs.

## La fenêtre
<!-- en: the-window 3a5230d4 -->

### Les pages
<!-- en: the-pages ea448d7c -->

Une barre de navigation, à gauche, mène aux pages de la [vue](#vues) affichée, dans son ordre :

| Page | Contenu |
|---|---|
| Accueil | La partie à reprendre, ce qu'on peut lancer, les parties récentes, vos bases, Lichess et ce qui tourne : des cartes des pages de la vue (voir [La page Accueil](#la-page-accueil)) |
| Tournois | Ce qui tourne et ce qui demande une action, la file d'attente, les derniers tournois terminés, tous les tournois du profil, *Nouveau tournoi* |
| Échiquier | Une partie ou une position venue de n'importe où, analysée par un moteur de la bibliothèque ; dans une vue pour l'étude, la notation écrite sur place (voir [L'Échiquier d'étude](#léchiquier-détude)) |
| Bases | Vos bases de parties : l'import, la liste des parties, les recherches, les thèmes des parties, les textes d'une base, les tableaux croisés de ses tournois, les dossiers des joueurs et la liste de la FIDE |
| Ouvertures | Vos répertoires, leur couverture et leurs lacunes |
| Entraînement | La révision du jour, les problèmes de Lichess, vos erreurs en exercices, deviner les coups, les finales contre les tables, les mats, la vision de l'échiquier (voir [La page Entraînement](#la-page-entraînement)) |
| Jouer | Une partie contre un moteur de la bibliothèque ou un adversaire qui joue comme un humain, à la force que vous choisissez, avec ses ouvertures, une cadence, les règles des échecs ou celles d'une variante ; votre propre tournoi entre moteurs ; et vos parties sur Lichess, toutes jouées sur la page Échiquier (voir [La page Jouer](#la-page-jouer)) |
| Lichess | Votre compte Lichess, les parties d'un joueur, les diffusions officielles, ce que l'analyse peut demander à Lichess |
| Moteurs | La bibliothèque de moteurs : options, vérifications, groupes, Elo de référence, import des listes d'autres programmes, les moteurs populaires |
| Livres | La bibliothèque de livres d'ouvertures, et les ouvertures de chaque livre avec ce qui ne va pas chez elles |
| Suites | Les suites de tests (STS, WAC, ERET…) : des moteurs face aux positions d'un fichier EPD |
| Classements | Une seule liste de classement sur toutes les parties de tous les tournois |
| Journal | La sortie de fastchess lui-même et les messages du programme, et *Signaler un problème…* |
| Réglages | Langue, thème, taille de l'interface, notifications, apparence des échiquiers, vues, assistant, dossiers du profil et des tournois, machines distantes, jeton lichess, version, manière de dessiner la fenêtre : d'abord les sections des pages de la vue, les autres sous *Autres réglages* |

Un clic sur le logo en haut de la barre la replie, pour plus de place : il reste une bande étroite avec un petit logo,
et la page prend la largeur rendue. Un clic sur la bande la déplie. <kbd>Ctrl</kbd>+<kbd>B</kbd> fait l'un et l'autre,
et Ctrl+K propose *Replier la barre de navigation* ou *Déplier la barre de navigation*. Repliée, les pages
s'atteignent toujours par leurs touches et Ctrl+K, et un point sous le petit logo indique que tourne quelque chose que
montrent les boutons de la barre (l'analyse de l'Échiquier, les parties des tournois) : son infobulle dit quoi. La barre
reste comme vous l'avez laissée au lancement suivant, dans toutes les vues ; le grand écran n'a pas de barre.

### Vues
<!-- en: views 9c72e404 -->

Une vue est un ensemble de pages à vous : jusqu'à trois, chacune avec son nom, son icône et sa couleur, et on passe de
l'une à l'autre en haut de la barre. Chaque vue y a une pastille, pleine pour la vue affichée, et le nom de la vue
affichée est écrit en dessous ; un clic sur une pastille, ou Ctrl+1 à Ctrl+3, affiche cette vue, à la page où elle
était. Avec une seule vue, le sélecteur disparaît.

Le premier démarrage en propose trois : *Tests* (Tournois, Moteurs, Livres, Échiquier, Suites, Classements, Journal),
*Étude* (Accueil, Échiquier, Bases, Ouvertures, Entraînement, Jouer, Lichess, Moteurs) et *Tout* (toutes les pages).
Réglages est dans chaque vue. Une page qui arrive avec une nouvelle version n'est pas ajoutée d'elle-même à une vue que
vous avez : la page Accueil la propose une fois (voir [La page Entraînement](#la-page-entraînement) et [La page
Jouer](#la-page-jouer)).

*Modifier les vues* ouvre l'éditeur des vues à la place de la page : *Réglages* > *Vues*, ⋯ sous le sélecteur, un clic
droit sur une pastille (l'éditeur s'ouvre sur sa vue), ou *Modifier les vues…* dans Ctrl+K. On y trouve :

- les vues, dans l'ordre de Ctrl+1 à Ctrl+3 (*Monter*, *Descendre*), *Nouvelle vue* (trois au plus) et *Supprimer
  cette vue* ;
- la vue choisie : son nom (court : il s'écrit sous le sélecteur), son icône parmi douze, sa couleur parmi six ;
- son Échiquier : *Pour l'étude* (la notation écrite sur place, les flèches et les cases, les onglets Arbre,
  Références et Questions : voir [L'Échiquier d'étude](#léchiquier-détude)) ou *Pour l'analyse des moteurs*
  (l'Échiquier des testeurs de moteurs, tel qu'il était) ;
- ses pages, cochées, dans l'ordre de la barre (↑ et ↓ à côté de chacune la déplacent ; Réglages reste en dernier) ;
  une page peut être dans plusieurs vues, et *aussi : …* nomme les autres ;
- la barre, telle qu'elle sera.

Tout s'affiche aussitôt dans la barre. Ctrl+Z annule chaque modification tant que l'éditeur est ouvert, Entrée garde
les modifications, Échap laisse les vues comme elles étaient. *Rétablir les vues proposées* ramène les trois du premier
démarrage.

Ctrl+K liste chaque page avec la vue dans laquelle elle s'ouvre : choisir une page d'une autre vue passe à celle-ci.
Une page qu'aucune vue ne contient (un avis peut y mener) s'ouvre dans la vue affichée, avec *L'ajouter à …*.

### Le premier démarrage
<!-- en: the-first-start 18171dec -->

Au premier démarrage, RookStudio demande :

- la langue de l'interface ;
- ce que vous voulez faire : les vues proposées, chacune cochée ou non (*Tests*, *Étude*, *Tout*), et laquelle s'affiche
  en premier ;
- quand un profil fastchess-gui est sur la machine, s'il faut le copier : ses moteurs, ses livres, ses tournois et ses
  réglages. fastchess-gui reste tel quel et peut continuer à tourner à côté ; *Démarrer sans* n'y touche pas.

Tout peut se changer plus tard dans *Réglages* > *Vues*.

### Aide dans le programme
<!-- en: help-in-the-program c08dbff5 -->

- **Infobulles.** Laissez la souris sur un contrôle pour voir ce qu'il fait. L'infobulle d'un contrôle que ce guide
  explique plus en détail se termine par *F1 : en savoir plus dans le guide*.
- **F1** ouvre ce guide dans un panneau à droite de la page, à la section de ce qui est sous la souris (une ligne de
  la configuration, une carte de la page Tournois, un onglet, une colonne du classement) ; sans rien sous la souris,
  à la section du dernier panneau cliqué, sinon de la page. Le **?** rond à côté du titre d'une page ouvre la section
  de la page. F1 de nouveau, ou Échap dans le panneau, le ferme.
- **Le panneau du guide** montre une section avec ses sous-sections, et la page à côté continue de fonctionner : on
  lit l'explication tout en changeant le réglage. Son en-tête a *Retour* et *Avancer* (aussi Alt+Gauche et
  Alt+Droite, ou les boutons latéraux de la souris), *Sommaire* (toutes les sections), le champ de recherche (Ctrl+F
  dans le panneau) et *Ouvrir dans le navigateur* (ce guide sur GitHub, pour la version qui tourne). La recherche
  trouve chaque mot tapé, dans n'importe quel ordre, sans tenir compte de la casse ni des accents ; les titres
  viennent en premier, et les correspondances sont surlignées. Les liens vers d'autres sections s'ouvrent dans le
  panneau, les liens vers des pages web dans le navigateur, et un bloc de code a *Copier*. Faites glisser le bord
  gauche du panneau pour l'élargir ; sa largeur est gardée.
- **Langues.** Le guide est intégré au programme, dans chaque langue de l'interface, et suit la version qui tourne ;
  rien n'est récupéré sur le réseau. Une section dont la traduction manque ou est plus ancienne que le texte anglais
  est montrée en anglais, avec une ligne qui le dit. Les archives des versions le contiennent aussi (`guide.md`, et
  `guide.<language>.md` pour chaque traduction).
- **Ctrl+K**, la palette de commandes, trouve les sections du guide par leurs titres (*Guide : …*), et *Rechercher
  « … » dans le guide* y cherche ce qui a été tapé.
- **Messages.** Un problème que le programme signale nomme le moteur, le fichier ou la ressource, avec sa correction
  sur place ; un **?** à côté ouvre son entrée dans [Dépannage](#dépannage).
- **Premiers pas.** Jusqu'au lancement d'un premier tournoi, la page Tournois montre les étapes du
  [Démarrage rapide](#démarrage-rapide), chacune avec son bouton, cochée une fois faite ; *Masquer* les range.
- [Signale un problème](#signaler-un-problème) quand le programme ne fait pas ce qu'il devrait.

### La palette de commandes
<!-- en: the-command-palette 14590459 -->

**Ctrl+K** ouvre la palette de commandes : les pages et les onglets, les moteurs de la bibliothèque (elle ouvre leur
fiche), les livres, les tournois de la page Tournois, les sections du guide, et les actions possibles sur le moment
(*Pause*, *Reprendre*, *Tout mettre en pause*, *Arrêter*, *Lancer*, *Mettre en file d'attente*, *Relancer … avec…*,
les entrées d'*Importer…*, *Vérifier ceux qui ne l'ont pas été*, *Exporter pour une liste de classement…*, *Copier* le
classement, *Copier la version*, *Signaler un problème…*, les couleurs d'échiquier et les jeux de pièces, les sons des
coups activés ou non…). La casse ne compte pas et les lettres tapées n'ont pas besoin de se suivre (« lc » trouve
*Liste de classement*) ; les noms qui commencent par elles, ou par un mot qui commence par elles, viennent en premier.
Haut et Bas choisissent, Entrée exécute, Échap ferme ; Ctrl+K n'agit pas pendant la saisie dans un champ de texte.

### Langue, thème et taille
<!-- en: language-theme-and-size 954fe416 -->

L'interface est en anglais, français, allemand, espagnol, italien, portugais du Brésil, russe ou chinois simplifié.
Au démarrage, elle suit la première langue préférée du système (l'anglais quand il n'y a pas de traduction pour
elle) ; on peut l'imposer dans **Réglages**. Le chinois utilise une police du système : Microsoft YaHei sous Windows,
Noto Sans CJK ou WenQuanYi sous Linux. Le thème est clair, à moins que le thème sombre, ou celui du système, ne soit
sélectionné dans **Réglages**.

Les traductions espagnole, italienne, portugaise, russe et chinoise sont nouvelles : les corrections des joueurs qui
parlent ces langues sont les bienvenues. Celles de l'interface sont de simples fichiers `.po` dans `gui/i18n`, que
Poedit et ses semblables ouvrent ; celles de ce guide sont `docs/guide.<language>.md`.

Les pages occupent toute la fenêtre, quelle que soit sa taille : les échiquiers de l'onglet Direct grandissent avec
elle, le formulaire de nouveau tournoi se partage en deux colonnes dans une fenêtre large, et la liste des pages
Moteurs, Livres et Classements s'élargit quand on fait glisser son bord droit. Tout (texte, boutons, échiquiers) peut
aussi être agrandi ou réduit, de 80 à 250 % : **Réglages** > Taille de l'interface, ou Ctrl + molette de la souris,
Ctrl + et Ctrl -, et Ctrl 0 pour revenir à 100 %. F11 met la fenêtre en plein écran, et l'en sort.

Un badge sur l'onglet *Direct* et sur le bouton *Tournois* donne le nombre de parties en cours. Un champ numérique
accepte le calcul : `40*60`, `15+10`, avec `+ - * /` et les parenthèses, calculé sur Entrée ou quand on quitte le
champ ; Échap rend au champ sa valeur.

### Les échiquiers et leurs boutons
<!-- en: boards-and-their-buttons 1ed997f4 -->

Sous chaque échiquier qui montre une partie (le rejeu de l'onglet *Parties*, la partie mise en avant dans *Direct*,
un échiquier détaché, la page Échiquier), une rangée de petits boutons va à la position de départ, au coup précédent,
au coup suivant et au dernier, et retourne l'échiquier ; leurs infobulles donnent les touches, qui font de même : ← →
Origine Fin, et F pour retourner. Ceux qui préfèrent les touches masquent les boutons avec **Réglages** >
*Apparence* > *Boutons de navigation sous les échiquiers*, un clic droit dessus, ou la palette de commandes
(*Masquer les boutons de navigation sous les échiquiers*, et *Afficher…* pour les faire revenir). La molette de la
souris sur une liste de coups fait défiler la liste, jamais les coups. **A** sur n'importe quel échiquier ouvre sa
position sur la page [Échiquier](#échiquier) et l'analyse.

### Version et nouvelles versions
<!-- en: version-and-new-versions 33e764fb -->

La version est dans le titre de la fenêtre et dans **Réglages**, dont *Copier* la met dans le presse-papiers avec le
système, pour un rapport de bug.

RookStudio peut se mettre à jour lui-même. Le premier lancement demande quoi faire des nouvelles versions, et
**Réglages** permet d'en changer :

- *Ne jamais chercher de nouvelle version*, le choix de départ : rien n'est demandé à GitHub ;
- *Me prévenir quand une nouvelle version sort* : au lancement, une fois par jour au plus, la dernière version publiée
  est demandée à GitHub. Quand elle est plus récente, la page d'accueil le dit, avec *Mettre à jour* et sa taille,
  *Nouveautés* (ses notes) et *Masquer* (jusqu'à la version suivante) ;
- *Télécharger les nouvelles versions et les installer à la fermeture* : aucun clic.

*Chercher une nouvelle version*, dans **Réglages** et dans Ctrl+K, demande tout de suite, quel que soit le choix. La
question posée à GitHub ne contient rien sur vous.

*Mettre à jour* télécharge la version en arrière-plan, avec sa progression ; vous pouvez changer de page et continuer à
travailler. Après une coupure, *Reprendre* continue là où le téléchargement s'était arrêté. Le fichier est vérifié avant
d'être décompressé : il doit être celui avec lequel la version de RookStudio a été signée, sinon rien n'est installé.
Ensuite, *Redémarrer maintenant* l'installe, ou fermez simplement RookStudio.

Rien n'est jamais interrompu : un tournoi en cours, la partie du bot de Lichess ou une autre fenêtre de RookStudio
repousse l'installation, et l'avis dit ce qu'elle attend. Pendant vos parties en direct en ligne, rien n'est affiché ni
téléchargé ; un point sur *Réglages* dit qu'une version est disponible.

Seuls les fichiers du programme sont remplacés. Votre profil, vos bases et tout ce que vous avez mis dans le dossier de
RookStudio (le `data` du mode portable, des moteurs, des livres) ne sont pas touchés. La version d'avant est gardée
jusqu'à la mise à jour suivante : *Revenir à la…*, dans **Réglages**, redémarre avec elle. Une installation coupée en
route (le courant, un plantage) se termine au démarrage suivant.

Là où RookStudio ne peut pas se remplacer, il dit pourquoi et propose la *Page de téléchargement* : un dossier protégé
par le système (`C:\Program Files`), ou sur macOS une application restée là où elle a été téléchargée, à déplacer
d'abord dans *Applications*. Un RookStudio construit depuis ses sources, ou installé par un gestionnaire de paquets, se
met à jour comme il a été installé.

### Signaler un problème
<!-- en: reporting-a-problem 9ce2c705 -->

*Signaler un problème…* (dans **Réglages**, sur la page **Journal**, dans la palette de commandes) montre ce qui
partirait avant que rien ne parte : la version, le système (système d'exploitation, processeur, mémoire, carte graphique
et pilote) et les dernières lignes du journal, chacun à cocher ou non, et une image de la fenêtre telle qu'elle était au
moment de votre demande. L'image reste de côté tant que vous ne dites pas *Oui* : faites glisser pour une flèche, un
cercle, une partie à cacher ou la partie à garder, cliquez pour un mot ; ce qui est caché n'est plus dans l'image, et
non sous un rectangle que l'on pourrait soulever, et Ctrl+Z retire la dernière marque.

*Ouvrir le rapport sur GitHub* ouvre un nouveau ticket dans le navigateur, à partir du formulaire de rapport de bug,
déjà rempli. GitHub n'accepte pas d'image venant d'un programme : elle est dans le presse-papiers, et vous la collez
dans le texte (Ctrl+V). Relisez le rapport avant de l'envoyer, retirez ce que vous ne voulez pas montrer (chemins, noms
de moteurs) et dites ce que vous avez fait, ce que vous attendiez et ce qui s'est passé. Le programme n'envoie rien
lui-même. Le message d'un échec au démarrage ouvre le même formulaire, sans image. Les idées vont au même endroit : *New
issue*, *Idea*.

### Taille et position de la fenêtre
<!-- en: window-size-and-place 892d41c4 -->

La fenêtre s'ouvre comme elle a été laissée : sa taille, sa position sur les écrans, agrandie ou non. Quand l'écran
où elle se trouvait a disparu (un moniteur débranché), elle s'ouvre au milieu de l'écran principal ; quand sa taille
ne tient plus dans l'écran (une résolution plus basse), à la taille par défaut. Les panneaux sortis de la fenêtre,
comme un échiquier détaché, reviennent aussi là où ils étaient (`layout.ini`), et dans la fenêtre quand leur écran a
disparu. Wayland ne laisse pas un programme choisir la position de sa fenêtre : là, seuls la taille et l'état agrandi
reviennent.

### Rendu de la fenêtre
<!-- en: drawing-the-window caff7bef -->

La fenêtre est dessinée avec OpenGL 3.2. Là où il n'y en a pas (une machine virtuelle sans accélération 3D, un bureau à
distance, un vieux serveur), le programme la dessine à la place avec le rendu propre à SDL : Direct3D 11 sous Windows,
OpenGL 2.1, ou le processeur seul. Le journal dit lequel, et pourquoi OpenGL n'a pas été utilisé ; **Réglages** > Rendu
le montre aussi, avec le nom de la carte graphique quand OpenGL dessine. *Rendu logiciel* à cet endroit (ou `--software`
sur la ligne de commande, pour un lancement) fait dessiner la fenêtre par le processeur à partir du lancement suivant,
pour un pilote graphique qui échoue ou plante. Il prend plus de temps processeur, ne redessine que ce qui change (et ce
qui bouge, comme les pendules, 15 fois par seconde plutôt que 30 tant que la souris et le clavier sont au repos),
dessine des coins carrés, et les panneaux de l'espace de travail flottent à l'intérieur de la fenêtre principale plutôt
que sur un autre écran. Sous Wayland (et sur macOS), l'image dessinée par le processeur passe tout de même par le pilote
graphique ; s'il n'y en a pas, lancez le programme avec `SDL_VIDEODRIVER=x11`. Quand aucune manière de dessiner ne
fonctionne, un message le dit avant que le programme se termine.

### Apparence
<!-- en: appearance 0cb39a56 -->

**Réglages** > *Apparence* choisit l'aspect de chaque échiquier du programme (la mosaïque en direct et la partie
suivie, les échiquiers détachés, le grand écran, une partie rejouée dans *Parties*, l'onglet *Ouvertures*, les
ouvertures d'un livre), avec, à côté des choix, un petit échiquier qui les montre :

![Réglages > Apparence : l'échiquier brun et les pièces Celtic](screenshots/appearance.png)

- **Échiquier** : les couleurs des cases, pour le thème clair et pour le thème sombre (l'échiquier du thème en usage
  est dessiné). Un préréglage (*Gris bleu*, les couleurs des versions précédentes ; *Brun* ; *Bleu* ; *Vert* ;
  *Gris*), ou *Personnalisé* : un clic sur *Cases claires*, *Cases sombres* ou *Dernier coup* ouvre un sélecteur de
  couleur, et changer une couleur fait de l'échiquier un échiquier personnalisé à partir des couleurs qu'il avait.
  *Dernier coup* est posé sur les deux cases du dernier coup, sa transparence laissant passer la couleur de la case.
- **Pièces** : un jeu intégré au programme (*Cburnett*, celui par défaut ; *Chessnut* ; *Celtic* ; *Fantasy* ;
  *Merida* ; leurs auteurs et leurs licences dans l'infobulle et dans `ATTRIBUTION.md`), ou *Votre propre dossier…* : un
  dossier de 12 images SVG nommées `wK.svg`, `wQ.svg`, `wR.svg`, `wB.svg`, `wN.svg`, `wP.svg` et `bK.svg` … `bP.svg`
  (roi, dame, tour, fou, cavalier, pion, blancs puis noirs). Les images sont dessinées avec nanosvg, comme celles
  intégrées : formes simples, remplissages, contours et dégradés ; ni texte, ni filtres, ni images incorporées. Quand un
  fichier manque, dépasse 1 Mo ou n'est pas une image qui peut être dessinée, la page dit lequel et pourquoi, les pièces
  par défaut sont dessinées en attendant, et *Relire* relit le dossier une fois les fichiers corrigés. La page web de la
  diffusion garde les pièces par défaut.
- **Sons des coups** (désactivés par défaut) : *Un son pour chaque coup* joue un bref claquement à chaque coup de la
  partie suivie, dans *Direct* et sur le grand écran, et un plus lourd pour une prise ; pas pour chaque partie de la
  mosaïque. *Volume*, et *Essayer un coup* / *Essayer une prise* pour les entendre. Les sons sont produits par le
  programme (aucun fichier son) ; le périphérique audio n'est ouvert que lorsqu'ils sont activés, et quand il n'y en a
  pas, le journal dit pourquoi et le programme reste muet. Dans une vue pour l'étude, un tableau des sons et des lieux
  prend sa place (voir [Les sons dans vos parties](#les-sons-dans-vos-parties)).

- **Figurines dans la notation** (activées par défaut) : les coups de la page Échiquier, dans ses coups et dans les
  lignes de son analyse, sont écrits avec les pièces du jeu choisi plus haut (Nf3 devient un cavalier et f3) ;
  désactivées, avec des lettres.
- **Logos** (désactivés par défaut) : *Les logos des moteurs dans Direct et sur le grand écran* dessine le logo de
  chaque moteur, choisi sur sa fiche (voir plus bas), à côté de son nom dans *Direct*, sur ses cartes et sur le grand
  écran ; désactivés, les noms seuls. La page web de la diffusion les montre dans tous les cas.

La palette de commandes propose aussi ces choix (*Couleurs de l'échiquier : Brun*, *Pièces : Celtic*, *Activer les sons
des coups*, *Afficher les logos des moteurs*…). Ils sont gardés dans `settings.json`, dans le profil ; le dossier des
pièces est gardé relatif au dossier du programme en mode portable.

**Logos des moteurs** : la fiche d'un moteur, dans la page **Moteurs**, a *Logo* > *Choisir…*, une image PNG, JPEG ou
SVG de 2 Mo au plus (4096 pixels au plus dans chaque sens), montrée à côté du nom du moteur dans *Direct* et sur le
grand écran quand les *Logos* sont activés (plus haut), et sur la page web de la diffusion. L'image est copiée dans le
dossier `logos` du profil : l'original peut donc être déplacé ou supprimé, et le profil déplacé en entier ; *Retirer*
l'enlève (avec sa copie, à moins qu'un autre moteur ne l'ait). Le logo peut être changé pendant que le moteur joue. Tant
que les logos sont désactivés, la fiche le dit, avec *Afficher les logos*.

### L'affichage et la saisie de l'échiquier
<!-- en: the-boards-display-and-input a1fb9c8e -->

Dans une vue pour l'étude, *Apparence* a les choix propres à l'espace Échecs pour ses échiquiers (l'Échiquier d'étude,
les parties qui s'y jouent, la vitrine d'une liste) ; les échiquiers de l'espace Moteurs gardent leurs coordonnées dans
les cases, et leur saisie :

- **Coordonnées** : *Aucune*, *Dans les cases* (comme avant) ou *Autour de l'échiquier*, les lettres en dessous et les
  chiffres à sa gauche, l'échiquier un peu plus petit pour leur faire place.
- **Barre d'évaluation** : *À côté de l'échiquier* (par défaut) ou *Masquée*. La barre à gauche de l'Échiquier montre le
  score de l'analyse, sinon celui du dernier coup qui en a un ; masquée, sa place revient à l'échiquier, et l'onglet
  Analyse, le graphique et les flèches restent comme ils sont. Un clic droit sur la barre propose *Masquer la barre
  d'évaluation*, et Ctrl+K a *Masquer la barre d'évaluation* et *Afficher la barre d'évaluation* ; juste masquée, une
  ligne sous l'échiquier dit comment la remettre, jusqu'au coup suivant. L'Échiquier de l'espace Moteurs garde sa barre.
- **Coups** : une pièce glisse jusqu'à sa case, *Sans*, *Rapide*, *Normale* (par défaut) ou *Lente* : les coups joués,
  les coups parcourus avec les flèches, ceux de l'adversaire. Une pièce lâchée avec la souris ne glisse pas une seconde
  fois.
- **Saisie** : *Un clic suffit* joue d'un clic sur elle une pièce qui n'a qu'un coup légal, et amène d'un clic sur une
  case la seule pièce qui peut l'atteindre. *Toujours promouvoir en dame* fait une dame d'un pion qui atteint la
  dernière rangée ; Alt maintenue quand il s'y pose propose les autres pièces. Les deux sont désactivés au départ.
- **Échiquier** : trois échiquiers avec un grain à côté des couleurs unies, *Bois clair*, *Noyer* et *Marbre* ; le
  grain est dessiné par le programme, aucune image ne l'accompagne donc.
- **Notation** : les coups dans *La police de l'interface*, *Avec empattements* (une police à empattements du
  système : DejaVu Serif, Noto Serif ou Liberation Serif sous Linux, Georgia ou Times sous Windows et macOS ; sans elle,
  la police de l'interface est utilisée, et la page le dit) ou *Chasse fixe* ; à 90, 100, 115 ou 130 % de la taille de
  l'interface ; et ses pièces en *Figurines* du jeu, avec *Les lettres de l'interface*, ou avec les lettres d'une autre
  langue (anglais K Q R B N, allemand K D T L S, français R D T F C…), pour lire un livre écrit dans cette langue. Le
  PGN garde les lettres anglaises. *Diagrammes* : les petits échiquiers dans la notation, après *Les marqués*, après
  ceux-ci et les moments clés du bilan, ou *Aucun* (voir [Les outils de l'annotateur](#les-outils-de-lannotateur)).
- **Orthographe** : les dictionnaires des langues des commentaires, chacun avec sa taille et sa licence, téléchargés ou
  retirés ici (voir [Les outils de l'annotateur](#les-outils-de-lannotateur)).

Chaque choix se voit aussitôt sur le petit échiquier à côté d'eux et sur la page Échiquier.

### Les sons dans vos parties
<!-- en: sounds-in-your-games 56ad76a2 -->

Dans une vue pour l'étude, *Apparence* > *Sons* remplace la ligne des sons des coups par un tableau. *Les sons dans vos
parties* les active (désactivés au départ), avec leur *Volume* ; puis chaque son est coché là où il s'entend :

- les sons : *Un coup* (un claquement), *Une prise* (plus lourd), *Un échec* (plus sec), *La pendule basse* (deux tics,
  une fois par partie, sous un dixième de votre temps ou dix secondes ; pas avec un temps fixe par coup, ni sans
  pendule) et *La fin de la partie* (deux notes douces qui descendent) ; *Essayer* joue chacun ;
- les lieux : *Direct, grand écran* (la partie suivie, comme avant, et la partie d'une diffusion suivie sur
  l'Échiquier), *Échiquier d'étude* (les coups joués et ceux parcourus en avant ; désactivé au départ), *Contre un
  moteur*, *Sur Lichess* et *Entraînement*.

Un coup joue le plus fort de ses sons qui est coché : la fin, un échec, une prise, un coup. *Un son quand l'analyse
bascule* joue deux notes qui montent quand l'analyse de l'Échiquier d'étude bouge d'un pion ou plus, ou trouve un mat,
pour que vous leviez les yeux à temps ; jamais pendant une partie. Les sons sont produits par le programme ; sans
périphérique audio, le journal dit pourquoi et le programme reste muet. Le microphone qu'écoute une leçon se choisit là
aussi, sur la ligne *Microphone* sous le tableau : voir [Une leçon enregistrée sur
l'échiquier](#une-leçon-enregistrée-sur-léchiquier). La dernière ligne du tableau, elle, dit les coups à voix
haute : voir [Les coups dits à voix haute](#les-coups-dits-à-voix-haute).

### Les coups dits à voix haute
<!-- en: the-moves-said-aloud bad77f5d -->

La voix dit les coups, pour qu'une partie se suive sans regarder l'écran : sur un échiquier électronique, dans une
partie à l'aveugle, depuis l'autre bout de la pièce. Dans *Apparence* > *Sons*, la ligne *Les coups dits à voix
haute* sous le tableau des sons se coche là où elle parle (décochée partout au départ) : *Direct, grand écran*,
*Échiquier d'étude*, *Contre un moteur*, *Sur Lichess* et *Entraînement*. *Les sons dans vos parties* doit être activé ;
la voix suit leur *Volume*, et un coup dit remplace son son. *Essayer* dit un coup comme vous l'entendrez.
<kbd>Ctrl</kbd>+<kbd>K</kbd> *Dire les coups à voix haute* coche ou décoche la ligne du lieu où vous êtes (sur
l'Échiquier pendant une partie contre un moteur : *Contre un moteur*), et active les sons s'ils étaient désactivés.

Un coup est dit comme les joueurs le disent, dans la langue de l'interface : une pièce, sa prise, sa case
(« Cavalier prend e5, échec »), la colonne ou la rangée de la pièce quand deux d'entre elles pourraient y aller (« Tour
un a3 ») ; un pion par sa case seule (« e4 »), par sa colonne quand il prend (« d prend e5 ») ; « Petit roque », « Grand roque » ; une promotion, sa
case puis la pièce (« e8, dame ») ; la prise en passant (« d prend e6, en passant ») ; puis « échec » ou « échec et
mat ». Les lettres des cases sont dites par leur nom : « euh cinq » en français, « ee five » en anglais. Jamais une
évaluation, une menace ou un conseil : seulement ce que montre l'échiquier.

La carte à côté du tableau, *La voix des coups* :

- *La voix* : *Homme* (par défaut) ou *Femme* ; <kbd>Ctrl</kbd>+<kbd>K</kbd> *La voix : homme*, *La voix : femme*.
- *Ce qui est dit* : *Le coup de l'adversaire* (par défaut : le vôtre, vous venez de le jouer) ou *Les coups des
  deux camps*, le vôtre dit quand vous le jouez, pour les parties à l'aveugle.
- *La fin* (cochée) : le résultat et sa raison quand une partie se termine : « Les Noirs abandonnent. Les Blancs
  gagnent. », « Nulle par répétition. »
- *La pendule* (cochée) : votre pendule, dans une partie contre un moteur ou sur Lichess : « Il vous reste une minute »
  quand elle passe sous une minute (dans une partie commencée avec plus), puis « Dix secondes » ; chaque annonce une
  fois, et de nouveau après qu'un incrément a ramené la pendule au-dessus du double. Ces annonces remplacent les deux
  tics de *La pendule basse*.
- *Ce que vous entendrez* : le coup que dit *Essayer*, avec les mots et la voix choisis.
- La langue : celle de l'interface. Quand personne parmi ceux qui parlent une langue n'a encore écouté sa voix, la carte
  le dit à côté de la voix, *pas encore vérifiée à l'oreille*, jusqu'à ce que ce soit fait.

Là où elle parle, chaque lieu seulement quand sa case est cochée :

- *Contre un moteur* (les parties de la page Jouer, celles d'un tournoi aussi) : le coup du moteur dès qu'il est joué,
  avant que vous le jouiez pour le moteur sur un échiquier électronique, dont la carte dit alors ce qui a été dit,
  avec *Redire*. Le vôtre aussi avec *Les coups des deux camps*. La fin, et votre pendule.
- *Sur Lichess* : les coups de votre adversaire (les vôtres aussi avec les deux camps), votre pendule et la fin ; rien
  d'autre, jamais (le fair-play ne change pas).
- *Direct, grand écran* : chaque coup de la partie suivie, à mesure qu'il arrive, dans *Direct*, sur le grand écran, et
  ceux de la partie d'une diffusion suivie sur l'Échiquier.
- *Échiquier d'étude* : les coups joués, et ceux parcourus en avant un par un. Sur l'Échiquier, une suite de coups (une
  flèche maintenue, la molette : un coup moins d'un tiers de seconde après le précédent) ne dit rien, et coupe court
  à la phrase en cours.
- *Entraînement* : les coups de l'adversaire dans les problèmes et les exercices, ceux du moteur dans une partie à
  l'aveugle de la [vision de l'échiquier](#vision-de-léchiquier) ; les vôtres aussi avec les deux camps.

Une phrase s'entend en entier : une nouvelle, pendant qu'une autre est dite, attend sa fin, la plus récente seulement,
pour que la voix n'ait jamais plus d'un coup de retard sur l'échiquier. <kbd>Alt</kbd>+<kbd>S</kbd> sur l'Échiquier
(<kbd>Ctrl</kbd>+<kbd>K</kbd> *Redire le dernier coup*) redit aussitôt le dernier coup de l'échiquier. Quand les coups
sont dits, la carte de la partie le dit (« Ses coups dits à voix haute, une voix d'homme ») avec un lien vers
*Réglages* › *Sons*, et le bandeau du joueur au-dessus de l'échiquier montre les mots dits à côté du coup.

Une partie de l'une des variantes de Lichess (crazyhouse, trois-échecs…) n'est pas dite : ses coups gardent leurs
sons, une pièce parachutée n'ayant pas de mots. Les voix sont livrées avec RookStudio : une voix d'homme et une voix de
femme dans chacune des huit langues de l'interface, faites une fois pour toutes par le projet avec Qwen3-TTS, quelques
mégaoctets en tout. Rien n'est téléchargé, rien ne quitte la machine, rien ne tourne sur la carte graphique. Une voix
est décodée la première fois qu'elle parle, en arrière-plan ; les autres restent telles qu'elles sont venues. Sans
périphérique audio, sans voix pour la langue de l'interface, ou dans une version sans décodeur vidéo, la carte dit
pourquoi, et les coups gardent leurs sons.

### L'échiquier 3D
<!-- en: the-3d-board cc0dd596 -->

**Réglages** > *Apparence* > *Échiquier 3D* > *L'échiquier de la page Échiquier en 3D* dessine l'échiquier de la page
[Échiquier](#échiquier) en trois dimensions, comme la photographie d'un vrai échiquier (désactivé par défaut ; tous
les autres échiquiers restent plats). La carte graphique le calcule par tracé de chemins : l'image s'affine quelques
secondes tant que rien ne bouge, quelques millisecondes de la carte à chaque image, puis la carte se repose ; pendant
que l'échiquier tourne, une image plus grossière la remplace. Le petit échiquier d'*Apparence* est alors dessiné en 3D
lui aussi, pour que les choix à côté se voient à mesure qu'ils changent :

- l'éclairage, comme les photographes éclairent une nature morte : *Studio*, *Low key*, *High key*, *Salle
  d'exposition*, *Lumière de fenêtre*, *Heure dorée* ou *Salle de tournoi* ;
- *Exposition* : plus clair ou plus sombre que l'éclairage ne le rend, en diaphs, chacun doublant ou divisant par deux
  la lumière ;
- *Qualité* : les échantillons dont l'image est faite avant de se reposer, 512 par défaut ; moins ménage la puce
  graphique d'un processeur pendant les tournois ;
- *Vernis*, d'un bois ciré et mat à une couche où se reflètent les lumières, et *Brillance*, du satiné au miroir ;
- *Défaut* remet l'exposition, la qualité, le vernis et la brillance comme ils étaient ; l'éclairage reste.

Ce que montre l'échiquier plat y est : la barre d'évaluation, le dernier coup, la pièce prise en main et où elle peut
aller, un roi en échec, les flèches de l'analyse, qui se voient en transparence à travers les pièces, la réponse
qu'attendait le moteur qui a joué le coup en pointillés, le jugement du coup en pastille au-dessus de sa case, et le
cadre d'une ligne montrée à la place de la partie. Un clic gauche choisit une case comme sur l'échiquier plat, sur une
pièce ou sur l'échiquier derrière elle, et une pièce peut être glissée, son fantôme suivant le pointeur (voir
[Échiquier](#échiquier)). Le bouton droit maintenu pendant que la souris bouge fait tourner autour de l'échiquier (un
clic droit sans bouger lâche toujours la pièce prise en main), la molette rapproche, et un clic de la molette ramène la
vue ; retourner l'échiquier (F) fait faire un demi-tour à la caméra.

L'échiquier 3D demande OpenGL 3.3. Là où la fenêtre est dessinée sans lui (le rendu logiciel de
[Rendu de la fenêtre](#rendu-de-la-fenêtre), certaines machines virtuelles et certains bureaux à distance), les
échiquiers restent plats et *Apparence* dit pourquoi. Les pièces sont les Staunton-Pieces de clarkerubber, sous
licence MIT ; *Apparence* donne le lien vers elles.

## Raccourcis clavier
<!-- en: keyboard-shortcuts 5d80bbb4 -->

Ce sont les touches d'origine ; dans une vue pour l'étude, *Réglages* > *Touches* les change (voir [Vos touches, et les
réglages aux valeurs d'origine](#vos-touches-et-les-réglages-aux-valeurs-dorigine)).

| Touches | Où | Ce qu'elles font |
|---|---|---|
| <kbd>Ctrl</kbd>+<kbd>K</kbd> | Partout | La palette de commandes |
| <kbd>Ctrl</kbd>+<kbd>1</kbd>, <kbd>Ctrl</kbd>+<kbd>2</kbd>, <kbd>Ctrl</kbd>+<kbd>3</kbd> | Partout | Afficher la première, la deuxième, la troisième vue |
| <kbd>Ctrl</kbd>+<kbd>B</kbd> | Partout | Replier la barre de navigation ; une seconde fois : la déplier |
| <kbd>F1</kbd> | Partout | Ce guide, à la section de ce qui est sous la souris ; une seconde fois : le ferme |
| <kbd>F11</kbd> | Partout | Plein écran, et retour (la fenêtre propre d'un échiquier détaché quand elle a le clavier) |
| <kbd>Ctrl</kbd>+molette, <kbd>Ctrl</kbd>+<kbd>+</kbd>, <kbd>Ctrl</kbd>+<kbd>-</kbd> | Partout | Taille de l'interface ; <kbd>Ctrl</kbd>+<kbd>0</kbd> : retour à 100 % |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | Un champ numérique | Calculer la valeur ; rendre au champ sa valeur |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Le panneau du guide | Retour, avancer |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | Le panneau du guide | Rechercher dans le guide |
| <kbd>Échap</kbd> | Le panneau du guide | Le fermer |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Page préc.</kbd> <kbd>Page suiv.</kbd> | La palette de commandes | Choisir |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La palette de commandes | Exécuter, fermer |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Origine</kbd> <kbd>Fin</kbd> | Un échiquier qui montre une partie | Coup précédent, coup suivant, départ, dernier coup |
| <kbd>F</kbd> | Un échiquier | Le retourner |
| <kbd>A</kbd> | Un échiquier | Ouvrir la position sur la page Échiquier et l'analyser ; sur la page Échiquier : lancer ou arrêter l'analyse |
| <kbd>Fin</kbd> | La partie mise en avant dans *Direct* | Revenir au coup en cours |
| <kbd>Ctrl</kbd>+<kbd>V</kbd> | La page Échiquier | Coller un FEN, une ligne EPD, un PGN ou une liste de coups |
| <kbd>G</kbd> | La page Échiquier | Analyser la partie, passe après passe ; une seconde fois : l'arrêter |
| <kbd>X</kbd> | La page Échiquier | Afficher ou masquer la menace |
| <kbd>Alt</kbd>+<kbd>P</kbd> | L'Échiquier d'étude | Garder le premier moteur sur la position affichée ; une seconde fois : il suit l'échiquier (dans une arène Lichess : la pause de l'arène) |
| <kbd>Alt</kbd>+<kbd>E</kbd> | L'Échiquier d'étude | Chaque coup légal pesé par le premier moteur ; une seconde fois : le tableau fermé |
| <kbd>Alt</kbd>+<kbd>S</kbd> | L'Échiquier d'étude | Redire le dernier coup (voir [Les coups dits à voix haute](#les-coups-dits-à-voix-haute)) |
| <kbd>N</kbd>, <kbd>Maj</kbd>+<kbd>N</kbd> | La page Échiquier | Le coup suivant, le coup précédent marqué par l'analyse |
| <kbd>↓</kbd>, <kbd>↑</kbd> | L'Échiquier d'étude | Entrer dans la variante du coup suivant (une seconde fois : la suivante), en ressortir |
| <kbd>Ctrl</kbd>+<kbd>G</kbd> | L'Échiquier d'étude | Aller à un coup par son numéro |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | L'Échiquier d'étude | Chercher un coup ou un mot des commentaires ; <kbd>Entrée</kbd>, <kbd>Maj</kbd>+<kbd>Entrée</kbd> : le suivant, le précédent |
| <kbd>=</kbd> <kbd>+</kbd> <kbd>-</kbd> <kbd>~</kbd> | L'Échiquier d'étude | Le symbole de la position après le coup : `=`, `+=`, `+/-`, `+-` et ceux des Noirs, `~` position peu claire |
| <kbd>Ctrl</kbd>+<kbd>L</kbd> | Un commentaire en cours d'écriture | Un lien : une partie à citer, une page web ou une image ; <kbd>←</kbd> <kbd>→</kbd> de l'un à l'autre |
| <kbd>Alt</kbd>+<kbd>L</kbd> | Un commentaire en cours d'écriture | La langue suivante du commentaire ; sur la dernière : l'anglais, sinon la liste des langues |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La liste des langues d'un commentaire | Choisir une langue ; l'ajouter (ou le code tapé) ; retour au commentaire |
| <kbd>Échap</kbd> | La page Échiquier | Rétablir la partie après qu'une ligne a été montrée ; reposer la pièce prise en main ; une partie suivie depuis une mosaïque : retour à la mosaïque |
| <kbd>Ctrl</kbd>+<kbd>O</kbd>, <kbd>Ctrl</kbd>+<kbd>N</kbd> | Une vue pour l'étude | Ouvrir un fichier PGN sur la page Échiquier ; y commencer une nouvelle partie (sur la page Bases, une base choisie : un nouveau texte de celle-ci) |
| <kbd>Ctrl</kbd>+<kbd>Tab</kbd>, <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>Tab</kbd> | Une vue pour l'étude | Les parties récentes ; relâcher Ctrl ouvre celle choisie |
| <kbd>Entrée</kbd> | La page Accueil | Reprendre la partie sur l'échiquier ; avec votre propre tournoi en attente : sa carte sur la page Jouer |
| Une lettre d'un coup | L'Échiquier d'étude | Taper le coup : les coups légaux qui commencent ainsi sont proposés, dans les lettres de la langue de l'interface ou dans les lettres anglaises ; <kbd>↑</kbd> <kbd>↓</kbd> choisissent, Entrée le joue |
| <kbd>@</kbd>, la lettre d'une pièce puis <kbd>@</kbd> | Une partie en crazyhouse sur l'Échiquier | Taper un parachutage : `@d6` un pion, `N@d4` un cavalier, dans les lettres de l'interface aussi (C@d4 en français) |
| Un chiffre | L'Échiquier d'étude | Le champ de saisie, pour un temps de pendule après le coup (`1:12`, `+3:40`) ou le résultat (`1-0`, `0-1`, `1/2`) |
| <kbd>Tab</kbd> | Le champ de saisie, *Pas un coup légal ici* | Garder le coup tel qu'écrit, à la fin d'une ligne : il reste en attente en orange, à réparer |
| <kbd>Entrée</kbd>, <kbd>1</kbd> … <kbd>4</kbd>, <kbd>Échap</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Le panneau de réparation des coups en attente | Prendre le coup choisi ; en choisir un ; les laisser en attente ; reprendre la réparation |
| <kbd>Entrée</kbd>, <kbd>Maj</kbd>+<kbd>Entrée</kbd> | L'Échiquier d'étude | Un commentaire après le coup, avant lui |
| <kbd>!</kbd> <kbd>?</kbd> | L'Échiquier d'étude | Le symbole du coup ; deux signes à la suite : `!!`, `??`, `!?`, `?!` |
| <kbd>Suppr</kbd> | L'Échiquier d'étude | Supprimer les coups à partir de celui affiché |
| <kbd>Alt</kbd>+<kbd>↑</kbd> | L'Échiquier d'étude | Remonter la variante, jusqu'à la ligne principale |
| <kbd>Alt</kbd>+<kbd>V</kbd>, <kbd>Alt</kbd>+<kbd>Maj</kbd>+<kbd>V</kbd> | L'Échiquier d'étude | Replier ou déplier la variante où vous êtes ; replier toutes les variantes sauf la ligne où vous êtes |
| <kbd>Ctrl</kbd>+<kbd>D</kbd> | L'Échiquier d'étude | Marquer un diagramme après le coup affiché ; une seconde fois : le retirer |
| <kbd>Alt</kbd>+<kbd>0</kbd> | L'Échiquier d'étude | Un coup nul : le camp au trait passe |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Ctrl</kbd>+<kbd>Y</kbd> | L'Échiquier d'étude | Annuler, rétablir |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>S</kbd> | L'Échiquier d'étude | Enregistrer la partie ; en enregistrer une copie ailleurs |
| <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | L'Échiquier d'étude | La partie précédente, la suivante de la liste d'où elle vient |
| <kbd>Ctrl</kbd>+<kbd>Entrée</kbd>, <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | La partie d'un événement sur l'Échiquier d'étude | L'enregistrer et ouvrir la suivante à saisir ; la partie précédente, la suivante, dans l'ordre des rondes et des échiquiers |
| <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>C</kbd> | L'Échiquier d'étude | Le diagramme de la position dans le presse-papiers, en image |
| <kbd>Alt</kbd>+<kbd>H</kbd> | L'Échiquier d'étude | Déplier les en-têtes de la partie (pendant un exercice ou une partie contre un moteur : l'indice suivant) |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | L'Échiquier d'étude | Les onglets Notation, Analyse, Arbre, Références, Questions et Finales |
| <kbd>Alt</kbd>+<kbd>C</kbd> | L'Échiquier d'étude | L'assistant commente le coup |
| <kbd>Alt</kbd>+<kbd>C</kbd> | Pendant l'enregistrement d'une leçon | Un nouveau chapitre ; <kbd>Entrée</kbd> garde son titre, <kbd>Échap</kbd> son nom par défaut |
| <kbd>Alt</kbd>+<kbd>O</kbd>, puis <kbd>1</kbd> … <kbd>8</kbd> | L'Échiquier d'étude | La barre des calques ; chaque calque activé ou désactivé |
| <kbd>Alt</kbd>+<kbd>L</kbd> | L'Échiquier d'étude | Des parties comme celle-ci, à la place des onglets ; une seconde fois, ou Échap : les onglets |
| <kbd>Espace</kbd> | L'Échiquier d'étude | Rejouer la partie automatiquement ; une seconde fois : arrêter (une vidéo ou une leçon à côté de la partie : la lire ou la mettre en pause) |
| <kbd>Espace</kbd>, <kbd>Maj</kbd>+<kbd>←</kbd>, <kbd>Maj</kbd>+<kbd>→</kbd> | Une vidéo ou une leçon à côté de la partie | Lecture ou pause ; dix secondes en arrière, en avant |
| <kbd>→</kbd> | Une vidéo synchronisée avec les coups | Aller au coup suivant et le marquer au temps de la vidéo |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La carte d'une vidéo à joindre | La joindre ; annuler, ou arrêter la copie |
| <kbd>Ctrl</kbd>+<kbd>R</kbd> | L'Échiquier d'étude | Enregistrer une leçon, ou continuer celle de la partie ; une seconde fois : arrêter |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Une leçon rejouée | Le chapitre précédent, le suivant |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La carte d'une leçon | Ouvrir les réglages du son, garder l'enregistrement interrompu, retirer la leçon ; fermer, plus tard, annuler |
| <kbd>Échap</kbd> | L'image d'un commentaire, agrandie | Retour aux coups |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La feuille *Fusionner une partie…* | Choisir une partie ; fusionner ; retour aux coups (pendant la fusion : annuler) |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>F3</kbd>, <kbd>Maj</kbd>+<kbd>F3</kbd>, <kbd>Échap</kbd> | Deux parties comparées | Parcourir la colonne choisie ; la différence suivante, la précédente ; A de retour, puis la fin de la comparaison |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La feuille *Annoter avec les parties antérieures…* | Tout écrire ; retour aux coups (pendant la lecture des parties : annuler) |
| <kbd>Espace</kbd>, <kbd>→</kbd>, <kbd>Échap</kbd> | La vitrine d'une liste | Pause, la partie suivante, fin de la vitrine |
| <kbd>Alt</kbd>+<kbd>Entrée</kbd> | La palette de commandes | Une touche à vous pour la commande choisie |
| <kbd>Alt</kbd>+<kbd>Q</kbd> | L'Échiquier d'étude | Pourquoi pas ? Le coup essayé contre celui de la partie, ou le coup de la partie contre le meilleur du bilan |
| <kbd>Espace</kbd>, <kbd>Entrée</kbd>, <kbd>Alt</kbd>+<kbd>Q</kbd>, <kbd>Échap</kbd> | La visite guidée | « Je ne sais pas », le moment suivant, pourquoi pas un autre coup, arrêter |
| <kbd>Alt</kbd>+<kbd>F</kbd>, <kbd>Alt</kbd>+<kbd>A</kbd>, <kbd>Alt</kbd>+<kbd>X</kbd>, <kbd>Alt</kbd>+<kbd>G</kbd>, <kbd>Alt</kbd>+<kbd>N</kbd>, <kbd>Alt</kbd>+<kbd>Maj</kbd>+<kbd>N</kbd> | L'Échiquier d'étude | Ce que font F, A, X, G, N et Maj+N sur l'Échiquier des moteurs (ici, les lettres tapent des coups) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>*</kbd> | L'onglet Arbre | Choisir un coup, le jouer, le marquer dans le répertoire actif |
| <kbd>Alt</kbd>+<kbd>R</kbd> | L'Échiquier d'étude | Mettre la partie dans un répertoire, dans un panneau au-dessus des onglets |
| <kbd>-</kbd> <kbd>+</kbd>, <kbd>Entrée</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Échap</kbd> | Le panneau *Au répertoire* | Un coup de moins ou de plus ; l'ajouter ; le reprendre ; fermer le panneau |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd>, flèches | La feuille *Nouveau répertoire…* | Le créer, ou adopter le répertoire tout fait choisi ; revenir à la page ; choisir un répertoire tout fait |
| <kbd>Ctrl</kbd>+<kbd>Page suiv.</kbd>, <kbd>Ctrl</kbd>+<kbd>Page préc.</kbd> | Un répertoire de la page Ouvertures | L'onglet suivant, le précédent |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Entrée</kbd>, <kbd>I</kbd> | L'arbre d'un répertoire | Choisir une ligne, replier ou déplier sa branche, la montrer sur la page Échiquier, marquer votre coup comme important |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La page Ouvertures | Reprendre la dernière marque d'un coup important, sinon le répertoire qui vient d'être créé |
| <kbd>Tab</kbd>, puis <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Entrée</kbd>, <kbd>Échap</kbd> | *S'entraîner à partir d'ici* | Les touches au panneau : la façon, le nombre de fois, commencer ; les touches rendues à l'arbre |
| <kbd>Entrée</kbd> | L'onglet *Entraînement* d'un répertoire | Commencer l'entraînement sur le répertoire affiché |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>→</kbd> <kbd>←</kbd>, <kbd>Entrée</kbd> | Le catalogue des ouvertures | Choisir une famille ou une variante ; ouvrir la famille, revenir aux familles ; montrer la variante sur la page Échiquier |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Le catalogue des ouvertures | Chercher un nom ou des coups ; retirer les coups ajoutés au répertoire |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espace</kbd>, <kbd>Échap</kbd> | Une séance d'entraînement | L'indice suivant, « Je ne sais pas », arrêter |
| <kbd>Entrée</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Une séance d'entraînement | La position suivante, ou de nouveau après une mauvaise réponse ; retirer un coup ajouté au répertoire |
| <kbd>Entrée</kbd> | La page Entraînement | Tout réviser ; ou lancer les problèmes une fois l'un de leurs choix cliqué |
| <kbd>Entrée</kbd> | Les cours de la page Entraînement | Reprendre le dernier cours en cours |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Échap</kbd> | La question d'un cours | L'indice suivant (celui de l'auteur d'abord), arrêter |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Fin</kbd> | La question d'un cours | Parcourir les coups lus avant elle ; revenir à la question |
| <kbd>Entrée</kbd>, <kbd>←</kbd> <kbd>→</kbd> | La réponse d'un cours | La question suivante ; parcourir la variante de l'annotateur affichée, ou la partie |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd>, <kbd>Suppr</kbd> | Une question en cours d'écriture dans la notation | La garder ; laisser le coup tel qu'il était ; retirer la question (aucun champ en cours d'écriture) |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espace</kbd>, <kbd>Échap</kbd> | Une série de problèmes | L'indice suivant, « Je ne sais pas », arrêter |
| <kbd>Entrée</kbd>, <kbd>→</kbd> | Une série de problèmes | Le problème suivant, ou de nouveau après une mauvaise réponse ; la solution un coup à la fois |
| <kbd>Entrée</kbd>, <kbd>Retour arrière</kbd>, <kbd>Ctrl</kbd>+<kbd>Entrée</kbd> | Calcul, les candidats | Ajouter le coup tapé ; retirer le dernier ; les candidats sont prêts |
| <kbd>Tab</kbd>, <kbd>Maj</kbd>+<kbd>Tab</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Calcul, les lignes | La ligne suivante, la précédente ; le verdict au bout de la ligne |
| <kbd>Maj</kbd> maintenue, <kbd>Ctrl</kbd>+<kbd>Entrée</kbd> | Calcul, les lignes | La position au bout de la ligne active (un appui bref : 2 secondes) ; vérifier |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Échap</kbd> | Calcul | Le moment, puis l'idée ; arrêter (pendant que le moteur vérifie : revenir aux lignes) |
| <kbd>Entrée</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Origine</kbd> | Calcul, le verdict | Un autre exercice ; parcourir la ligne affichée ; revenir à l'exercice |
| <kbd>Entrée</kbd> | La section Collections | Ouvrir la collection choisie |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La page d'une collection | Résoudre ses exercices (seulement les manqués, quand c'est choisi) ; revenir aux collections |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | Le panneau *Tirer des exercices…* | Lancer la recherche en arrière-plan ; fermer le panneau |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espace</kbd>, <kbd>Échap</kbd> | Un exercice de vos erreurs | L'indice suivant, « Je ne sais pas », arrêter |
| <kbd>Entrée</kbd> | Un exercice de vos erreurs | L'exercice suivant, ou de nouveau après une mauvaise réponse |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | Deviner les coups | La partie continue aussitôt après une note ; arrêter |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>P</kbd> | Deviner les coups | L'indice suivant ; une pause pour analyser, de nouveau (ou Échap) : revenir à la question |
| <kbd>Entrée</kbd>, <kbd>Espace</kbd> | Deviner les coups, une réponse qui vaut 0 ou 1 | Un second essai ; montrer le coup de la partie |
| <kbd>Maj</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd> | L'Échiquier qui suit une partie en direct | Deviner son prochain coup, activé ou non |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd> | Les finales de la page Entraînement | Choisir une finale une fois l'une d'elles cliquée ; la jouer |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Échap</kbd> | Une finale contre les tables | Reprendre un coup, l'indice suivant (le bon coup au dernier échelon), arrêter |
| <kbd>Entrée</kbd> | Une finale contre les tables | Après une faute : la reprendre ; à la fin : recommencer, ou la suivante |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | Vision de l'échiquier | Commencer, continuer ; arrêter |
| <kbd>Entrée</kbd> | La page Jouer | Jouer une partie contre le moteur choisi ; télécharger Maia-3 ou Fairy-Stockfish quand la page les propose |
| <kbd>←</kbd> <kbd>→</kbd> | La page Jouer, comme un humain | Le classement de Maia-3, de 50 en 50 |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Entrée</kbd>, <kbd>Échap</kbd> | L'historique de votre classement contre les moteurs | Choisir une partie comptée sur le graphique ; l'ouvrir sur l'Échiquier ; revenir à la page Jouer |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd> | Une partie contre un moteur | Reprendre votre dernier coup ; l'indice suivant |
| <kbd>P</kbd> | Une partie contre un moteur | La mettre en pause, les deux pendules arrêtées ; de nouveau : la reprendre (une partie gardée en pause aussi) |
| <kbd>Alt</kbd>+<kbd>M</kbd> | Une partie contre un moteur | Faire jouer le moteur maintenant, pendant qu'il cherche |
| <kbd>Entrée</kbd> | Une partie contre un moteur | Confirmer *Abandonner…* ; reprendre une partie gardée à la fermeture de RookStudio ; une fois terminée, faire son bilan (avec un objectif : rejouer la position ; une partie de tournoi : la partie suivante) |
| <kbd>↓</kbd> <kbd>↑</kbd>, <kbd>Entrée</kbd> | La fin d'une partie où il vous laissait des tactiques | Choisir une tactique qu'il vous a laissée ; ouvrir sa position sur l'Échiquier |
| <kbd>Échap</kbd>, <kbd>Entrée</kbd> | Un coup retenu par l'avertissement | Réfléchir encore ; le jouer quand même |
| <kbd>Échap</kbd> | Une position jouée avec un objectif | Abandonner l'objectif |
| <kbd>Entrée</kbd> | La page Jouer, votre propre tournoi | Lancer le tournoi proposé ; jouer votre prochaine partie (y revenir, ou la reprendre) |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | Abandonner votre propre tournoi | L'abandonner ; continuer à jouer |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La page Jouer, sur Lichess | Accepter le défi reçu, sinon chercher une partie ; retirer la recherche d'adversaire ou le défi |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | Une partie sur Lichess | Envoyer le coup par correspondance en attente, confirmer *Abandonner…* ; retirer le coup en attente ou joué à l'avance |
| <kbd>Entrée</kbd> | La page Jouer, les tournois de Lichess | Rejoindre l'arène ou le tournoi suisse affiché (la première fois : l'autoriser sur Lichess) |
| <kbd>Alt</kbd>+<kbd>P</kbd> | Partout, dans une arène sur Lichess | Pause dans l'arène, les aides de retour ; une seconde fois : retour dans l'arène |
| Une lettre, puis un chiffre | Les coordonnées, *Où est… ?* | Nommer une case |
| <kbd>Maj</kbd> enfoncée, <kbd>F2</kbd> | À l'aveugle | Les pièces montrées 2 secondes, trois fois par partie ; *Où est… ?* |
| <kbd>N</kbd>, <kbd>n</kbd>, <kbd>-</kbd> | Une ligne lue de tête | La pièce comme l'écrit le FEN (un cavalier blanc, un noir), ou aucune |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd> | Une liste de parties | Parcourir la liste, ouvrir la partie |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>7</kbd> | La liste d'une base | Les onglets Parties, Tournois, Joueurs, Annotateurs, Sources, Équipes et Thèmes |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | Une liste de parties | Classer les parties choisies, sinon celle sous le curseur, dans un de vos thèmes |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | L'Échiquier d'étude | Classer la partie affichée, une partie de vos bases, dans un de vos thèmes |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La boîte de <kbd>Ctrl</kbd>+<kbd>T</kbd> | Choisir un thème ; y classer les parties (dans un nouveau thème quand le nom tapé est nouveau) ; quitter |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd> | L'onglet Thèmes | Choisir un thème ; ouvrir ses parties dans la liste ; rechercher avec lui |
| <kbd>N</kbd>, <kbd>F2</kbd>, <kbd>Suppr</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | L'onglet Thèmes, vos thèmes | Un nouveau thème ; renommer celui choisi ; le retirer (montré d'abord : <kbd>Entrée</kbd> le retire, <kbd>Échap</kbd> le garde) ; le remettre |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>E</kbd>, <kbd>Alt</kbd>+<kbd>↑</kbd> <kbd>Alt</kbd>+<kbd>↓</kbd>, <kbd>Échap</kbd> | Les textes d'une base, sur sa carte | Choisir un texte ; le lire ; le modifier ; le déplacer dans la liste ; n'en choisir aucun |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La carte d'une base | Remettre le texte qui vient d'être supprimé |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Entrée</kbd>, <kbd>Maj</kbd>+<kbd>Entrée</kbd>, <kbd>E</kbd>, <kbd>Échap</kbd> | Un texte lu | Y chercher des mots ; l'occurrence suivante, la précédente ; le modifier ; fermer la recherche, puis le texte |
| <kbd>Ctrl</kbd>+<kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>L</kbd> | Un texte en cours d'écriture | La position de l'Échiquier en diagramme ; un lien vers la partie choisie dans la liste, sinon celle de l'Échiquier |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Échap</kbd> | Un texte en cours d'écriture | L'enregistrer ; annuler ; quitter (avec des modifications : demandé d'abord, <kbd>Entrée</kbd> enregistre et quitte, <kbd>Échap</kbd> continue l'écriture) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | La page Bases | Le panneau de recherche |
| <kbd>Échap</kbd> | La page Bases | Fermer le panneau de recherche, puis la liste |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd>, <kbd>Tab</kbd> | La feuille des parties d'un événement | Créer les parties (<kbd>Ctrl</kbd>+<kbd>Z</kbd> les reprend tant qu'aucune n'a de coups) ; quitter la feuille ; compléter le nom d'un joueur |
| <kbd>Ctrl</kbd>+<kbd>Page suiv.</kbd>, <kbd>Ctrl</kbd>+<kbd>Page préc.</kbd> | Le dossier d'un joueur | L'onglet suivant, le précédent |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | Le dossier d'un joueur | Ses onglets : Vue d'ensemble, Ouvertures, Classement et structures, Son style, Ses coups, Lichess |
| <kbd>Échap</kbd> | Une liste de parties montrée par un dossier | Revenir au dossier |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>D</kbd>, <kbd>Entrée</kbd> | Ses coups (un tableau croisé, un rapport, un dossier) | Choisir la ligne d'un joueur ; son dossier ; lancer l'analyse proposée |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Le dossier d'un joueur | Choisir parmi les homonymes, garder le choix ; l'annuler |
| <kbd>Échap</kbd> | Le dossier d'un joueur | Revenir à la page d'où il a été ouvert |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd> | Les tournois d'une base | Choisir un tournoi, ouvrir son tableau croisé |
| <kbd>M</kbd> | Les tournois d'une base | Les lieux des parties, sur une carte à la place de la liste ; de nouveau : la liste |
| <kbd>Échap</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Le tableau croisé d'un tournoi | Revenir aux tournois ; annuler sa dernière modification de la base |
| <kbd>Alt</kbd>+<kbd>1</kbd>, <kbd>Alt</kbd>+<kbd>2</kbd> | Le tableau croisé d'un tournoi | Les onglets Tableau croisé et Ses coups |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>5</kbd> | Le tableau croisé d'une compétition par équipes | Les onglets Équipes, Matchs, Échiquiers, Joueurs et Ses coups |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Page préc.</kbd> <kbd>Page suiv.</kbd>, <kbd>Entrée</kbd> | Les Équipes et les Matchs d'une compétition par équipes | Choisir une équipe ou une partie ; ouvrir la partie |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>3</kbd> | Le tableau croisé d'une élimination directe | Les onglets Tableau, Joueurs et Ses coups |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Entrée</kbd> | Le tableau d'une élimination directe | Un match de la ronde ; le match d'où viennent ses joueurs ou celui où ils vont ; sa première partie sur la page Échiquier |
| <kbd>Entrée</kbd> | Une fiche FIDE | Demander à Lichess le classement du joueur mois par mois |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Page préc.</kbd> <kbd>Page suiv.</kbd>, <kbd>Origine</kbd> <kbd>Fin</kbd> | La liste FIDE parcourue | Parcourir les joueurs |
| <kbd>Entrée</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Échap</kbd> | La liste FIDE parcourue | La fiche FIDE du joueur ; son dossier ; chercher un nom ; vider le nom, puis revenir |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | L'ECO et l'ouverture remplis, leur aperçu | Écrire dans les en-têtes ; quitter sans rien écrire |
| <kbd>Ctrl</kbd>+<kbd>Page suiv.</kbd>, <kbd>Ctrl</kbd>+<kbd>Page préc.</kbd> | Un rapport d'ouverture | La section suivante, la précédente |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd> | Les coups d'un rapport d'ouverture | Choisir un coup, le jouer sur la page Échiquier |
| <kbd>Échap</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Un rapport d'ouverture | Revenir à la position ; retirer les coups ajoutés au répertoire |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La feuille *Nouveautés* | Le temps ; lancer la recherche ; revenir |
| <kbd>Espace</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Une recherche de nouveautés | La mettre en pause ou la reprendre ; choisir un candidat |
| <kbd>Entrée</kbd>, <kbd>R</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Une recherche de nouveautés | Le candidat sur la page Échiquier, dans le répertoire, cherché plus profondément ; le retirer du répertoire |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | La feuille Export | Enregistrer le fichier (un PDF : l'ouvrir pour l'imprimer) ; revenir à la page |
| <kbd>Ctrl</kbd>+<kbd>P</kbd> | La feuille Export, un PDF | L'ouvrir dans le lecteur du système, pour l'imprimer |
| <kbd>Ctrl</kbd>+<kbd>Page suiv.</kbd>, <kbd>Ctrl</kbd>+<kbd>Page préc.</kbd> | La feuille Export | Le format suivant, le précédent |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Origine</kbd> <kbd>Fin</kbd>, <kbd>F</kbd> | Une page HTML faite par RookStudio | Parcourir les coups ; retourner l'échiquier |
| <kbd>←</kbd> <kbd>→</kbd> | Le grand écran | La partie précédente ou suivante |
| <kbd>+</kbd> <kbd>-</kbd> | Le grand écran | Texte plus grand ou plus petit |
| <kbd>Échap</kbd> | Le grand écran | Le quitter |
| <kbd>Tab</kbd>, flèches, <kbd>Entrée</kbd>, <kbd>Espace</kbd> | Nouveau tournoi | Passer d'une ligne, d'une liste ou d'un bouton à l'autre ; ouvrir une ligne ou une liste |
| <kbd>Ctrl</kbd>+<kbd>↑</kbd>, <kbd>Ctrl</kbd>+<kbd>↓</kbd> | Les participants | Envoyer les participants sélectionnés tout en haut, tout en bas |
| <kbd>Alt</kbd>+<kbd>↑</kbd>, <kbd>Alt</kbd>+<kbd>↓</kbd> | Les participants | Les déplacer d'une place |
| <kbd>Suppr</kbd> | Les participants | Les retirer |
| <kbd>Menu</kbd>, <kbd>Maj</kbd>+<kbd>F10</kbd> | Les participants | Ouvrir le menu du participant (ses propres réglages) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | La bibliothèque de la configuration | Aller à son filtre |
| <kbd>Entrée</kbd> | La bibliothèque de la configuration | Ajouter les moteurs sélectionnés, ou le premier affiché |
| <kbd>Ctrl</kbd>+<kbd>A</kbd> | La bibliothèque de la configuration | Sélectionner tous les moteurs affichés |
| <kbd>Ctrl</kbd>+clic, <kbd>Maj</kbd>+clic | Listes | En sélectionner plusieurs |
| <kbd>Suppr</kbd> | La page Moteurs | Retirer le moteur sélectionné (après confirmation) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Entrée</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Retour arrière</kbd> | L'éditeur d'un livre | Choisir un coup, y entrer ; le long de la ligne ; revenir |
| <kbd>M</kbd>, <kbd>N</kbd>, <kbd>Suppr</kbd>, un nombre puis <kbd>Entrée</kbd>, <kbd>+</kbd> | L'éditeur d'un livre | Le coup choisi principal, jamais joué, retiré avec sa branche ; son poids ; un coup à ajouter |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Échap</kbd> | L'éditeur d'un livre | Écrire le livre ; annuler la dernière modification ; revenir à ses détails |
| <kbd>Entrée</kbd> | La fiche d'un moteur, son bot Lichess prêt | Mettre le bot en ligne |
| <kbd>Entrée</kbd> | La fiche d'un moteur, *Sur lichess.org, pour l'analyse* ouvert | Le proposer à Lichess (la première fois : l'autoriser sur Lichess) ; *Reprendre* le service arrêté |
| <kbd>Entrée</kbd>, <kbd>Échap</kbd> | Faire d'un compte un bot Lichess, son nom tapé | En faire un bot ; annuler |
| <kbd>Entrée</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | La console d'un moteur | Envoyer la ligne ; faire revenir les lignes précédentes |
| <kbd>Ctrl</kbd>+<kbd>C</kbd> | Le mode sans interface | S'arrêter après les parties en cours |

### Vos touches, et les réglages aux valeurs d'origine
<!-- en: your-keys-and-settings-back-to-their-defaults 9478624c -->

Dans une vue pour l'étude, **Réglages** > *Touches* liste les commandes dont la touche peut être changée, selon l'endroit
où elles agissent (*Partout*, *L'Échiquier*, *La liste des parties*, *Pendant l'enregistrement d'une leçon*), avec une
recherche par nom ou par touche. Les touches de *Pendant l'enregistrement d'une leçon* prennent la place de celles de
l'Échiquier pendant qu'une leçon s'enregistre : Alt+C y commence un nouveau chapitre, et commente le coup sur
l'Échiquier le reste du temps. *Modifier* puis une touche la donne à la commande ; Échap laisse la touche comme elle était. Une touche du système (copier,
coller, couper, tout sélectionner, annuler, rétablir, Échap, Entrée, Tab, les flèches) est refusée, de même qu'une
lettre ou un chiffre seul pour l'Échiquier, où il commence un coup tapé : maintenez Alt ou Ctrl avec, ou prenez une
touche de fonction. Quand la touche est déjà celle d'une autre commande, au même endroit ou partout, la page dit
laquelle avant que rien ne change : *La lui prendre*, ou *Annuler*. *Origine* rend à une commande sa touche d'origine,
*Aucune touche* la lui retire. Le tableau ci-dessus est celui des touches d'origine.

Toute commande de Ctrl+K peut aussi recevoir une touche : *Une touche pour une commande de Ctrl+K…* la trouve par
quelques lettres, ou Alt+Entrée dans Ctrl+K sur la commande choisie ; Ctrl+K montre ensuite sa touche. Une telle touche,
sur une page où sa commande ne peut pas agir, le dit en bas de la fenêtre. *Copier la liste* met toutes les touches
dans le presse-papiers, *Enregistrer la liste comme page…* écrit une page à imprimer. Les touches sont gardées dans
`keys.json`, dans le profil.

*Tous les réglages aux valeurs d'origine…* en haut des **Réglages**, *L'apparence aux valeurs d'origine…* et *Toutes
les touches à leur origine…* listent d'abord ce qui change, de quoi à quoi ; rien ne change avant *Revenir aux valeurs
d'origine*. Les moteurs, les bases, les vues et les tournois ne sont jamais touchés. *Rendre les miens* (ou Ctrl+Z sur
la page Réglages) rétablit vos réglages, une fois.

## La page Accueil
<!-- en: the-home-page 2d6b4ff4 -->

La page **Accueil** d'une vue fait des cartes des pages de la vue, ce qui tourne en premier :

- **L'arène** où vous êtes depuis RookStudio, en haut : son nom, votre rang et vos points, le temps restant, *Revenir à
  l'arène* et *Pause* (Alt+P) ; un tournoi suisse que vous avez rejoint, sa ronde (voir [Arènes et tournois
  suisses](#arènes-et-tournois-suisses)).
- **Reprendre là où vous en étiez**, quand la vue contient l'Échiquier : la partie sur l'échiquier à son coup, sur un
  petit échiquier, d'où elle vient (sa base et son numéro, sa place dans un filtre, ou son fichier), ses commentaires,
  et si elle a des modifications pas encore enregistrées. *Reprendre* (Entrée) y revient (tant que votre propre tournoi
  attend, Entrée mène plutôt au tournoi) ; Ctrl+Tab liste les parties récentes.
- Ce qu'on peut lancer, chacun avec sa touche : *Ouvrir un PGN…* (Ctrl+O), *Coller une partie ou un FEN* (Ctrl+V),
  *Nouvelle partie* (Ctrl+N), *Importer dans une base…*, *Jouer contre un moteur* (la page Jouer), *Nouveau tournoi* :
  ceux des pages de la vue.
- Les tournois en cours, comme sur la page Tournois, quand la vue contient Tournois.
- **Récemment** : les parties ouvertes sur l'échiquier, un clic en rouvrant une avec ses modifications.
- **Mes bases** : chacune avec ses parties et l'état de son arbre d'ouvertures, l'import en cours, *+ Importer…*, et
  les tournois lus sans copie (voir [Bases](#bases)).
- **Contre les moteurs** : votre classement contre les moteurs, à partir de 5 parties comptées, à côté des classements
  Lichess quand la carte Lichess les montre, sinon seul ; un clic ouvre son historique (voir [Votre classement contre
  les moteurs](#votre-classement-contre-les-moteurs)).
- **Lichess** : le compte, les parties d'un joueur avec *Synchroniser*, les nouvelles parties comptées si vous l'avez
  choisi, les diffusions en direct (voir [La page Lichess](#la-page-lichess)).
- **En cours** : une partie sur Lichess jouée depuis RookStudio (*Revenir à la partie*) et les défis reçus (voir [Sur
  Lichess](#sur-lichess)), vos propres tournois en attente, où chacun en est, Entrée menant au premier (voir [Votre
  propre tournoi](#votre-propre-tournoi)), votre bot Lichess en ligne et sa partie (voir [Un bot
  Lichess](#un-bot-lichess)), vos moteurs au service de l'échiquier d'analyse de lichess.org (voir [Votre moteur sur
  lichess.org](#votre-moteur-sur-lichessorg)), l'analyse de la partie, celle de la position, un import, l'assistant
  (son téléchargement, son modèle chargé, *Décharger*), une série de problèmes, une séance d'exercices, un cours, un
  exercice de calcul, une partie à deviner, une finale ou un exercice de vision en cours, la recherche d'exercices dans
  une base, et ce que la révision du jour a à revoir, en un seul compte, un clic révisant le tout (voir [La révision du
  jour](#la-révision-du-jour)) ; en dessous, une fois, un niveau d'un succès obtenu aujourd'hui (voir
  [Succès](#succès)).

Le bouton de recherche en haut, ou Ctrl+K, trouve une commande, une partie, une base.

## La page Tournois
<!-- en: the-tournaments-page 24bc6c3a -->

La page **Tournois** est une salle de contrôle : d'abord ce qui tourne et ce qui a besoin de vous, puis le reste.

- **Premiers pas**, jusqu'au lancement d'un premier tournoi : les étapes du [Démarrage rapide](#démarrage-rapide)
  (ajouter des moteurs, préparer un tournoi, le lancer), chacune avec son bouton et cochée une fois faite, et *Lire le
  démarrage rapide*, qui l'ouvre dans le panneau du guide. *Masquer* range la carte.
- **Tout mettre en pause**, à côté d'*Ouvrir un dossier…* et de *Nouveau tournoi*, met en pause les tournois en cours
  (aucune nouvelle paire de parties ne commence, les parties en cours vont jusqu'au bout) et retient la file
  d'attente : aucun tournoi en attente ne commence avant **Tout reprendre**, qui les reprend et laisse la file
  d'attente continuer, aussitôt si un tournoi s'est terminé entre-temps.
- **Cœurs** : les threads matériels de la machine, et ceux que prennent les parties en cours, le reste libre. Une
  partie prend les `Threads` de celui de ses deux moteurs qui en a le plus, puisque les deux moteurs réfléchissent
  chacun à leur tour ; la barre montre le nom de chaque tournoi et son nombre (les moteurs de la page Échiquier, la
  partie du bot Lichess et les requêtes de vos moteurs sur lichess.org aussi), les détails s'affichant au curseur.
- **À traiter**, quand quelque chose l'exige, chaque fois avec sa correction sur place : un moteur qui ne démarre pas
  (voir [Un moteur qui ne démarre pas](#un-moteur-qui-ne-démarre-pas) : *Réessayer*, *Retirer…*, *Remplacer…*,
  *Journal moteur*) ; le tournoi qu'une erreur ou un moteur a arrêté, avec ce qui l'a arrêté, *Ouvrir le moteur*,
  *Ouvrir le journal*, *Reprendre*, *Ouvrir* et *Masquer* ; un disque trop plein pour une nuit de parties (moins de
  1 Go libre, ou moins de 2 % d'un disque de moins de 500 Go), celui du dossier des tournois ou d'un tournoi en cours,
  vérifié chaque minute, avec *Ouvrir le dossier* et *Changer le dossier des tournois…* (là où vont les nouveaux
  tournois, comme dans **Réglages**).
- **En cours** : une carte par tournoi en cours, avec son nom, son format, sa cadence et son état, une barre de
  progression avec les parties jouées sur celles prévues et les parties en cours, l'heure à laquelle il finit, et qui
  mène : le premier du classement avec son Elo face au plateau et ses points (un KO : les joueurs restants ; un
  match par équipes : le score des équipes et son Elo), le moteur en tête d'un match avec son Elo et le score, ou le
  LLR d'un SPRT avec ses bornes, puis l'Elo et le score. *Ouvrir* va à son espace de travail, *Pause* le met en pause.
  Un tournoi qui peut être repris s'affiche à la place sous *Interrompu*, avec *Reprendre*. Voir
  [Plusieurs tournois à la fois](#plusieurs-tournois-à-la-fois) pour les poids et les cœurs de chacun.
- **Votre bot Lichess**, tant qu'il est en ligne : son moteur, sa partie en cours avec *Sur l'Échiquier*, *Sa fiche* et
  *Mettre hors ligne* ; il refuse les défis *plus tard* tant que les tournois ont besoin des cœurs (voir [Un bot
  Lichess](#un-bot-lichess)).
- **Vos moteurs sur lichess.org**, tant qu'ils servent : chacun avec son état, *La fiche du moteur* et *Arrêter le
  service* ; ils ne prennent que les threads que les tournois laissent libres (voir [Votre moteur sur
  lichess.org](#votre-moteur-sur-lichessorg)).
- **File d'attente** : les tournois en attente, chacun avec sa durée et l'heure à laquelle il commence, et l'heure à
  laquelle tout se termine (voir [File d'attente et relance](#file-dattente-et-relance)).
- **Derniers terminés** : les cinq derniers tournois terminés, avec leur résultat : le score d'un match, la décision
  du SPRT, le vainqueur d'un KO (celui de sa finale), le score d'un match par équipes, ou le premier du classement avec
  les points de ses parties. *Relancer avec…* pour un match, *Cloner* (voir [File d'attente et
  relance](#file-dattente-et-relance)) et *Ouvrir*.
- **Santé** : les plantages ou blocages, les pertes au temps et les coups illégaux des dernières 24 heures, la mémoire
  libre et installée, et les processus de moteurs en cours ; puis les moteurs qui ont perdu ces parties, les trois qui
  en comptent le plus, avec *Ouvrir le moteur* et *Ouvrir le dossier* (le dossier `logs` du tournoi garde le journal
  moteur de chaque partie qui a mal fini). Une perte au temps avant le coup 20 est mise à part : c'est plus souvent un
  moteur mal réglé (trop de threads, un hash trop grand pour être alloué à temps, un réseau chargé à chaque partie, un
  démarrage lent) que sa gestion du temps.
- **Tous les tournois** : tous les tournois du profil, du plus récent au plus ancien, avec *Ouvrir*, *Cloner*, *Dossier*
  et *Supprimer…* ; un clic sur le titre de la carte la replie. Le résultat d'un tournoi terminé s'affiche au curseur,
  par-dessus son état. *Supprimer…* dit ce qui part (les parties, les résultats et les réglages : le dossier du tournoi)
  et le met à la corbeille du système, d'où il peut être restauré ; quand la corbeille ne le prend pas (un disque
  amovible ou réseau sous Windows), il propose de le supprimer définitivement. Un tournoi en cours, ici ou dans un autre
  programme, n'est pas supprimé.

La palette de commandes propose aussi ces actions : *Tout mettre en pause*, *Tout reprendre*, *Relancer … avec…*
pour les derniers matchs terminés, *Cloner …* pour le tournoi affiché et les derniers terminés, *Ouvrir le dossier
des tournois* et *Changer le dossier des tournois…*.

## Moteurs
<!-- en: engines 4f15155a -->

La page **Moteurs** est la bibliothèque de moteurs : la liste à gauche, la fiche du moteur choisi à droite.

### Ajouter et vérifier des moteurs
<!-- en: adding-and-checking-engines ab788a8b -->

**Ajouter…** enregistre un exécutable UCI. Le moteur est lancé une fois pour lire son nom, son auteur et ses options.
Les options se modifient dans un tableau : les valeurs modifiées sont mises en évidence, et seules les valeurs qui
diffèrent du défaut du moteur sont envoyées avec `setoption` une seule fois par processus moteur. `Threads` et `Hash` viennent
en premier.

- **Dupliquer** crée une seconde entrée pour le même binaire, avec d'autres options (un autre `Hash`, un niveau de
  jeu, un autre fichier de réseau…). Les entrées prennent le nom UCI `id name` au premier ajout et peuvent être
  renommées.
- **Vérifier** lance le moteur, mesure la vitesse à laquelle il répond à `uci` et `isready`, et lui fait jouer un
  coup ; puis il fait passer au moteur les étapes de conformité UCI de fastchess (`id name` et `id author`, positions
  depuis un FEN
  et avec des coups, `go` avec chaque pendule, lignes info avec un score entier…), jusqu'à la première qui échoue.
  Le résultat (✓ ou l'erreur) reste à côté du moteur avec sa date, et *Rapport de conformité UCI* liste les étapes,
  avec ce que le moteur a écrit après celle qui a échoué. Un moteur à qui l'on parle en xboard n'a que la première
  partie.
- En UCI, la dernière étape demande un coup légal après 150 coups complets. Un `!` signale un point à vérifier
  concernant les versions, le Hash (256 Mo), les valeurs par défaut ou les bornes des options. En local, le
  rapport signale aussi les DLL supplémentaires à prévoir avec un exécutable Windows et les processus encore
  actifs deux secondes après `quit`. Ces avertissements ne font pas échouer la vérification.
- **Console…** dialogue avec le moteur, hors de tout tournoi : il est lancé avec le programme, les arguments et le
  dossier de travail de la bibliothèque, et un moteur UCI reçoit `uci` puis les valeurs d'options de la bibliothèque.
  Les lignes tapées sont envoyées telles quelles (Entrée ; Haut et Bas font revenir les précédentes), et le journal
  montre chaque ligne avec son heure, celles envoyées marquées `>` et la sortie d'erreur `!`. Des boutons envoient les
  commandes habituelles (`isready`, `position startpos`, `go depth 10`, `go infinite`, `stop`… ; celles de WinBoard
  pour un moteur WinBoard, à qui l'on parle dans son propre protocole sauf si *Par l'adaptateur* est coché) et la
  position de la page Échiquier. *Copier* et *Enregistrer…* gardent le journal. La console s'affiche à la place des
  réglages du moteur (*Réglages* y revient, la console restant ouverte) ; *Fermer* arrête le moteur. Pendant qu'un
  tournoi tourne, ce que le moteur calcule prend des cœurs à ses parties : la console le dit. Son moteur ne fait pas
  partie des processus du tournoi : la fin d'un tournoi ne l'arrête pas.
- **Test rapide** joue un court match contre le moteur lui-même ou un autre : 10 parties depuis 5 positions
  (dont une avec une prise en passant), par le même code qu'un tournoi, affiché dans son espace de travail
  pendant qu'il joue. Le résultat reste à côté du moteur : son score, ses pertes au temps, plantages et coups
  illégaux, et le temps utilisé. Ses PV de mat sont vérifiées (voir *Vérifier les PV de mat* dans [PGN et
  divers](#pgn-et-divers)). Seul le dernier test rapide est gardé, dans `tests/` dans le profil (avec les
  journaux moteur de ses parties qui ont mal fini).
- Choisis 10+0,1 (pourcentage du temps utilisé) ou 40 coups en 20 secondes, à répéter (total des secondes
  utilisées). Contre lui-même, le bilan compte les incidents et le temps des deux copies et affiche le score
  de la première. **Copier le rapport** copie les deux résultats datés et le détail de la vérification.
  Vérifie les chemins privés dans la sortie du moteur avant de partager le rapport.

### Une grande bibliothèque
<!-- en: a-large-library d118bc02 -->

- **Groupes** : des étiquettes libres séparées par des virgules (`pool A`, `list 40/15`…). La liste peut être filtrée
  par groupe ou par une recherche, et un groupe peut être ajouté à un tournoi en un clic. *Notes* : tout ce qu'il faut
  retenir sur le moteur. *Logo* : une image montrée à côté de son nom dans *Direct* et sur le grand écran quand les
  logos sont activés, et sur la page web de la diffusion (voir [Apparence](#apparence)).
- **Recherche et filtres** : chaque recherche de moteur (la bibliothèque, et les listes de moteurs des autres pages)
  trouve un nom, le nom que le moteur annonce, son auteur, le chemin de son programme ou ses notes ; le filtre d'état
  montre les moteurs qui fonctionnent, en échec ou modifiés, jamais vérifiés, qui ont perdu leur programme, qui
  parlent WinBoard, ou inactifs. Un clic avec Ctrl ou Maj sélectionne plusieurs moteurs : *Vérifier* (l'un après
  l'autre, jamais pendant qu'un tournoi joue), *Ajouter à un groupe…*, *Retirer…*. *Plus…* vérifie ceux qui ne l'ont
  jamais été (*Vérifier ceux qui ne l'ont pas été*) et retire les programmes manquants. Une option texte qui contient
  un fichier ou un dossier (`EvalFile`, `SyzygyPath`…) a un bouton *…*.
- **Inactif** (sur la fiche, ou par le clic droit pour tous les moteurs sélectionnés) : le moteur reste dans la
  bibliothèque, grisé, mais est absent des sélecteurs de moteurs (configuration, suites, test rapide, relance, ajout
  d'un moteur à un tournoi en cours) et de *Vérifier ceux qui ne l'ont pas été*. Un tournoi ou une configuration qui
  l'a déjà le garde.
- **Utilise un GPU** (sur la fiche) : un moteur à réseau qui joue sur une carte graphique, comme Lc0. Pas plus de tels
  moteurs ne jouent à la fois que les *GPU* des **Réglages**, dans un tournoi et entre tournois (voir
  [Plusieurs tournois à la fois](#plusieurs-tournois-à-la-fois)) ; à partir du prochain tournoi qu'il rejoint.
- **Elo de référence** : le classement du moteur sur une liste à laquelle vous vous fiez. Un tournoi ou la liste de
  classement peuvent être ancrés dessus, et les parties d'un tournoi le portent dans leurs balises `WhiteElo` et
  `BlackElo` (copié quand le moteur rejoint le tournoi). *Importer…* > *Une liste de classement, pour l'Elo de
  référence…* le règle pour beaucoup de moteurs à la fois (voir
  [Importer des moteurs et des classements](#importer-des-moteurs-et-des-classements)).

### Moteurs populaires
<!-- en: popular-engines 31f079db -->

*Moteurs populaires…*, à côté d'*Ajouter…*, liste les moteurs les plus forts dont les auteurs publient des compilations
pour Linux, Windows et macOS sur GitHub (Gaia, Stockfish, Triumviratus, Reckless, PlentyChess, pawnocchio, Coda, Cinder,
Stormphrax, Viridithas), et Fairy-Stockfish, qui joue les variantes de Lichess (pour Linux et Windows ; voir [Les
variantes des échecs](#les-variantes-des-échecs)), chacun dans sa dernière version, avec le fichier que ce processeur
fait tourner (la plus rapide de ses compilations que le processeur prend en charge : AVX2, BMI2, AVX-512, une
compilation faite pour sa génération Zen…), sa taille et sa licence. *Ajouter* le télécharge depuis la version publiée
par son auteur, le vérifie avec l'empreinte SHA-256 que publie GitHub (ou celle du catalogue, quand GitHub n'en donne
pas), le sort de son archive, le lance une fois (`uci`) et l'ajoute à la bibliothèque, chaque version dans un dossier à
part dans le dossier `engines` du profil ; un fichier qui ne démarre pas est remplacé par la compilation suivante.
*Annuler* arrête un téléchargement, et l'essai suivant reprend là où il s'est arrêté. La liste vient d'un catalogue tenu
dans le dépôt de RookStudio, relu une fois par jour, sinon de la copie propre au programme. Ce qui sort de la machine :
le catalogue, une requête à api.github.com par moteur (gardée un jour), et le fichier choisi ; seulement quand la page
est ouverte ou qu'un moteur est ajouté.

Sous les moteurs, la carte de Maia-3, l'adversaire qui joue comme un humain (voir [Un adversaire qui joue comme un
humain](#un-adversaire-qui-joue-comme-un-humain)) : ses deux modèles, le 5M (21 Mo, celui proposé par défaut) et le 23M
(92 Mo, un peu plus proche des joueurs, plus lent), chacun avec ce qu'il apporte et *Télécharger*, ou *Téléchargé ·
utilisé* pour le plus grand de votre profil, *Téléchargé* pour un plus petit ; ses auteurs (CSSLab, Université de
Toronto) et sa licence (AGPL-3.0). Quand une version précédente a téléchargé les réseaux de Maia 1, une carte en dessous
dit qu'ils ne servent plus ; *Les retirer…* montre leurs fichiers et leur taille, et *Les mettre à la corbeille* les y
envoie.

Un moteur ajouté ainsi suit ses nouvelles versions : elles sont cherchées une fois par jour à l'ouverture de la page
Moteurs (ou seulement à l'ouverture de *Moteurs populaires…*, dans *Réglages*), et montrées au-dessus de la liste avec
*Mettre à jour*. La nouvelle version va dans un dossier à part et le moteur la prend une fois qu'elle a répondu à
`uci` ; *Garder aussi …* garde la version précédente comme moteur à part, pour un match entre elles. Un tournoi qui
n'est pas terminé garde les fichiers avec lesquels il a commencé ; la version précédente est supprimée une fois
terminés les tournois qui la jouent (voir [Les versions d'un moteur](#les-versions-dun-moteur)).

Là où un moteur est nécessaire pour la première fois (l'analyse de la page Échiquier, ses questions et son bilan) et
que la bibliothèque n'en a aucun, une carte propose Gaia, téléchargé en un clic (ou avec Entrée) et fait moteur de
l'analyse et de l'assistant ; les autres moteurs populaires et un moteur du disque y sont aussi à un clic.

### Les versions d'un moteur
<!-- en: an-engines-versions 8c733556 -->

Chaque version d'un moteur prise dans *Moteurs populaires…* reste dans un dossier à part dans le dossier `engines` du
profil. Une fois qu'une mise à jour a remplacé une version dans la bibliothèque, son dossier est supprimé quand aucun
tournoi non terminé (en cours, en pause ou arrêté) ne la joue : aussitôt quand aucun ne la joue, sinon à la fin du
dernier, car RookStudio regarde de nouveau à la fin de chaque tournoi. Un avis dans le coin de la fenêtre le dit :
*Gaia 4.4.3 supprimé : « Night Gaia » est terminé · 118 Mo libérés*, avec *La fiche du moteur*.

Quand le moteur a sur le disque plus que la version de sa bibliothèque, sa fiche les liste sous *Ses versions sur le
disque*, chacune avec son état :

- celle de la bibliothèque : celle que prennent l'analyse, les nouveaux tournois, le bot et le service pour Lichess ;
- une qu'un tournoi non terminé joue, avec ce tournoi et où il en est (*en cours, partie 212 sur 400*), supprimée à sa
  fin quand une mise à jour l'a remplacée ; *Garder aussi …* la garde pour de bon, comme moteur à part ;
- une gardée exprès (*Garder aussi …*, ici ou dans la mise à jour), jamais supprimée ; *Ne plus la garder* (un second
  clic) retire son moteur de la bibliothèque, et son dossier part dès qu'aucun tournoi non terminé ne la joue ;
- une restée d'avant, jamais remplacée par une mise à jour depuis : gardée jusqu'à *La supprimer* (un second clic) ;
- une supprimée qu'un tournoi non terminé redemande (repris depuis un dossier où RookStudio n'a pas regardé) : *La
  télécharger à nouveau* la reprend depuis sa version publiée sur GitHub, vérifiée avec l'empreinte qu'elle avait, au
  même endroit.

### Démarrage des moteurs
<!-- en: starting-engines 09d107ba -->

- **La lecture des options** ne bloque jamais un lancement. *Reprendre* démarre aussitôt : un tournoi fait jouer les
  moteurs copiés dans son dossier. *Lancer*, la file d'attente et le test rapide n'attendent que la lecture d'un
  moteur qu'ils font jouer, lue en premier ; toute autre lecture ou vérification est interrompue et refaite plus tard.
  Un lancement qui attend le dit sur son bouton (*En attente de …*, avec *Annuler*), et un autre lancement est refusé
  entre-temps. Un lancement attend aussi une suite de tests en cours, et une suite de tests ne démarre pas pendant que
  le test rapide tourne ou qu'un lancement attend. Les lectures, les vérifications et les suites de tests tournent à
  côté des tournois, qui jouent dans leurs propres processus. Un moteur en attente de lecture peut être lu ensuite
  depuis son menu.
- *Relancer le moteur à chaque partie* démarre un nouveau processus pour chaque partie au lieu de le réutiliser.
  Sinon, un tournoi garde un processus en attente par moteur qui a encore des parties à jouer, jusqu'à 32 (plus deux
  par partie en cours), et ferme un moteur après sa dernière partie : dans un KO dès que son match est perdu, dans un
  suisse dès qu'il n'a plus de partie dans la dernière ronde.
- *Délai de démarrage (s)* (60 par défaut) est le temps laissé à un moteur pour répondre `uciok` à son lancement et
  `isready` au début de chaque partie ; un moteur lent à démarrer (un gros réseau à charger) a besoin de plus. Un
  moteur qui ne démarre pas est réessayé trois fois, à 10 s d'intervalle, avec le même délai ; une pause retient les
  essais, sans les consommer. Ensuite, ses parties sont mises de côté et les autres continuent (voir
  [Un moteur qui ne démarre pas](#un-moteur-qui-ne-démarre-pas)). Un tournoi créé ensuite copie le délai dans ses
  participants.

### Programmes recompilés
<!-- en: rebuilt-programs 549daa6e -->

- **Programmes déplacés ou recompilés** : la bibliothèque se souvient de chaque programme (taille, date, CRC32). Un
  programme qui n'est plus là est marqué **!** avec *Localiser…*, et un tournoi ne démarre pas avec lui. Un programme
  qui a changé (une nouvelle compilation, ou un autre fichier sous le même chemin) voit ses options relues
  automatiquement.
-  **Ce qu'une nouvelle compilation a changé** : quand la nouvelle lecture diffère de la précédente, le moteur est
  marqué **Δ** et sa fiche liste les différences jusqu'à *Fermer* : son nouveau `id name` (avec *Le renommer* quand le
  moteur portait l'ancien nom) et son auteur, chaque option dont le défaut, les bornes ou les choix ont changé (avant et
  maintenant), les options nouvelles et disparues, et votre valeur pour chacune (la valeur d'une option disparue est
  abandonnée ; celle que la nouvelle compilation n'accepte plus est en orange). Pour une option dont le défaut a changé,
  ou dont la valeur ne convient plus, choisissez *Garder ma valeur* (ou *Garder l'ancien défaut* là où vous n'en aviez
  pas : il joue comme avant) ou *Prendre le nouveau défaut* ; *Garder mes valeurs* et *Prendre les nouveaux défauts*
  choisissent pour toutes. L'avis disparaît une fois chaque choix fait, à moins qu'il n'ait autre chose à signaler.
  Plusieurs compilations avant qu'il soit fermé font un seul avis, par rapport à la lecture d'avant la première. *En
  échec ou modifié*, dans le filtre d'état, montre aussi ces moteurs, et la palette de commandes a *Ce qui a changé*,
  *Garder mes valeurs*, *Prendre les nouveaux défauts* et *Fermer l'avis des changements* pour chacun.
- **Les programmes des tournois** : chaque tournoi note les programmes avec lesquels il a été lancé. Le résumé de la
  configuration avertit d'un moteur dont le programme a changé depuis son dernier tournoi (le plus récent du dossier
  des tournois qui a fait jouer ce programme), avec *Ce qui a changé* quand sa fiche a un avis. Reprendre un tournoi
  dont un programme a été recompilé ou a disparu depuis le dit dans son en-tête, avec *Continuer* (l'avis se ferme)
  et *Pause* ; le tournoi ne s'arrête pas de lui-même.

### Importer des moteurs et des classements
<!-- en: importing-engines-and-ratings 63154f3f -->

**Importer…** > *Une liste de moteurs…* lit la liste de moteurs d'un autre programme : ChessGUI (`ChsGUI_Eng.TXT`,
avec les options de `ChsGUI_Cfg.ini` à côté), cutechess et Banksia (`engines.json`), Arena (`ArenaENG.cfg`, dans le
dossier d'Arena : le programme, les arguments, le protocole de chaque moteur et, pour les moteurs UCI, les valeurs
d'options réglées dans Arena) et d'autres listes de style INI. Une liste qui ne donne aucun moteur le dit, avec les
formats lus et *Tous les moteurs d'un dossier…* à essayer à la place.

*Tous les moteurs d'un dossier…* prend tous les programmes trouvés dans un dossier, et se souvient du dossier :
*Actualiser : les nouveaux moteurs du dossier* ne propose ensuite que les moteurs qui y ont été ajoutés depuis. Les
moteurs trouvés sont d'abord listés, pour décocher ceux à laisser de côté ; les moteurs déjà dans la bibliothèque
(même programme et mêmes arguments) sont sautés ; les options des autres sont lues ; les moteurs WinBoard sont
importés aussi.

*Importer…* > *Une liste de classement, pour l'Elo de référence…* lit une liste de classement, collée ou ouverte : la
version texte d'une liste de classement ou sa page web (enregistrée ou copiée), la sortie d'Ordo (texte ou CSV), ou un
CSV de lignes `name,elo`. Un nom de la liste correspond au moteur de la bibliothèque qui porte le même nom, ou au seul
dont le nom est le même aux majuscules et aux espaces près (comme pour les joueurs des fichiers PGN importés, voir
[Classements](#classements)). L'aperçu montre l'Elo de référence de chaque moteur, ancien et nouveau, coché pour être
appliqué, et les noms de la liste qui ne sont aucun moteur de la bibliothèque. Les noms d'une liste portent souvent
leur compilation (`64-bit 4CPU`) : renommez les moteurs pour qu'ils correspondent si besoin.

### Moteurs WinBoard
<!-- en: winboard-engines ff0920db -->

**Les moteurs WinBoard** (protocole xboard, CECP) jouent comme les autres. Le *Protocole* d'un moteur est déterminé
quand il est ajouté (*Automatique*), ou choisi : UCI ou WinBoard. fastchess ne parle que l'UCI : un moteur WinBoard
est lancé à travers une traduction intégrée à RookStudio (`rookstudio --wb2uci ENGINE [ARGS]`, que fastchess
lance à la place du moteur), et ses options, `memory`, `cores` et le chemin Syzygy deviennent des options UCI. Elle
pilote le moteur comme le fait WinBoard : fonctionnalités du protocole 2, ou protocole 1 pour les moteurs qui n'en
envoient aucune ; positions par `setboard`, ou par le mode édition ; coups en coordonnées ou en SAN ; `level`,
`time`/`otim`, `st`, `sd`, `nps` ; sortie de réflexion, abandon. Les moteurs marqués ↔ dans la liste sont des moteurs
WinBoard.

- Un moteur du protocole 1 sans `setboard` ni mode édition (TSCP, par exemple) ne peut partir que de la position
  initiale : donnez-lui des ouvertures sous forme de coups (un livre PGN), pas de positions (EPD).
- Chess960 pour un moteur qui a la variante `fischerandom` : `variant fischerandom`, positions en X-FEN, roques en
  `O-O`/`O-O-O`, comme WinBoard les envoie.
- *Scores from White's side*, parmi les options du moteur : pour les vieux moteurs qui donnent leurs scores du point
  de vue des Blancs plutôt que de celui du camp au trait, comme le protocole le demande ; leurs scores avec les Noirs
  sont inversés.
- Un moteur qui demande à être relancé à chaque partie (`feature reuse=0`) a *Relancer le moteur à chaque partie*
  coché quand il est ajouté.
- `FCG_WB2UCI_LOG=FILE` dans l'environnement écrit dans `FILE` chaque ligne échangée avec les moteurs WinBoard.

### Un bot Lichess
<!-- en: a-lichess-bot 5ae494c4 -->

La fiche d'un moteur a une ligne **Sur Lichess, en bot** : *En faire un bot Lichess…* prépare le moteur à jouer sur
Lichess sous un compte bot, par la Bot API de Lichess (là où les moteurs sont autorisés), en acceptant les défis que
vous choisissez pendant que RookStudio est ouvert. La ligne devient une section de la fiche, qui guide à travers les
étapes ci-dessous.

- **Le compte du bot** est un second compte Lichess, distinct du vôtre : nouveau, avec un nom à lui, et sans aucune
  partie jouée. RookStudio ne crée pas de comptes : *Créer le compte sur lichess.org* ouvre la page de Lichess.
  *Associer le compte du bot…* ouvre la page de Lichess qui demande une permission, *jouer en tant que bot*
  (`bot:play`) : connectez-vous là avec le compte du bot, pas le vôtre (une fenêtre privée du navigateur évite de vous
  déconnecter). Ou colle un jeton du compte du bot créé sur lichess.org (*Créer un jeton sur lichess.org* ouvre la page
  avec cette permission cochée) et *Le vérifier*. Votre propre compte reste associé à part, pour le reste de
  RookStudio ; le bot a son propre jeton, gardé dans le `lichess-bot.json` du profil, lisible par vous seul.
- **Les vérifications**, avant que rien qui modifie le compte ne soit demandé : son nom et sa date de création, les
  parties qu'il a jouées (aucune), s'il est déjà un bot (il sert alors tel quel), et qu'il n'est pas votre propre compte
  associé. Votre propre compte n'est jamais gardé (le jeton que RookStudio a obtenu pour lui est aussitôt révoqué) ; un
  compte fermé, ou un jeton sans la permission, non plus. Un compte qui a joué est refusé, comme Lichess le ferait :
  créez un nouveau compte, n'y jouez rien, puis associez-le (*Associer un autre compte…*, *Dissocier celui-ci*).
- **En faire un bot…** est irréversible : le compte ne joue plus jamais comme une personne, Lichess le marque BOT, et il
  ne joue que des défis (pas de salon, pas de tournois sauf les arènes ouvertes aux bots). L'étape le dit et demande le
  nom du compte : *En faire un bot* s'allume dès que le nom tapé est le sien (Échap annule). Ce qui quitte la machine :
  cette demande, avec le jeton du bot. Un refus est dit avec les mots de Lichess ; sans réponse, rien n'a changé :
  réessayez.
- **Les défis qu'il accepte**, sur la fiche : les cadences (bullet, blitz, rapide, classique, correspondance ; jamais
  l'UltraBullet, que Lichess ne laisse pas jouer aux bots), les parties classées ou seulement amicales, les personnes et
  les bots, une fourchette de classement pour l'auteur du défi (0 : sans limite), le Chess960 quand le moteur le connaît
  (`UCI_Chess960`), une partie à la fois. Au départ : amicales seulement, blitz et rapide, puisque Lichess demande aux
  bots de jouer en amical pendant qu'on les essaie ; élargissez-les ensuite. Un défi classé venant de votre propre
  compte est refusé (Lichess interdit les parties classées entre les comptes d'une même personne) ; un défi amical est
  joué. Les autres défis sont refusés poliment, avec la raison que Lichess montre à l'auteur du défi : *trop rapide*,
  *trop lent*, *pas cette cadence*, *amicales seulement*, *échecs standard seulement*, *pas cette variante*, *pas de
  bots*, *bots seulement*, ou *plus tard* pendant qu'il joue, qu'il passe hors ligne, ou qu'un tournoi a besoin des
  cœurs.
- **Son jeu** : le moteur avec ses options de la bibliothèque (ses `Threads` et son `Hash` comptés dans le budget de
  cœurs de la machine pendant qu'il joue), un livre Polyglot de votre bibliothèque joué tant qu'il a un coup, les tables des
  tournois (`SyzygyPath`, pour un moteur qui a l'option et pas de chemin à lui), et pas de réflexion pendant le temps de
  l'adversaire. Sa pendule vient de Lichess à chaque coup, moins une marge pour le réseau (un dixième de son temps
  restant, de 0,2 à 1 seconde) ; avant que les deux camps aient joué, il joue dans le temps que Lichess donne pour le
  premier coup ; par correspondance, il réfléchit 15 secondes par coup. Il accepte une nulle proposée quand le moteur est nettement moins
  bien, ou pas mieux tard dans la partie, refuse une reprise de coup, et revendique la victoire quand son adversaire est
  parti assez longtemps. Ses mots, dits dans la discussion des joueurs au début et à la fin, sont à vous de choisir
  (vides : rien n'est dit). Un moteur qui ne peut pas démarrer ou qui s'arrête abandonne la partie (l'annule avant que
  les deux camps aient joué), et la fiche dit pourquoi.
- **Mettre en ligne** (Entrée) ouvre le flux d'événements propre au bot (Lichess en garde un par jeton) : les défis
  arrivent, auxquels ses règles répondent aussitôt. En ligne, la fiche montre la journée du bot (parties gagnées, nulles
  et perdues, défis refusés), sa partie sur un petit échiquier avec l'évaluation du moteur, *Sur l'Échiquier*, ses
  dernières parties et les défis refusés, *Sa page sur lichess.org* et **Mettre hors ligne** : plus de nouveau défi, la
  partie en cours se joue jusqu'à sa fin, puis le flux se ferme. Une partie par correspondance attend sur Lichess pendant
  que le bot est hors ligne ; elle revient quand le bot est de nouveau en ligne. Le bot ne joue que pendant que
  RookStudio est ouvert : fermer RookStudio pendant une de ses parties en direct demande d'abord (*Rester* · Échap, *Le
  mettre hors ligne*, *Fermer quand même*), puisque la partie serait perdue au temps.
- **Sa partie sur l'Échiquier** : suivie coup par coup, le camp du bot en bas, les classements et les pendules des
  joueurs dans leurs bandeaux, et au-dessus de la colonne sa carte : ce qu'est la partie, à qui c'est de jouer, la
  recherche du moteur (son évaluation, sa profondeur et la ligne qu'il attend : la sienne, puisqu'il joue la partie),
  *Ouvrir sur lichess.org*, *Abandonner pour lui…* (un second clic) et *Mettre hors ligne*. Les coups sur l'échiquier
  sont ceux du bot seul. À sa fin, la partie arrive dans la base *Lichess · son nom*, créée si elle manque.
- **Où il s'affiche** : en ligne, le bot s'affiche là où s'affiche ce qui tourne : sur la page Accueil sous *En cours*,
  et sur la page Tournois, avec sa partie, *Sur l'Échiquier*, *Sa fiche* et *Mettre hors ligne*.
- **Un tournoi d'abord** : un défi est refusé *plus tard* tant qu'un tournoi qui joue sur cet ordinateur a besoin des
  cœurs que prendrait le moteur du bot. Une partie du bot déjà en cours quand un tournoi commence va jusqu'à sa fin, les
  threads de son moteur comptés dans le budget de cœurs comme le sont ceux des moteurs de la page Échiquier ; aucun
  nouveau défi n'est pris pendant ce temps.
- **Fair-play** : les parties du bot ne sont pas les vôtres, et elles ne verrouillent pas vos aides. Pendant votre
  propre partie en direct sur Lichess, la recherche du bot n'est montrée ni sur sa carte ni sur l'Échiquier (la carte
  dit pourquoi) ; ses parties continuent.
- **Dissocier le bot…** (un second clic) révoque son jeton chez Lichess et le supprime ici ; le compte reste un bot.
- Ce qui quitte la machine : les coups du moteur, ses mots dans la discussion, ses réponses aux défis, avec le jeton du
  bot ; rien de votre compte. Son profil (nom, description) se règle sur lichess.org. Ses choix et ses dernières parties
  sont gardés dans le `bot/bot.json` du profil.

La palette de commandes a *Mettre le bot Lichess en ligne*, *Mettre le bot Lichess hors ligne*, *La partie du bot
Lichess sur l'Échiquier* et *La fiche du bot Lichess*, et sur la page Moteurs *Faire de … un bot Lichess…*.

### Votre moteur sur lichess.org
<!-- en: your-engine-on-lichessorg 6bee0124 -->

La fiche d'un moteur a une ligne **Sur lichess.org, pour l'analyse** : *Proposer à Lichess…* propose le moteur à
l'échiquier d'analyse de lichess.org, par l'API des moteurs externes de Lichess. Il calcule ici, sur votre machine, et
ses lignes s'affichent là-bas, pour votre compte seulement, dans le menu des moteurs de l'échiquier d'analyse, tant que
RookStudio est ouvert. L'API de Lichess pour cela est encore en alpha.

- **Ce sous quoi il est proposé** : son nom chez Lichess (3 à 200 caractères ; *Gaia 4.4.4 (RookStudio)* par défaut),
  la machine (cet ordinateur, ou une machine distante de Réglages > Machines où le moteur a son chemin, par SSH, avec
  ses propres threads), les threads au plus (Lichess en demande de 1 à ce nombre pour chaque requête) et la mémoire au
  plus. Lichess fait tourner un tel moteur en mode Chess960 (`UCI_Chess960`) pour toutes les parties : un moteur qui ne
  l'a pas ne peut pas être proposé, et sa ligne le dit à la place de *Proposer à Lichess…*.
- **La première fois**, Lichess demande deux permissions de plus, `engine:read` et `engine:write` (pour enregistrer un
  moteur pour votre compte, le lire, le retirer) : *Autoriser sur Lichess…* (Entrée) ouvre la page de Lichess ; votre
  compte reste associé, et le jeton qu'elle remplace est révoqué. Sans compte associé, la fiche le dit, avec *Associer
  le compte…*.
- **Ensuite, sans rien demander de plus**, RookStudio enregistre le moteur sur votre compte (une requête, avec votre
  jeton) et un secret tiré ici, que Lichess ne montre plus jamais ; RookStudio le garde dans le `lichess-engines.json`
  du profil, lisible par vous seul, et ne le montre ni ne le journalise jamais. Il attend ensuite du travail sur
  engine.lichess.ovh avec ce seul secret, sans votre jeton : une longue attente, renouvelée tant que le service tourne.
  Quand votre échiquier d'analyse le demande, une requête arrive avec la position (une position de départ et des coups),
  les threads, la mémoire, 1 à 5 lignes et un temps, une profondeur ou des nœuds : le moteur est réglé (le mode
  Chess960, `UCI_AnalyseMode` quand il l'a, ses options de la bibliothèque), et ses lignes (profondeur, multipv, score,
  nœuds, temps, pv) partent vers Lichess à mesure qu'il les trouve, puis son meilleur coup. Quand vous passez à autre
  chose, Lichess ferme la requête, et le moteur s'arrête.
- **En service**, la fiche montre la requête en cours (ses lignes, threads, mémoire, profondeur et vitesse), les
  requêtes et les minutes d'analyse du jour, la position demandée avec le meilleur coup du moteur, *Ouvrir l'échiquier
  d'analyse de Lichess* et **Arrêter le service**. La page Lichess liste les moteurs proposés (*Vos moteurs sur
  lichess.org*) ; la page Accueil (sous *En cours*) et la page Tournois montrent ceux en service, et la barre des cœurs
  leurs threads.
- **Le tournoi d'abord** : le service ne prend que les threads que laissent libres les tournois qui jouent sur sa
  machine (les cœurs des Réglages), la partie du bot Lichess passant d'abord aussi (voir [Un bot
  Lichess](#un-bot-lichess)) ; s'il n'en reste aucun, il se met en pause et le dit, les requêtes de Lichess attendant.
  Une requête en cours quand un tournoi a besoin de ses threads s'arrête là.
- **Fair-play** : pendant votre propre partie en direct sur Lichess, le service se met en pause jusqu'à la fin de la
  partie (les requêtes restent sans réponse), puis reprend de lui-même. Les positions de vos parties par
  correspondance ne sont jamais analysées : une requête sur l'une d'elles, sur une ligne qui y passe ou un coup avant
  elle (comparée par les pièces et le camp au trait, comme le fait le verrou du [Fair-play](#fair-play)) reçoit une
  réponse vide. Lichess lui-même ne propose un moteur externe que sur ses pages d'analyse, jamais pendant une partie.
- **Arrêter le service** : RookStudio n'attend plus de travail ; le moteur reste enregistré chez Lichess, sans
  répondre ; *Reprendre* (Entrée) le remet en service. *Changer…* l'enregistre à nouveau avec un autre nom, une autre
  machine ou d'autres limites. **Retirer de Lichess** supprime l'enregistrement (une requête), et son secret n'est plus
  utilisé ; *Proposer à Lichess…* le refait. RookStudio fermé, le moteur reste dans la liste de Lichess sans répondre ;
  au prochain démarrage, le service reprend s'il était en service à la fermeture.
- **Quand quelque chose ne va pas** : Lichess qui refuse le secret (401 : l'enregistrement a été retiré sur
  lichess.org, ou le secret a changé) arrête le service, avec *Enregistrer à nouveau (un nouveau secret)* ; une réponse
  de Lichess que RookStudio ne lit pas (l'API est en alpha) l'arrête plutôt que de répondre faux, et le dit, avec *Voir
  si une version de RookStudio la suit* ; hors ligne, le service attend le réseau et reprend de lui-même (après trop
  de requêtes, la minute de Lichess).
- Ce qui quitte la machine : à l'enregistrement, le nom, les limites et le secret, avec votre jeton ; puis les lignes du
  moteur pour les positions qu'envoie Lichess. Ces positions viennent de votre propre navigateur, via Lichess, qui voit
  les lignes. Rien d'autre de votre machine.

La palette de commandes a *Proposer … à lichess.org…* sur la page Moteurs, *Arrêter le service de … sur lichess.org*
et *Reprendre le service de … sur lichess.org*.

## Livres
<!-- en: books 7b74b24e -->

**Ajouter…** enregistre un livre d'ouvertures (EPD, PGN ou Polyglot `.bin`) sous un nom, avec une description ; pour
un livre PGN, le nombre de demi-coups gardés et *Variantes comme lignes à part entière* (voir
[Ouvertures](#ouvertures)), pour un livre Polyglot, la profondeur jusqu'à laquelle ses lignes sont suivies. La section *Ouvertures* de la configuration propose ensuite les livres de la bibliothèque par leur nom, avec
leur nombre d'ouvertures (tout autre fichier peut encore être choisi). *Retirer* sort un livre de la bibliothèque et
laisse le fichier tranquille. Un livre Polyglot de la bibliothèque peut être modifié à la main, et peut apprendre de ses
parties (voir [Modifier un livre, et un livre qui apprend](#modifier-un-livre-et-un-livre-qui-apprend)).

### Vérifier un livre
<!-- en: checking-a-book 8d3b230e -->

Le livre choisi est lu en arrière-plan, avec les lecteurs de fastchess lui-même (ses ouvertures sont donc exactement
celles qu'un tournoi joue), et vérifié :

- **positions illégales** : pas exactement un roi de chaque couleur, des pions sur la première ou la dernière rangée,
  le camp qui n'a pas le trait en échec ;
- **doublons** : la même position qu'une ouverture précédente, y compris par transposition ;
- **couleurs inversées** : une ouverture précédente avec les couleurs échangées (un livre fait pour être joué deux
  fois, couleurs inversées, n'a pas besoin des deux) ;
- **parties déjà finies** : aucun coup légal, ou pas assez de matériel pour mater.

fastchess écarte d'un tournoi les ouvertures dont la position ne peut pas être jouée (une ligne FEN ou EPD sans roi
ou mal formée d'une autre façon, un roi qui pourrait être pris, une partie PGN dont la balise FEN est invalide), avec
un avertissement par livre ; elles sont comptées ici comme des positions illégales. Une partie PGN dont les coups ne
se lisent plus à partir d'un point (un coup mal formé ou ambigu) garde les coups d'avant. Les lignes d'un livre PGN
qui commencent par `%` (lignes d'échappement, dont la norme PGN fait des commentaires ; les livres AVT en ont) sont
ignorées, par les tournois aussi, et la page Livres les compte (*lignes commençant par %, ignorées*). Un livre PGN lu
sans ses variantes compte celles qu'un tournoi ne jouerait pas (*variantes non jouées*, et dans combien de parties) ;
avec *Variantes comme lignes à part entière*, elles font partie de ses ouvertures, et sont vérifiées comme les autres.

Ses ouvertures sont listées en dessous, toutes ou seulement celles qui ont un problème, avec une recherche par
morceau de FEN ou par coups (un livre PGN montre ses coups en SAN) ; un clic montre la position sur un échiquier.
*L'utiliser pour le prochain tournoi* le met dans la configuration (avec ses variantes comme lignes à part entière si
c'est coché, et Chess960 pour un livre Chess960).
*Enregistrer une copie nettoyée…* écrit un livre EPD sans les positions illégales, les doublons et les parties finies
(et, si c'est coché, les positions aux couleurs inversées), et l'ajoute à la bibliothèque. *Lancer comme suite de
tests…* ouvre un livre EPD dans **Suites**.

### Créer des livres
<!-- en: creating-books b9c072ab -->

**Créer…** écrit des livres pour la bibliothèque (aussi dans la palette de commandes) :

- *Générer un livre Chess324* : le Chess324 de Larry Kaufman. Les rois et les tours restent sur leurs cases
  habituelles, le roque est donc le roque habituel ; la dame, les fous et les cavaliers de chaque camp sont mélangés
  sur les autres cases de sa première rangée (les colonnes b, c, d, f et g), les fous sur des cases de couleurs
  opposées. Cela fait 18 dispositions par camp, celle des Blancs et celle des Noirs choisies indépendamment : *Les 324
  positions…*, ou *Seulement les 18 symétriques…*, où les pièces noires sont sur les mêmes colonnes que les blanches.
  Ce sont des positions ordinaires, écrites dans un fichier EPD (proposé à côté des livres de la bibliothèque, ou dans
  `books/` dans le profil) et jouées par n'importe quel moteur, sans Chess960.
- *Construire un livre Polyglot…* : un livre Polyglot (`.bin`) à partir des parties d'un fichier PGN, comme le fait
  `make-book` de Polyglot, avec la conversion qui transforme les livres PGN des participants en livres Polyglot. Son
  formulaire, à la place des détails du livre, prend le fichier PGN (le livre PGN choisi dans la liste, s'il y en a
  un), la **profondeur** (les demi-coups de chaque partie qui entrent dans le livre), le **nombre minimum de parties**
  qu'un coup doit avoir dans sa position pour être gardé (le `-min-game` de Polyglot ; les autres sont écartés comme
  trop rarement joués), les **poids**, *au score* (les points du camp qui a joué le coup : une victoire 2, une nulle 1,
  une défaite 0, comme les compte Polyglot ; les parties sans résultat sont écartées, de même qu'un coup dont toutes
  les parties ont été perdues) ou *au nombre* (le nombre de parties qui le jouent), et, si c'est coché, un
  **classement** : seuls comptent les coups d'un joueur classé au moins à ce niveau, d'après la balise `WhiteElo` ou
  `BlackElo` de la partie (un joueur qui n'en a pas est écarté). *Construire…* demande où écrire le livre (à côté du
  fichier PGN par défaut), puis lit les parties en arrière-plan, avec sa progression et *Annuler*, à côté du
  formulaire et au bas de la liste ; le livre, trié par clé comme le format le veut, est ensuite ajouté à la
  bibliothèque, ses options dans sa description. La console dit combien de parties y sont entrées, combien les options
  en ont écartées et combien n'ont pas pu être lues.

### Livres à partir des ouvertures nommées
<!-- en: books-from-the-named-openings df5656f9 -->

*À partir des ouvertures nommées de Lichess…*, dans **Créer…**, fait un livre de positions de départ à partir de la
table des ouvertures nommées de Lichess, déjà dans le programme (chess-openings, CC0) : rien n'est téléchargé. Son
formulaire, à la place des détails du livre, prend les **familles** (A débuts de flanc, B parties semi-ouvertes,
C parties ouvertes, D parties fermées, E défenses indiennes), les **longueurs** des lignes gardées, en demi-coups (de 8
à 16 par défaut), *Une position par variante nommée* (plusieurs lignes partagent un nom), et le **nombre** de
positions, réparties également sur les codes ECO quand davantage conviennent. Il dit combien de positions et
d'ouvertures le livre contiendrait ; *Créer le livre…* demande où écrire le fichier EPD, chaque position avec son
numéro de coup (`hmvc`, `fmvn`) et son ouverture en `c0`, et l'ajoute à la bibliothèque.

### Livres à partir des positions évaluées
<!-- en: books-from-the-evaluated-positions 82dd002c -->

*À partir des positions évaluées de Lichess…*, dans **Créer…**, fait un livre des positions que les joueurs de Lichess
avaient analysées : celles des lignes des ouvertures nommées et à un coup de celles-ci, chacune avec son évaluation et
sa profondeur. Elles viennent de la base d'évaluations de Lichess (CC0, 22,5 Go et 418 millions de positions) :
sa taille est demandée à database.lichess.org et annoncée avant tout téléchargement ; *Télécharger et lire* la lit à
mesure qu'elle arrive, et ne garde que les positions trouvées (quelques mégaoctets, dans le profil), pas le fichier.
*Lire un fichier déjà téléchargé…* lit à la place un `lichess_db_eval.jsonl.zst` du disque. Rien d'autre que la
demande du fichier ne quitte la machine. La lecture montre ce qui est lu et ce qui est gardé ; *Annuler*, une coupure du réseau ou
la fermeture du programme garde ce qui a été lu, et *Continuer* reprend de là (un fichier changé sur le serveur
entre-temps est relu depuis son début).

Une fois la lecture faite, le formulaire prend l'**évaluation** gardée, pour les Blancs (de +0.30 à +0.80 par défaut),
la **profondeur** minimale (30), les **demi-coups** depuis le départ (de 8 à 16), *Une position par variante nommée*
(celle qui est sur la ligne de la variante d'abord, puis l'évaluation la plus profonde, puis la plus proche du milieu
de la fenêtre), et le **nombre** de positions, réparties également sur les codes ECO quand davantage conviennent. Il
dit combien de positions et d'ouvertures le livre contiendrait et leur évaluation moyenne ; *Créer le livre…* écrit le
fichier EPD, chaque position avec son numéro de coup, son évaluation pour le camp au trait et sa profondeur (`ce`,
`acd`) et son ouverture (`c0`), et l'ajoute à la bibliothèque. *Relire* relit la base pour ses évaluations plus
récentes.

### Modifier un livre, et un livre qui apprend
<!-- en: editing-a-book-and-a-book-that-learns 85b7e316 -->

Un livre Polyglot de la bibliothèque peut être changé à la main. *Modifier…*, dans ses détails, ouvre **Livres › NAME ›
Modifier** à leur place (aussi Ctrl+K *Modifier le livre…*, pour le livre choisi dans la bibliothèque, ou pour le livre
que montre l'onglet Arbre de l'Échiquier, à sa position ; le bouton droit sur le nom d'un livre parmi les sources de
l'onglet Arbre a aussi *Modifier ce livre…*).

À gauche, un échiquier montre la position, et en dessous la ligne qui y mène : ← et → la parcourent, Retour arrière
revient en arrière, un clic sur un coup y va. Un coup joué sur l'échiquier mène à la position qui le suit, et est
ajouté au livre quand le livre ne l'a pas.

*Les coups du livre ici* liste les coups de la position, ceux qui ne pèsent rien compris :

- **Poids** : la fréquence à laquelle un moteur joue le coup face aux autres (d'autres programmes l'appellent la
  priorité ou la valeur du coup), de 0 à 65 535. Un clic dessus, ou des chiffres tapés pendant que son coup est
  choisi, puis Entrée, lui donnent un nouveau poids.
- **Part** : la part de son poids dans celui de la position, c'est-à-dire la fréquence à laquelle un moteur le tire.
- **Parties** : les parties de vos bases avec un arbre d'ouvertures qui le jouent, comme les compte l'onglet Arbre.
- **Principal** (M) donne au coup deux fois le poids du suivant, pour qu'un moteur le joue le plus. **Jamais** (N) le
  met à 0 : un moteur ne le joue plus, et il reste dans le livre pour mémoire.
- **+ un coup**, sous la liste (la touche + y mène), ajoute un coup tapé en SAN, avec le plus petit poids des autres
  coups de la position.

↑ et ↓ choisissent un coup, Entrée y entre, Suppr retire sa branche, Échap revient aux détails du livre.

Sous la liste :

- *+ La ligne de l'Échiquier* ajoute chaque coup de la partie de l'Échiquier qui manque au livre, pour les deux camps,
  chacun avec le plus petit poids des autres coups de sa position (1 quand elle n'en a aucun).
- *Retirer cette branche* retire le coup choisi et chaque position atteinte seulement par lui. Une position qu'atteint
  une autre ligne du livre reste.
- *Élaguer…* ouvre une feuille : les coups pesant moins d'un nombre donné, ou joués dans moins de parties de vos bases
  qu'un nombre donné, partent avec chaque position atteinte seulement par eux. Les coups mis à Jamais restent : ils
  sont gardés exprès. *Compter ce qu'il retire* dit combien d'entrées et de positions partiraient avant qu'*Élaguer* le
  fasse.
- *Fusionner…* ouvre une feuille : les parties d'un fichier PGN ou d'une de vos bases, jusqu'à une profondeur, les
  coups joués par assez de parties, pesés au nombre ou au score comme les pèse *Construire un livre Polyglot…* ; ou un
  autre livre Polyglot de la bibliothèque. Un coup trouvé dans les deux livres pèse la somme de ses deux poids (65 535
  au plus) ; les autres viennent avec le leur. *Compter ce qu'elle ajoute* dit combien de coups elle ajoute et repèse
  avant que *Fusionner* le fasse.

Rien n'est écrit tout de suite. Chaque modification attend dans la liste des modifications à écrire, sous les boutons ;
Ctrl+Z (*Annuler la dernière*) reprend la dernière, un élagage ou une fusion en entier. Ctrl+S (*Écrire le livre*)
écrit le livre avec elles ; le livre tel qu'il était est gardé à côté, sous le nom `NAME.bin.1`, et *Revenir à la
version d'avant* le remet en place (celui qu'il a remplacé est alors gardé à son tour sous le nom `NAME.bin.1`). Les
modifications non écrites attendent tant que RookStudio tourne : quitter l'éditeur les garde, et la bibliothèque marque
le livre d'un crayon. Un livre utilisé par un tournoi en cours, comme livre propre d'un participant ou comme ses
ouvertures, ou par la partie contre le moteur de la page Jouer, n'est pas écrit pendant qu'ils jouent : Ctrl+S le dit,
et le livre est écrit dès qu'ils se terminent.

**Un livre qui apprend.** Coché (*Il apprend de ses parties*, dans les détails du livre et à côté de l'éditeur), un
livre Polyglot apprend des parties qu'il joue comme livre propre d'un participant de tournoi ou comme ouvertures du
moteur de la page Jouer ; d'autres programmes l'appellent un livre d'apprentissage. Après chaque partie, chaque coup
qu'il a joué perd 10 % de son poids pour une défaite et 2 % pour une nulle, et gagne 5 % pour une victoire ; un coup ne
descend jamais sous 1, et un coup mis à Jamais reste à 0. Un petit poids garde sa fraction, pour qu'il apprenne aussi.
Ce qu'il a appris est gardé à part du livre, dans le profil (`book-learning/`), et joué à la place des poids propres du
livre partout où RookStudio le joue : le fichier du livre lui-même n'est jamais réécrit par l'apprentissage. L'éditeur
montre le poids appris dans la colonne *Poids*, celui du livre dans son infobulle, et liste ce qu'il a appris coup par
coup (« 4.Nf3 : 165 → 150, 3 défaites »), les plus grands changements d'abord. Un poids changé à la main remplace ce
qui a été appris de ce coup. *Oublier ce qu'il a appris* rend au livre ses propres poids ; Ctrl+Z l'annule tant que la
page est ouverte.

Un tournoi apprend avec les livres qui étaient cochés quand il a été créé. Un livre laissé décoché, le livre d'un test
rapide et les ouvertures d'un tournoi restent tels quels ; un tournoi joué sur une autre machine n'apprend rien au
livre. Rien ne quitte la machine.

Les livres CTG restent en lecture seule : *Pour les moteurs : créer un livre Polyglot…*, dans leurs détails, en donne
une copie Polyglot qui peut être modifiée.

### Livres CTG
<!-- en: ctg-books 38d39a96 -->

**Ajouter…** prend aussi un livre au format CTG : un `.ctg` avec ses
`.ctb` et `.cto` à côté, n'importe lequel des trois étant choisi. Il est seulement lu, jamais écrit. Sa page dit
combien de positions et de coups il contient, et combien de coups son auteur a marqués en vert (à jouer) et en rouge
(à éviter). Pour chaque position, le livre a ses coups, chacun avec son symbole (!, ?, !?, seul coup…), sa couleur,
l'évaluation de la position à laquelle il mène, et les parties derrière lui : combien, comment elles se sont
terminées, les classements des joueurs.

*L'ouvrir dans l'arbre* le montre dans l'onglet *Arbre* de la page Échiquier, parmi les sources : les coups de la
position affichée avec leurs parties, leur score, le classement moyen des joueurs qui les ont joués et leur
performance, et une colonne *Livre* avec leur couleur et leur symbole. Les coups verts viennent en premier ; les rouges
restent dans la liste, grisés. Les années et les parties de référence viennent des bases, pas du livre.

fastchess ne lit aucun livre CTG. *Pour les moteurs : créer un livre Polyglot…* en écrit une copie Polyglot (`.bin`)
et l'ajoute à la bibliothèque, pour les *Ouvertures* de la configuration et les livres propres des participants : ses
coups rouges sont écartés, et chaque coup pèse les points marqués par ses parties (deux pour une victoire, un pour une
nulle), le double pour un coup vert ; un coup qui n'a rien marqué est écarté. *Vérifier le livre* suit ses lignes
depuis la position initiale et dit combien de positions il a atteintes parmi celles que contient le livre, et si un
coup n'a pas pu être lu. Rien ne quitte la machine.

## Échiquier
<!-- en: board 0bbd00c9 -->

La page Échiquier montre une partie ou une position, venue de n'importe où : **A** sur n'importe quel échiquier du
programme (une partie de la mosaïque de l'onglet *Direct* ou celle suivie, l'échiquier de l'onglet *Parties*, de
l'onglet *Ouvertures*, d'une ouverture d'un livre) ouvre sa position ici et l'analyse ; sur la page Échiquier, A lance
et arrête l'analyse. *Revenir au tournoi* (ou *Retour*) ramène à la page d'où l'on vient. Son échiquier peut être
dessiné en 3D : voir [L'échiquier 3D](#léchiquier-3d).

L'échiquier est à gauche, avec les joueurs au-dessus et en dessous ; à droite, de haut en bas, l'analyse, les coups
(avec, en onglets, le tableau des coups, le bilan de la partie et les parties du fichier), et le graphe de la partie.
Le sous-titre de la page dit ce qu'est la partie : son événement et sa ronde, son résultat, sa cadence, son code ECO
et son ouverture, et comment elle s'est terminée.

Un coup se joue sur l'échiquier à la souris : un clic sur la pièce puis un sur sa case, ou la pièce glissée jusque-là.
Pendant qu'elle est glissée, elle suit le pointeur et la case où elle arriverait est teintée ; lâchée ailleurs, elle
revient, toujours prise, pour être jouée par un clic. Sur l'échiquier 3D, un fantôme translucide de la pièce suit le
pointeur, flottant au-dessus de l'échiquier et passant derrière les pièces devant lui, l'image restant telle quelle ; la
pièce elle-même bouge quand elle est lâchée.

### Ouvrir, coller et mettre en place une position
<!-- en: opening-pasting-and-setting-up-a-position 75b3ca00 -->

- **Ouvrir un PGN…** lit n'importe quel fichier PGN (un fichier peut aussi être déposé sur la fenêtre), en
  arrière-plan avec une barre de progression : un fichier de millions de parties prend quelques secondes, et ses
  parties sont listées dans un onglet à côté des coups, filtrées par ce qui est tapé (chaque mot trouvé dans les
  joueurs, l'événement, le lieu, la date, la ronde, l'ouverture, le code ECO ou le résultat). Un clic montre une
  partie. Les évaluations de ses coups dessinent le graphe : les commentaires de cutechess et de fastchess
  (`{+0.35/18 1.2s}`) et le `[%eval 0.35]` de lichess et de ChessBase (du point de vue des Blancs, `#-3` pour un mat)
  sont lus, les pendules de `[%clk 0:01:23]` aussi. Ses variantes sont gardées (voir [Variantes](#variantes)). Une
  partie dont la balise FEN ne peut pas être jouée est refusée, et les coups d'une partie s'arrêtent au premier qui ne
  peut pas être lu.
- **Coller** (Ctrl+V sur la page) lit le presse-papiers : un FEN, ou les quatre champs d'une ligne EPD ; un PGN d'une
  partie ou plus (listées comme celles d'un fichier) ; une liste de coups depuis la position initiale, en SAN avec ou
  sans numéros (`1. e4 e5 2. Nf3`) ou en UCI (`e2e4 e7e5`). Une position qui ne peut pas être jouée est refusée avec
  la raison (un roi manquant, un pion sur la première rangée, le camp qui n'a pas le trait en échec). Des droits de
  roque dont le roi ou la tour n'est pas sur sa case habituelle, ou écrits sous forme de colonnes (`HAha`), en font
  une position Chess960. Un fichier `.fen` ou `.epd` peut aussi être déposé.
- **Éditer la position** met en place une position sur l'échiquier : un clic pose la pièce choisie (un second clic
  l'enlève), un clic droit l'enlève ; le trait, le numéro du coup, les droits de roque (proposés seulement quand le
  roi et la tour sont là où ils doivent être), la case de prise en passant (seulement derrière un pion qui vient
  d'avancer de deux cases) et Chess960. Le FEN en dessous suit l'échiquier, et un FEN tapé là le règle. *Terminé* est
  proposé dès que la position peut être jouée, et la met sur l'échiquier.
- **Une partie d'une variante** (sa balise `Variant` l'une des sept de Lichess), ou un FEN que seule une variante écrit,
  s'ouvre selon ses règles dans une vue pour l'étude : voir [Les variantes des échecs](#les-variantes-des-échecs).
- *Copier le PGN* (à droite des onglets des coups) copie la partie affichée, avec ses balises, ses coups (les scores
  des moteurs en commentaires quand elle en a) et ses variantes. Ctrl+S, ou *Enregistrer la partie en PGN…* dans la
  palette de commandes, écrit la même chose dans un fichier. Les commentaires, les symboles ($1 ou !?), les flèches et
  les cases colorées, les pendules et les évaluations d'un fichier PGN ouvert sont gardés, et réécrits tels qu'ils ont
  été lus.
- **L'échiquier** : les boutons en dessous et ← → Origine Fin parcourent les coups, et F (ou le dernier bouton) le
  retourne ; un clic sur une pièce puis sur une case joue un coup (un pion qui est promu demande sa pièce). *Copier le
  FEN* copie la position.

### Les joueurs
<!-- en: the-players 1f4f551f -->

Au-dessus et en dessous de l'échiquier, quand la partie a des joueurs : le nom de chacun, l'évaluation de son dernier
coup par son moteur (le score des Blancs et la profondeur, en pastille), le coup qu'il a joué et le temps qu'il y a
mis, ou *au trait*, et à droite sa pendule après son dernier coup, encadrée tant qu'il a le trait. Les pendules sont
celles des `[%clk]` des coups quand la partie en a ; sinon elles sont reconstituées à partir de sa balise
`TimeControl` (`300+2`, `10+0.1` : secondes et incrément) et du temps de chaque coup, les coups du livre n'en prenant
aucun.

### Analyse
<!-- en: the-analysis 84f8b79a -->

Un moteur de la bibliothèque analyse la position affichée et suit l'échiquier (une partie d'une variante, par un
moteur qui connaît la variante : voir [Les variantes des échecs](#les-variantes-des-échecs)). La carte montre son
moteur, puis un bouton avec ses *Threads*, son *Hash* (0 : celui du moteur) et ses *Lignes* (MultiPV), qu'un clic
ouvre : les réglages propres à l'analyse, gardés pour la prochaine fois, qui ne changent ni le moteur de la
bibliothèque ni aucun tournoi (les autres valeurs d'options de la bibliothèque sont envoyées comme une partie les
envoie). À droite, les threads qu'utilise la page Échiquier sur ceux de la machine, dans la couleur d'avertissement
pendant qu'un tournoi tourne (son infobulle dit combien de threads prennent les parties du tournoi : l'analyse est en
concurrence avec elles). Dans l'espace Moteurs, la carte commence par *Analyser* (A) ; dans l'espace Échecs, ce bouton
est parmi les outils de la page.

La recherche s'affiche en tuiles (profondeur et seldepth, nœuds, vitesse, temps, accès aux tables, remplissage du
hash), les chances de gain, de nulle et de perte quand le moteur les donne (`UCI_ShowWDL`), et chaque ligne : son
score (celui des Blancs, le meilleur mis à part), sa profondeur et ses coups sur deux lignes de texte, en figurines
(voir [Apparence](#apparence)). Survoler un coup d'une ligne montre la position après lui sur l'échiquier, encadré ;
un clic joue la ligne jusqu'à ce coup. Le premier coup de chaque ligne est dessiné en flèche, la meilleure plus foncée
(**Réglages** > *Apparence* > *Les flèches de l'analyse sur la page Échiquier* les retire ; les lignes montrent
toujours les coups).

**Menace** (X) fait analyser la position, le trait passé, par un autre processus du moteur : le meilleur coup de
l'adversaire, s'il jouait de nouveau, dessiné en flèche rouge et écrit sous les lignes (aucun quand le camp au trait
est en échec).

L'analyse attend pendant qu'une autre page est affichée, et reprend quand la page Échiquier revient ; *Arrêter
l'analyse* (ou A) l'arrête, et un point sur le bouton *Échiquier* de la barre de navigation indique qu'elle tourne.
Son moteur ne fait pas partie des processus du tournoi : la fin d'un tournoi ne l'arrête pas. Une fois l'analyse
arrêtée, son moteur reste démarré pour la recherche suivante, avec sa table de hachage (et la mémoire GPU d'un moteur à
réseau) : le bouton d'alimentation à côté du moteur, *Décharger le moteur* (aussi dans la palette de commandes),
l'arrête, ainsi que celui de la menace.

### Analyser une partie entière
<!-- en: analysing-a-whole-game 1d1efe43 -->

**Analyser la partie** (G, dans l'en-tête du graphe ; dans l'espace Échecs, aussi dans les outils de la page) fait
analyser chaque position de la partie par le moteur d'analyse (ses threads et son hash, une ligne), en arrière-plan,
d'abord 20 ms chacune, puis de nouveau quatre fois plus longtemps à chaque passe (80 ms, 0,3 s, 1,3 s, 5 s…), jusqu'au
temps choisi avec la flèche à côté du bouton ou dans la palette de commandes (0,3 s, 1,3 s, 5 s, 20 s par position, ou
*jusqu'à l'arrêt*) : le graphe vient en une seconde ou deux et s'affine à chaque passe. Les positions vont de la
dernière à la première, ce qui laisse le hash du moteur garder ce qui vient après une position (mesuré : environ 16 %
plus près des longues recherches que de la première à la dernière, pour le même temps), la position de l'échiquier en
premier. L'en-tête du graphe indique la passe, le temps par position et la progression, et un mince liseré sous sa
bande des temps ce que chaque position a reçu ; *Arrêter* (ou G) l'arrête.

Chaque coup est jugé sur les chances de gain que son auteur a perdues, d'après les scores de l'analyse avant et après
lui (la mesure de lichess : 50 % à 0.00, environ 59 % à +1.00) : 10 points perdus font une imprécision (`?!`), 20 une
erreur (`?`), 30 une gaffe (`??`), marquées après le coup, sur le graphe et sur l'échiquier ; le coup que le moteur
aurait joué n'est jamais marqué. Un coup est jugé sur la dernière passe complète ; une marque que la dernière passe a
changée reste creuse jusqu'à ce que la suivante la confirme. N et Maj+N (ou les boutons à côté de la navigation) vont
au coup marqué suivant et au précédent.

Chaque passe complète est gardée avec la partie (dans `analyses/` dans le profil) : la même partie, rouverte depuis
n'importe où, la montre aussitôt, et G reprend à partir des passes terminées. L'analyse tourne sur son propre thread
avec son propre processus de moteur, ses threads comptés dans le budget de cœurs ; l'analyse de l'échiquier (A) la met
en pause, et quand A analyse une position de la partie plus longtemps que la passe ne l'a fait, sa valeur prend la
place de celle de cette position.

**Plusieurs analyses** : *+ Moteur*, dans la légende du graphe, fait analyser la partie par un autre moteur de la
bibliothèque en plus, aussi longtemps à chaque passe. Chaque analyse a sa couleur sur le graphe et sur l'échiquier
(son meilleur coup en flèche quand l'analyse de l'échiquier est arrêtée), sa ligne dans *Ce coup* et ses précisions
dans le bilan. Elles avancent ensemble passe par passe, toutes à la fois quand les cœurs le permettent, l'une après
l'autre sinon. Une analyse juge les coups (la première ; un clic droit sur une autre dans la légende en fait le juge,
ou la retire) ; une marque est creuse quand les analyses ne jugent pas toutes le coup de la même façon. Les chances de
gain comparent mieux les moteurs que les centipions, qui diffèrent d'un moteur à l'autre : elles prennent le WDL de
chaque moteur quand il en donne un.

### Le graphe de la partie
<!-- en: the-game-graph 14e02bad -->

Sous les coups, le graphe de la partie, le même que dans *Direct* et *Parties* :

- **Évaluation** : l'analyse qui juge, en aire blanche et noire (l'avantage des Blancs au-dessus de la ligne, celui
  des Noirs en dessous), chaque moteur qui a joué en courbe de sa couleur à ses propres coups, les autres analyses en
  courbes pointillées ; les coups marqués sur la courbe ; les valeurs au-delà de ±6 dessinées le long du bord dans la
  couleur d'avertissement. Sans analyse, l'aire est la moyenne des évaluations des deux moteurs.
- Les coups du livre hachurés, les phases sous l'axe (l'ouverture ; le milieu de partie à partir de la première
  position avec au plus 10 pièces en dehors des rois et des pions, ou moins de 4 sur une rangée du fond ; la finale à
  partir de 6 au plus, comme lichess découpe une partie), la zone que connaissent les tables teintée, les numéros des
  coups en bas.
- Sous l'axe, le temps de chaque coup : celui des Blancs vers le haut, celui des Noirs vers le bas.

Ses onglets : *Chances de gain* (d'après le WDL quand les moteurs le donnent, la formule de lichess sinon), *G/N/P*
(les parts que les moteurs ont données, les victoires des Blancs en bas), *Temps* (avec le temps de décision),
*Profondeur* (avec la seldepth), *Nœuds*, *Vitesse*, *Accès aux tables*, *Accord* (l'écart entre les évaluations des
deux joueurs, chaque coup contre le précédent, et celui des analyses à chaque position) et *Accord des PV* (combien de
demi-coups de la PV d'un moteur reprennent ce que celle de l'autre avait prévu) ; ceux pour lesquels la partie n'a pas
de valeurs sont omis, et ceux qui ne tiennent pas vont dans le menu `⋯`. Le survol indique le coup et ce que chaque
moteur a dit ; un clic ou un glissement va au coup. Un clic sur une courbe dans la légende la masque ou l'affiche ; la
flèche à droite replie le graphe.

### Ce coup
<!-- en: this-move 41d426ac -->

Sous les coups, à propos du coup affiché : ce qu'a dit le moteur qui l'a joué (son score, sa profondeur et sa
seldepth, son temps, ses nœuds, sa vitesse, ses accès aux tables, tels que le PGN les a), la ligne qu'il attendait
après lui, le verdict de chaque analyse (la part des chances de gain perdue, le jugement, le meilleur coup et son
score), et avec les tables de finales le résultat après le coup et si le coup a gardé celui d'avant. *Afficher* pose
une ligne sur l'échiquier sans toucher à la partie : la position après elle, l'échiquier encadré, et par-dessus ce
qu'est cette ligne. ← → Début Fin et les boutons sous l'échiquier parcourent alors la ligne ; Échap, un clic sur
l'échiquier ou sur un coup de la partie ramène la partie. Sur l'échiquier, le jugement du coup est un badge sur sa case, et la réponse que son moteur attendait une flèche en
pointillés.

### Variantes
<!-- en: variations 9c7bf428 -->

Un coup joué sur l'échiquier là où la partie a pris un autre chemin commence une variante : la partie reste telle
qu'elle était, avec ses analyses et son graphe. Les coups montrent les variantes entre parenthèses après le coup
qu'elles remplacent, imbriquées et numérotées ; un clic sur un coup y va, et *Revenir à la partie* ramène à la
position que la variante quitte. Un clic droit sur un coup d'une variante la promeut (elle devient la ligne dont elle
part, dont les coups après elle deviennent la variante), la supprime avec celles qui en partent, ou la copie.
*Copier le PGN* écrit les variantes, et celles d'un fichier PGN ouvert sont lues, imbriquées à n'importe quelle
profondeur, avec leurs commentaires et leurs symboles (un coup qui ne peut pas être joué ne termine que sa variante). Le graphe, les analyses et les
jugements sont ceux de la partie ; sur une variante, le graphe marque où elle quitte la partie. Sur l'Échiquier d'étude,
chaque variante commence sur une ligne à elle, dans la couleur de sa profondeur, et se replie (voir [Les outils de
l'annotateur](#les-outils-de-lannotateur)). D'autres parties peuvent devenir des variantes de celle-ci, ou être lues à
côté d'elle : voir [Fusionner et comparer des parties](#fusionner-et-comparer-des-parties).

### Les coups, le tableau et le bilan
<!-- en: the-moves-the-table-and-the-review 7880f8d8 -->

**Coups** écrit la partie en texte continu : figurines (voir [Apparence](#apparence)), les coups du livre grisés et
la fin du livre marquée, les jugements en couleur, le coup en cours encadré ; survoler un coup indique ce qu'a dit son
moteur et son jugement. **Tableau** liste chaque coup avec le score de son moteur (celui des Blancs), sa profondeur et
son temps, une barre pour le temps, les coups marqués en couleur.

**Bilan**, une fois la partie analysée : pour chaque camp sa précision (celle de lichess : celle de chaque coup
d'après les chances de gain qu'il a perdues, les coups des moments tendus pesant plus), ses imprécisions, erreurs et
gaffes, sa perte moyenne en centipions, la part de ses coups que l'analyse jouerait aussi, la profondeur et le temps
moyens de son moteur ; sa précision dans l'ouverture, le milieu de partie et la finale ; avec plusieurs analyses, les
précisions que donne chacune. Puis les moments clés, chacun à un clic : le tournant (le coup qui a perdu le plus, avec
le meilleur coup), les autres erreurs et gaffes, les moments où les deux moteurs étaient en désaccord de 1,5 pion ou
plus pendant deux coups de suite, le début de la finale et l'entrée dans les tables. *Qui l'a vu en premier* indique,
pour le tournant, à quel coup chaque moteur qui a joué et chaque analyse a donné pour la première fois un pion ou plus
au camp qui gagne. *Copier le PGN avec l'analyse* écrit la partie avec l'évaluation de chaque position (`[%eval]`),
les jugements en NAG et, après un coup marqué, la ligne que l'analyse préférait ; *Copier en BBCode* donne le bilan
pour un forum.

### Les tables de finales sur la page Échiquier
<!-- en: tablebases-on-the-board-page 721b71dd -->

Avec les dossiers Syzygy de la configuration (*Adjudication* > tables de finales), la page Échiquier interroge les
tables pour chaque position de la partie : le graphe teinte la zone que connaissent les tables, *Ce coup* indique le
résultat après le coup et si le coup a gardé celui d'avant ou l'a gâché, et le bilan marque où les tables prennent le
relais. Chaque position est interrogée comme si une prise ou un coup de pion venait d'être joué, ce qui est exact sauf
là où la règle des 50 coups est proche. Les tables sont celles du processus du programme : elles ne sont pas
interrogées pendant qu'un tournoi y joue.

### Jouer une partie depuis une position
<!-- en: playing-a-game-from-a-position 8e660482 -->

**Jouer une partie…** joue une partie depuis la position de l'échiquier entre deux moteurs de la bibliothèque, ou entre
vous et l'un d'eux (voir *Humain* plus bas) (*Blancs* et *Noirs*, `<->` les échange avec leurs pendules), avec une
pendule pour chacun (des minutes et un incrément en secondes ; *La même pour les deux*, ou une chacun pour un handicap
de temps), et, si c'est coché, une seconde partie avec les couleurs inversées. Les moteurs sont lancés avec les valeurs
d'options de la bibliothèque, un moteur WinBoard par l'adaptateur. L'échiquier suit la partie au fil du jeu (revenir en
arrière arrête de la suivre jusqu'à ce que sa fin soit de nouveau atteinte, ou qu'on clique sur *Revenir au coup en
cours*), avec les pendules, la recherche du camp au trait et *Arrêter*, qui termine la partie sans résultat. Une partie
se termine par mat, pat, matériel insuffisant, la règle des 50 coups, une triple répétition, un coup illégal, un moteur
qui s'arrête, ou une perte au temps (la pendule accordant 0,1 s pour que le coup arrive). Chaque partie est ajoutée,
quand elle se termine, à un fichier PGN dans `games/` dans le profil (nommé d'après la date et les moteurs, avec une
balise `Termination`), que *Ouvrir les parties* liste sur l'échiquier.

Les parties sont jouées par le client de moteurs propre à RookStudio, à l'écart de tout tournoi : elles tournent
pendant qu'un tournoi joue, sans y toucher. Leurs threads (le plus grand nombre des deux moteurs, puisqu'ils jouent à
tour de rôle) comptent dans le budget de cœurs ; quand les parties des tournois en cours et l'analyse remplissent déjà
la machine, la carte le dit et propose *Jouer quand même* au lieu de *Jouer*. L'analyse s'arrête quand une partie
commence, car elle serait en concurrence avec ses moteurs.

Pour plus de deux parties, **Un tournoi depuis cette position…**, dans la même carte, fait de la position les
ouvertures du prochain tournoi : les coups qui y mènent sont écrits dans un livre PGN dans `books/` du profil, et la
page Nouveau tournoi s'ouvre avec lui dans *Ouvertures*, dans l'ordre, et les deux moteurs de la carte comme A et B
d'un match. Chaque ouverture est jouée deux fois, couleurs inversées, aussi souvent que le nombre de parties du tournoi
le dit. Quand des coups sont joués depuis la position dans la partie et ses variantes (les coups candidats d'une étude,
joués sur l'échiquier ou lus dans un PGN), **Un tournoi de ses N coups…** donne à chacun une ouverture à part entière :
chaque candidat est joué aussi souvent que les autres, et l'onglet *Ouvertures* du tournoi donne les résultats de
chacun. La palette de commandes propose les deux.

**Humain**, en tête des listes *Blancs* et *Noirs*, c'est vous : vous jouez ce camp vous-même ; vos coups se jouent sur
le plateau à la souris, sur le plateau à plat comme sur le plateau 3D (un pion qui atteint la dernière rangée demande sa
pièce). Le plateau se retourne pour mettre votre camp en bas à chaque partie (*Retourner* le tourne toujours), ne prend
vos pièces qu'à votre tour (la carte affiche *À vous de jouer*), et un clic pendant que vous regardez un coup précédent
le ramenez à la partie. Votre pendule tourne comme celle d'un moteur, perte au temps comprise : donnez-vous plus de
temps qu'au moteur en décochant *La même pour les deux*. Pendant que vous jouez, ce que pense le moteur est gardé de
côté (son score, sa profondeur et sa ligne, donc aussi la barre d'évaluation et la courbe du graphe) ; la partie
terminée les a, prête pour *Analyser la partie*. *Abandonner la partie* la termine à tout moment, gagnée par le moteur ;
avec une seconde partie, celle-ci suit, votre couleur inversée. Vos parties sont enregistrées sous votre nom de session,
et seul le moteur compte dans le budget de cœurs. On ne peut pas reprendre un coup, et le moteur joue à pleine force
sauf si sa fiche en règle une plus faible (`UCI_LimitStrength` et `UCI_Elo`, ou `Skill Level`, s'il les a).

Dans une vue pour l'étude, la carte mène aussi à la page Jouer : une partie à vous contre un moteur à la force que vous
choisissez, avec ses ouvertures, un handicap, des reprises et des indices, ses aides masquées jusqu'à la fin (voir [La
page Jouer](#la-page-jouer)).

### L'Échiquier d'étude
<!-- en: the-study-board 165eb3bd -->

Dans une vue dont l'Échiquier est *Pour l'étude* (voir [Vues](#vues)), la page Échiquier est l'endroit où les parties
se lisent et s'écrivent. L'échiquier est à gauche ; à droite, le bandeau de la partie, puis six onglets, Alt+1 à
Alt+6 :

- **Notation** : la ligne de titre de la partie et ses en-têtes (voir [En-têtes](#en-têtes)), puis les coups, leurs
  commentaires, symboles et variantes, écrits sur place (voir [Notation](#notation)) ; le tableau des coups et le bilan
  sont dans des onglets à eux (voir [Le bilan d'une partie](#le-bilan-dune-partie)) ;
- **Analyse** : jusqu'à quatre moteurs côte à côte (voir [Plusieurs moteurs côte à
  côte](#plusieurs-moteurs-côte-à-côte)), et le cloud et les tables de finales de Lichess quand vous les avez choisis
  (voir [En ligne pour l'analyse](#en-ligne-pour-lanalyse)), avec le graphe de la partie ;
- **Arbre** : les coups joués depuis la position dans vos bases, vos livres et sur Lichess (voir
  [L'onglet Arbre](#longlet-arbre)) ;
- **Références** : les parties les plus fortes de la position (voir [Parties de référence](#parties-de-référence)) ;
- **Questions** : l'assistant (voir [Questions](#questions)) ;
- **Finales** : ce que les tables de finales disent de la position, une fois qu'il reste sept pièces ou moins (voir
  [L'onglet Finales](#longlet-finales)).

Le bandeau au-dessus des onglets dit d'où vient la partie et ce qu'elle est devenue : *Enregistrer* (Ctrl+S) avec son
état (*Modifiée : 2 modifications*, puis *Enregistrée dans « Mega »*), la place de la partie dans la liste
d'où elle vient avec la partie précédente et la suivante (Ctrl+← et Ctrl+→), et *Récentes* (voir [Les parties
récentes et la liste](#les-parties-récentes-et-la-liste)). Avec une bibliothèque vide, les onglets Analyse, Questions
et Bilan proposent de télécharger Gaia en un clic. *Exporter…*, sous l'échiquier, fait de la partie une page à
rejouer, un diagramme, un GIF animé ou un PDF ; <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>C</kbd> copie le diagramme de la
position (voir [Exporter et imprimer](#exporter-et-imprimer)).

Un coup se tape aussi bien qu'il se joue : sa première lettre ouvre un champ au-dessus des onglets, qui propose les
coups légaux commençant ainsi, dans les lettres de pièces de la langue de l'interface : K Q R B N en anglais et en
chinois, R D T F C en français, K D T L S en allemand, R D T A C en espagnol et en italien, R D T B C en portugais du
Brésil, Кр Ф Л С К en russe. Les lettres anglaises sont toujours lues aussi : `Ng` propose les mêmes coups que le `Sg`
allemand. Une lettre à deux sens propose les deux : en français, en espagnol, en italien et en portugais, R donne
d'abord les coups du roi, puis ceux de la tour, marqués *tour (en anglais)* ; en russe, К donne les coups du cavalier
et ceux du roi, Кр ceux du roi seulement. Les cases où vont les coups proposés sont pointées sur l'échiquier, la flèche
du premier dessinée : ↑ et ↓ en choisissent un autre, Entrée joue celui choisi, un clic joue n'importe lequel, et
`0-0` est aussi le roque. Le même champ prend les coups des exercices de la page Entraînement (les problèmes, vos
erreurs, deviner les coups, les finales) et des parties de la page Jouer. L'interface écrit les coups dans les mêmes
lettres (la notation quand *Figurines dans la notation* est désactivé, les lignes des moteurs, le bilan) ; le PGN
garde le SAN anglais, comme le lit tout programme, et les commentaires de l'assistant gardent les lettres de leur
propre langue. Les lettres de l'Échiquier des moteurs passent alors sous Alt : Alt+F retourne l'échiquier, Alt+A lance
ou arrête l'analyse, Alt+X montre la menace, Alt+G analyse la partie, Alt+N et Alt+Maj+N vont au coup suivant et au
coup précédent marqués par l'analyse.

### Plusieurs moteurs côte à côte
<!-- en: several-engines-side-by-side 43f5e1fe -->

Dans l'onglet Analyse de l'Échiquier d'étude, jusqu'à quatre moteurs de la bibliothèque analysent la position ensemble,
chacun dans une carte : sa couleur et son nom, son évaluation (celle des Blancs), sa profondeur et sa seldepth, sa
vitesse et ses threads, sa meilleure ligne, et ses autres lignes repliées en une seule (un clic les déplie). Survoler
un coup d'une ligne montre la position après lui sur l'échiquier ; un clic joue la ligne jusqu'à ce coup.
**+ Un moteur** liste les moteurs de la bibliothèque, ceux de l'analyse cochés (↑ ↓ en choisissent un, Entrée
l'ajoute), et *Télécharger un moteur…*, les moteurs populaires de la page Moteurs ; un moteur ajouté cherche aussitôt.
Alt+A, ou *Analyser*, les lance et les arrête tous, et les moteurs sont gardés pour la prochaine fois.

Sur l'échiquier, le meilleur coup de chaque moteur est une flèche de sa couleur : bleu foncé, orange clair, bleu canard
et gris, du premier moteur au quatrième, de clartés différentes aussi. Les moteurs qui jouent le même coup partagent
une flèche, de la couleur du premier d'entre eux, avec leur nombre à côté de son départ. La ligne en haut de l'onglet
dit la même chose en mots : quels moteurs sont d'accord, sur quel coup, et l'écart entre leurs évaluations
(*7…Fe7 pour Stockfish et Gaia · 7…Db6 pour Leela · leurs évaluations à 0.11 près*), ou le mat que voit un moteur ;
aucune couleur n'a à être distinguée. Avec un seul moteur, les flèches sont celles de ses lignes, comme sur
l'Échiquier des moteurs.

**Threads** : l'analyse a un seul nombre de threads, réglé depuis la pastille du haut (*24 / 32 threads*), partagé à
parts égales entre ses moteurs. Le menu d'un moteur (`…`) règle ses lignes, son hash et, à la main, ses threads, que le
partage des autres laisse alors de côté. Un moteur qui cherche sur une carte graphique (*Utilise un GPU* coché dans la
bibliothèque, ou un moteur comme Lc0 dont l'option *Backend* nomme un backend GPU) garde ses propres threads, et le
partage ne les compte pas. Un tournoi qui tourne sur cet ordinateur garde ses cœurs : l'analyse prend au plus ce que
laissent ses parties, et la pastille dit combien elles en prennent. Ces réglages sont propres à l'analyse : ni le
moteur de la bibliothèque ni un tournoi ne les voient.

**Le premier moteur** est celui de l'analyse : le bilan de la partie (Alt+G), la menace (Alt+X, ou le menu du premier
moteur), les questions et les commentaires de l'assistant l'utilisent. Un moteur glissé par son nom sur un autre prend
sa place, et en haut il devient le premier ; *En faire le premier*, dans son menu, fait de même. Quand la partie a une
analyse par le nouveau premier moteur, cette analyse juge les coups et dessine la courbe du graphe de la partie. Les
évaluations que chaque moteur a données des positions de la partie qu'il a cherchées s'affichent sur le graphe en
ligne fine de sa couleur (*analyse en direct*), celles du premier moteur en courbe tant que la partie n'a pas
d'analyse.

Pendant qu'une de vos parties se joue sur Lichess, tous les moteurs s'arrêtent aussitôt, et l'Échiquier d'étude ne
montre aucune de leurs flèches (voir [Fair-play](#fair-play)). *Décharger les moteurs de l'analyse*, dans le menu d'un
moteur ou dans la palette de commandes, termine leurs processus. Chaque geste de l'onglet est dans la palette de
commandes (Ctrl+K) : un moteur ajouté, mis en premier ou retiré, ses réglages, les threads de l'analyse.

### Un moteur gardé sur une position, le coup suivant, tous les coups
<!-- en: an-engine-kept-on-a-position-the-next-move-every-move fa85c1b2 -->

La carte de chaque moteur dans l'onglet Analyse de l'Échiquier d'étude a trois gestes de plus. **Garder ici** (Alt+P
pour le premier moteur) laisse le moteur sur la position affichée pendant que vous parcourez la partie : sa carte dit
où il est (*Gardé : après 7…Cfd7, trait aux Blancs · l'échiquier est ailleurs*), ses lignes restent celles de cette
position, et **Y revenir** y ramène l'échiquier, où le moteur suit de nouveau l'échiquier ; les autres moteurs
suivent l'échiquier. Pendant que vous êtes dans une arène Lichess, Alt+P reste la pause de l'arène.

**Sans ce coup**, sous la meilleure ligne, écarte ce coup de la recherche du moteur (le *searchmoves* de l'UCI) : sa
carte montre le coup suivant et sa ligne, et son retard sur le meilleur. Plusieurs coups peuvent être écartés à la
suite ; chacun revient depuis sa pastille (*sans 8.h4 ×*). Une recherche avec des coups écartés n'est pas la valeur de
la position : la barre d'évaluation, les verdicts des moteurs, le graphe et les analyses gardées la laissent de côté.

**Tous les coups** (Alt+E) cherche tous les coups légaux à la fois, un quart de seconde chacun (3 à 20 secondes), puis
revient aux lignes de l'analyse. Il laisse un tableau des coups, le meilleur d'abord, chacun avec son évaluation (celle
des Blancs) et ce qu'il fait : une prise, un échec, un roque, une menace qu'il crée (*menace 9.Fxh7+*), une pièce qu'il
met en prise (*met le cavalier en prise (8…Fxg5)*) ou la réponse qui le réfute. Un clic joue un coup. Alt+E une seconde
fois le ferme.

**Copier les lignes** met les lignes du moteur dans le presse-papiers, avec le moteur, la profondeur et le FEN, avec
les lettres de pièces de l'interface ; *Copier les lignes en anglais*, dans le menu du moteur, pour un forum lu partout.
Chaque geste est aussi dans Ctrl+K.

### À quel point une position est tranchante
<!-- en: how-sharp-a-position-is 306d629e -->

À côté des lignes de chaque moteur, un mot dit à quel point la position est difficile à jouer pour le camp au trait :
**calme** (quatre coups ou plus tiennent, l'évaluation stable), **technique** (deux ou trois tiennent), **tranchant**
(un seul tient, ou l'évaluation bouge de 0,75 ou plus d'une profondeur à la suivante), **très tranchant** (les deux).
Un coup tient quand il reste à moins de 0,50 du meilleur, garde une évaluation gagnante, ou garde le verdict des
tables. Les mots qui suivent disent combien de coups ont été comptés et lesquels : les lignes affichées (il en faut au
moins trois pour les compter), ou tous les coups légaux une fois que *Tous les coups* les a pesés.

### Coups pratiques
<!-- en: practical-moves f40649fa -->

Sous les moteurs, *Contre un humain de 1500, rapide* (le niveau et la vitesse gardés d'une fois sur l'autre) cherche le
coup pratique : parmi les coups que le premier moteur place à moins de 0,3 pion de son meilleur (ou, une fois que les
tables connaissent la position, ceux qui gardent leur verdict), celui qui marque le plus contre un joueur de ce niveau,
dans les parties de ce niveau. Avec un compte Lichess associé, les parties sont celles de l'explorateur de Lichess au
groupe de classement et à la vitesse du niveau (*Lichess 1400–1600, rapide*) ; sans compte, celles de vos bases dont le
classement moyen des joueurs est dans la tranche du niveau, quelle que soit leur vitesse. Le score d'un coup compte à
partir de 200 parties au niveau ; hors des parties connues, le coup pratique est celui qui laisse à l'adversaire le
moins de bonnes réponses, selon le moteur : un moteur à part, sur un thread, cherche les réponses de chaque candidat,
et le tableau dit combien tiennent (*2 sur 31*). Jamais un coup perdant.

Le tableau donne chaque candidat, son évaluation par le moteur (celle des Blancs), son score contre ce niveau et ses
parties à ce niveau, le meilleur du moteur marqué *meilleur* et le coup pratique *pratique* ; une fois Maia-3 dans
votre profil, une colonne *Joué à 1500* donne la part des joueurs du classement de la page Jouer qui joueraient chaque
candidat (*46 %* : 46 % des joueurs à 1500 le joueraient ; voir [Un adversaire qui joue comme un
humain](#un-adversaire-qui-joue-comme-un-humain)), hors Chess960. Sur l'échiquier, le coup pratique est la flèche
bleue, le meilleur du moteur la grise. Une phrase résume, fidèle aux chiffres : *Le coup
pratique : 4.Cg5 — à 0.13 du meilleur coup du moteur, et 58 % attendus à ce niveau.* Quand les parties le montrent,
elle continue avec la réponse la plus jouée au niveau le long de la ligne et ce qui la punit, la réponse du moteur :
*Après 4…d5 5.exd5, la réponse la plus jouée à 1500 est 5…Cxd5? (46 % pour les Noirs), que 6.Cxf7 punit.* Les coups
pratiques demandent l'analyse en cours (Alt+A). Ce qui quitte la machine : avec un compte associé, la position et le
niveau, vers l'explorateur de Lichess ; sans compte, rien. Verrouillé avec l'onglet Analyse pendant qu'une de vos
parties se joue sur Lichess.

### La disposition de la page Échiquier
<!-- en: the-board-pages-layout d2c56acd -->

*Disposition*, à côté de *Récentes* au-dessus des onglets (et dans Ctrl+K, *Disposition : …*), agence l'Échiquier
d'étude :

- *Un onglet à la fois* : la notation est le premier des six onglets, comme avant ;
- *Coups sur analyse* : la notation au-dessus des cinq autres onglets, les deux en vue ;
- *Côte à côte* : la notation et les autres onglets côte à côte, à droite de l'échiquier ;
- *L'échiquier au milieu* : la notation à gauche de l'échiquier, les autres onglets à sa droite.

Les poignées entre l'échiquier et les panneaux, et entre la notation et les autres onglets, se glissent : l'échiquier
grandit ou rapetisse, la notation prend plus ou moins de place. La disposition et ses parts sont gardées dans la vue, si
bien que chaque vue garde les siennes ; une vue qui a la page Analyse commence avec *Coups sur analyse*, les autres avec
des onglets. Une fenêtre trop étroite pour deux panneaux à côté de l'échiquier revient à un onglet à la fois, et le dit,
jusqu'à ce qu'elle soit plus large. Aucun panneau ne flotte jamais à part.

### Échiquiers électroniques
<!-- en: electronic-boards f3eec68c -->

Un échiquier DGT (aussi appelé e-board) suit l'Échiquier d'étude : les coups joués avec ses pièces entrent dans la
partie comme ceux de la souris, un coup défait sur l'échiquier revient aussi en arrière dans la partie, et un autre coup
joué alors fait une variante.

- **Le brancher.** Un échiquier DGT en USB est proposé dans le coin de la fenêtre dès qu'il est branché : *L'utiliser*
  (Entrée). Aucun autre port série n'est jamais ouvert sans votre clic : *Tester*, dans *Réglages › Échiquier
  électronique*, demande à un port s'il mène à un échiquier DGT. Un échiquier DGT Bluetooth est d'abord appairé dans les
  réglages du système ; il apparaît alors comme un port de plus (Linux : */dev/rfcomm…* ; Windows : son port COM ;
  macOS : */dev/cu.DGT…*).
- **Sous Linux**, le port de l'échiquier appartient à un groupe (*uucp* sous Arch et Fedora, *dialout* sous Debian et
  Ubuntu). Si le système le refuse, l'Échiquier dit quel groupe : ajoutez-vous-y (`sudo usermod -aG uucp $USER`), puis
  fermez votre session et rouvrez-la. RookStudio ne lance jamais sudo lui-même.
- **La pastille** sur la ligne de titre de l'Échiquier dit d'un coup d'œil l'état de l'échiquier DGT : *Connexion…*,
  *DGT · 99 %* (sa batterie), ou combien de cases diffèrent. Un clic ouvre son détail dans la colonne : son numéro, son
  micrologiciel, son port, sa batterie, le sens dans lequel il est posé, *Tourner l'échiquier* et *Déconnecter*.
- **Quand les deux échiquiers diffèrent**, l'écran montre les cases à rectifier : la pièce à poser dessinée en
  transparence dans un anneau vert en pointillés, un anneau rouge autour d'une pièce à enlever, un orange autour d'une
  autre pièce. Aucun coup n'est pris en compte sur l'échiquier tant que ses pièces ne sont pas placées comme celles de
  l'écran ; quand elles le sont, un son bref et une ligne verte le disent. Après un clic ailleurs dans la partie, un
  retour à un coup précédent ou une nouvelle partie, l'échiquier est d'abord à remettre en place. *Prendre la position
  de l'échiquier…* ouvre plutôt l'éditeur de position avec ses pièces ; *Masquer* (Échap) range le bandeau dans la
  pastille.
- **Un coup est pris en compte** une fois que les pièces sont restées immobiles 0,3 s (*Réglages › Échiquier
  électronique* : aussitôt, ou après 1 s) : une pièce glissée sur l'échiquier ou tenue au-dessus d'une case ne fait
  aucun coup. Le roque se fait roi d'abord ou tour d'abord, une prise avec la pièce prise enlevée avant ou après, et la
  pièce posée sur la dernière rangée décide de la promotion. Un coup que les règles interdisent est nommé, et rien
  n'entre dans la partie.
- **Mettre en place une position.** Tant qu'un échiquier DGT est connecté, l'éditeur de position (*Éditer la position*)
  suit ses pièces : posez-les sur l'échiquier et l'écran les montre aussitôt. L'échiquier ne sait pas qui a le trait : N
  le change. Un clic sur l'échiquier de l'éditeur le rend à la souris (*Source* : *La souris*, *L'échiquier
  électronique*). Entrée vaut *Terminé*, Échap *Annuler*. *Prendre la position de l'échiquier…*, dans le bandeau des
  différences, l'ouvre aussi.
- **Débranché pendant une partie**, l'échiquier laisse la partie continuer à l'écran ; il est reconnecté de lui-même à
  son retour, et sa position est comparée à celle de la partie. Le dernier échiquier utilisé est reconnecté chaque fois
  qu'il est là (sauf si *Reconnecter cet échiquier* est décoché). Sa batterie fait l'objet d'un avertissement à 20 % et
  à 10 %.

- **Jouer contre un moteur ou sur Lichess.** Vos coups faits sur l'échiquier sont joués comme un clic les joue : au
  moteur à votre tour, à Lichess aussitôt (une partie par correspondance attend toujours Entrée). Le coup de
  l'adversaire s'affiche en grand au-dessus des onglets, en flèche en pointillés sur l'échiquier et dans la pastille
  (*DGT · coup adverse*), jusqu'à ce que vous le jouiez pour lui sur l'échiquier ; un autre coup fait pour lui est
  nommé, et rien n'est envoyé tant que les deux échiquiers diffèrent. Contre un moteur, votre pendule ne part qu'une
  fois son coup en place sur l'échiquier. Un coup repris sur l'échiquier ne reprend rien dans la partie : *Reprendre*
  (Ctrl+Z) le fait, contre un moteur. Le verrouillage du fair-play sur Lichess ne change pas : l'échiquier montre la
  position de la partie, rien d'autre.
- **Une pendule DGT** (DGT 3000) branchée sur l'échiquier montre les pendules de la partie contre un moteur ou sur
  Lichess, et le coup de l'adversaire avec un bip jusqu'à ce que vous le jouiez sur l'échiquier. Mettez-la d'abord dans
  son option 25 (allumez-la, choisissez 25 avec + et −, confirmez avec le bouton du milieu) : hors de celle-ci, elle
  refuse les temps, et l'Échiquier le dit. Le temps des Blancs est à sa gauche (*Réglages › Échiquier électronique*, ou
  Ctrl+K *Pendule DGT : échanger les côtés des Blancs et des Noirs*). Dans une partie saisie sur l'échiquier, la pendule
  décomptant d'elle-même (toute option sauf 25), chaque pression sur son levier écrit le temps restant du camp qui a
  appuyé dans le coup qui vient d'être joué ([%clk]). Le détail de l'échiquier montre les temps de la pendule.

### Notation
<!-- en: notation 18ec258b -->

La notation s'écrit sur place, sans boîte de dialogue :

- **Commentaires** : Entrée écrit un commentaire après le coup affiché, Maj+Entrée un commentaire avant lui ; Entrée le
  garde, Échap l'abandonne. Un clic sur un commentaire va à son coup, un double clic le corrige. Un commentaire peut
  s'écrire en plusieurs langues (voir [Un commentaire en plusieurs langues](#un-commentaire-en-plusieurs-langues)).
- **Symboles** : `!` et `?` tapés posent le symbole du coup, et un second signe juste après forme la paire (`!!`, `??`,
  `!?`, `?!`) ; `=`, `~` et des paires comme `+=`, `=+`, `+/-`, `-/+`, `+-`, `-+` posent celui de la position (égale,
  peu claire, avantage des Blancs ou des Noirs, léger, net ou décisif). La barre au-dessus des coups a tous les
  symboles standard en trois groupes : le coup (seul coup, nouveauté aussi), la position (avec compensation aussi) et le
  jeu, replié sous *Plus…* : l'initiative, l'attaque, le contre-jeu, l'avantage d'espace, l'avance de développement, le
  zugzwang, le zeitnot, avec l'idée, dirigé contre, mieux était, moins bon était. Le symbole d'un camp va au camp qui
  vient de jouer (zugzwang : au camp au trait), Maj+clic à l'autre ; l'infobulle de chacun donne son nom et son numéro
  standard, et Ctrl+K le trouve par son nom (*Symbole : avec l'initiative*). *Mieux était*, *avec l'idée* et leurs
  semblables s'affichent devant leur coup, comme les livres les impriment, et s'écrivent après lui dans le PGN. Un
  symbole posé de nouveau est retiré ; survoler un coup nomme ses symboles.
- **Liens** : Ctrl+L pendant qu'un commentaire est tapé ouvre une carte sous lui : une partie à citer (celle choisie
  dans la liste d'une base, ou une partie récente), une page web avec ses mots et son adresse, ou une image (voir [Une
  image dans un commentaire](#une-image-dans-un-commentaire)), ← → passant de l'un à l'autre. Dans la notation, une
  partie citée est une pastille avec ses joueurs, son événement et son année : survolée, elle dit sa date,
  sa ronde et sa base, et un clic l'ouvre sur l'Échiquier à son coup, Ctrl+Tab ramenant ici ; une partie que sa base
  n'a plus sous son numéro est cherchée par ses joueurs, sa date et sa ronde dans vos bases. Une page web est une
  pastille avec son site, son adresse lue au survol avant qu'un clic l'ouvre dans votre navigateur. Dans le PGN, une
  page web s'écrit avec ses mots suivis de l'adresse entre chevrons, et une partie citée avec ses mots et une commande
  `[%rs game …]`, lisible par n'importe quel programme.
- **Variantes** : un coup autre que celui de la partie, joué sur l'échiquier ou tapé, commence une variante. Avec Maj
  enfoncée pendant le coup, les coups qui le suivent sont remplacés ; avec Ctrl, une question : une variante, une
  nouvelle ligne principale, ou les coups suivants remplacés (Échap ne joue rien). *Demander quoi faire d'un coup qui
  s'écarte de la partie* (*Réglages* > *Apparence*) pose la question à chaque fois.
- **Suppr** supprime les coups à partir de celui affiché ; **Alt+↑** remonte la variante, jusqu'à la ligne principale.
- **Une feuille de partie** : un coup tapé qui ne peut pas être joué est gardé tel qu'écrit avec Tab, et reste en attente
  en orange avec ceux d'après jusqu'à ce qu'il soit réparé (voir [Une feuille de partie saisie, et les parties d'un
  événement](#une-feuille-de-partie-saisie-et-les-parties-dun-événement)).
- **Les longues parties annotées** : les variantes dans une couleur par profondeur et repliées, les diagrammes (Ctrl+D),
  les coups nuls (Alt+0), la partie commencée à un coup plus tardif et l'orthographe des commentaires (voir [Les outils
  de l'annotateur](#les-outils-de-lannotateur)).
- **Dans une longue partie** : ↓ entre dans la variante qui remplace le coup suivant, ↓ de nouveau dans la suivante à
  côté d'elle, et ↑ revient à la ligne qu'elle quitte (la ligne choisie de l'onglet Arbre garde ↑ ↓). **Ctrl+G** va à
  un coup par son numéro : `34` celui des Blancs, `34…` ou `34b` (34n aussi) celui des Noirs, dans la ligne affichée.
  **Ctrl+F** trouve un coup tel que la notation l'écrit (Dc2 dans les lettres de votre langue, `Qc2` dans les lettres
  anglaises) ou un mot des commentaires, dans les variantes aussi : Entrée le suivant, Maj+Entrée le précédent, Échap
  ferme la recherche. *La molette sur l'échiquier parcourt les coups* (*Réglages* > *Apparence*) fait parcourir les
  coups à la molette.
- **Ctrl+Z** annule chaque modification (un coup, un commentaire, un symbole, une flèche ou une case, un en-tête) et
  **Ctrl+Y** la rétablit ; une ligne sous la notation dit ce qui a été fait et comment l'annuler.

*Figurines dans la notation* (*Réglages* > *Apparence*) montre les pièces en figurines. Les commentaires de
l'assistant s'affichent à part des vôtres, en gris bleu et en italique, après une bulle, ou dans un encadré sous son nom
après un commentaire qui était déjà là (voir [Les commentaires de l'assistant](#les-commentaires-de-lassistant)).
Quand vos études de théorie commentent la position affichée, *Théorie · 3* au-dessus des coups mène à leurs notes dans
l'onglet Arbre (voir [Études de théorie](#études-de-théorie)).

**La partie d'un tournoi**, dans l'un ou l'autre style de son PGN (le `{+0.35/18 1.234s, n=…}` de fastchess ou les
`[%eval]`, `[%clk]` et `[%emt]` du style ChessBase), qu'elle soit ouverte depuis son fichier, depuis une base qui l'a
importée ou depuis un tournoi lu comme une base, montre les commentaires de ses moteurs condensés : à côté de chaque
coup, en petit et en gris, l'évaluation qu'a donnée son moteur (pour les Blancs, comme la barre et la courbe) et sa
profondeur, *+1.44/22*, la fin du livre marquée. Survoler un coup dit le reste : son moteur et son camp, l'évaluation de
son côté aussi, la profondeur et la profondeur sélective, le temps et le moment où il s'est décidé pour le coup, les
nœuds et la vitesse, les accès aux tables, ses chances de gain, de nulle et de perte, et la ligne qu'il attendait après
lui, écrite en coups. Le bouton droit sur le coup montre cette ligne sur l'échiquier, en fait une variante à partir de
l'endroit où la partie l'a quittée (Ctrl+Z la retire), ou copie le commentaire du moteur tel quel. La ligne sous les
coups choisit ce qui s'affiche à côté d'eux : l'évaluation et la profondeur, le temps aussi, ou rien (Ctrl+K aussi). Le
PGN ne change pas : Ctrl+S et *Copier le PGN* réécrivent le commentaire de chaque moteur tel qu'il a été lu, chaque
champ gardé, tant que les données du coup sont les mêmes.

### Un commentaire en plusieurs langues
<!-- en: a-comment-in-several-languages d057e37d -->

Un commentaire peut s'écrire en plusieurs langues, pour les lecteurs de chacune (d'autres programmes appellent cela des
commentaires multilingues). Rien n'est traduit : chaque texte est celui que quelqu'un a écrit.

- **La lecture.** La notation montre le commentaire dans la langue de l'interface, sinon en anglais, sinon dans la
  première langue où il a été écrit ; un texte écrit sans langue s'affiche pour tout lecteur, avant lui. De petites
  pastilles après le commentaire (*EN FR DE*) nomment ses langues, celle affichée encadrée : un clic sur une autre
  l'affiche, pour ce commentaire, jusqu'à la fermeture de RookStudio. Survoler une pastille nomme sa langue.
- **L'écriture.** Entrée sur le coup ouvre le commentaire comme avant, avec *+ une langue* au-dessus de son champ : le
  commentaire a alors un onglet par langue à cet endroit, celui où vous écrivez encadré, un clic sur un autre y allant.
  **Alt+L** va à l'onglet suivant ; sur le dernier, il ajoute l'anglais quand le commentaire n'en a pas, sinon il ouvre
  la liste des langues : les huit du programme sous leur propre nom, et toute autre par son code (`nl`, `pl`, `pt-br`),
  ↑ ↓ et Entrée, Échap pour revenir au commentaire. Quand une deuxième langue rejoint un commentaire écrit sans onglet,
  ce texte prend la langue de l'interface. Ctrl+K *Commenter dans une autre langue…* ouvre le commentaire du coup
  affiché avec la liste. Un onglet vidé retire sa langue quand Entrée garde le commentaire ; si la seule langue restante
  est celle de l'interface, le commentaire redevient un commentaire simple. En dehors du commentaire, Alt+L reste *Des
  parties comme celle-ci*.
- **Dans le PGN**, chaque langue est un commentaire à part, ouvert par sa marque :
  `18. Rxf2! {[%lang en] The only move…} {[%lang fr] Le seul coup…} 18... Qxf2`. Un autre programme les montre l'un
  après l'autre ; RookStudio les relit tels qu'ils étaient, et réécrire ce qui a été lu ne change rien. Un commentaire
  écrit dans une seule langue sans onglet reste un commentaire simple.
- **Les commentaires de l'assistant** sont marqués de la langue dans laquelle ils sont écrits (français ou anglais).
  Corrigé, le commentaire de l'assistant devient le vôtre, dans la même langue. *Annoter la partie* ajoute ses phrases
  à un commentaire simple en texte simple, et à un commentaire en plusieurs langues dans celle de l'interface.
- **Un texte simple à côté de la langue de l'interface.** Un commentaire venu d'ailleurs peut contenir un texte sans
  marque à côté d'un texte dans la langue de l'interface : son onglet s'appelle *Aucune marque*, et tout lecteur le
  voit. Quand une autre langue est ajoutée, il rejoint le texte de l'interface, avant lui.
- **Les imports.** Une base CBH ou 2CBH importée garde les langues de ses textes, chacun dans la sienne ; un texte
  marqué pour toutes les langues reste simple.
- **La recherche** dans une base et **Ctrl+F** dans la partie cherchent dans toutes les langues. Les notes de théorie
  de l'onglet Arbre et les cartes d'entraînement du répertoire montrent celle de l'interface.
- **Les exports.** La page HTML d'une partie montre la langue du navigateur du lecteur, les autres à un clic sur leurs
  pastilles. Le PDF imprime les commentaires dans la langue de l'interface, ou dans toutes, chacune après son code :
  *Commentaires en* sur la feuille Export, affiché quand la partie a des commentaires en plusieurs langues. Les fichiers
  PGN, *Copier le PGN* et Ctrl+S gardent chaque langue. Une étude Lichess reçoit chaque langue, un commentaire pour
  chacune ; Lichess montre leurs textes sans les marques.

### Nettoyer une partie
<!-- en: cleaning-a-game b53bc027 -->

*Nettoyer la partie…* (Ctrl+K) affiche une feuille à la place des coups : toute la partie, ou ce qui vient après le
coup affiché, et une case à cocher pour chaque élément avec le nombre qu'en a la partie : vos commentaires, ceux de
l'assistant, les variantes, les symboles, les flèches et les cases, les évaluations, les temps de pendule, les
questions d'entraînement, les positions critiques, et une ligne qui coupe les variantes à une longueur (voir [Les outils
de l'annotateur](#les-outils-de-lannotateur)). Ce qui sera retiré est dit avant qu'Entrée ne le retire ; Ctrl+Z le
rétablit. Les cases gardent votre dernier choix.

Les parties d'une base se nettoient de la même façon : **N** dans la barre des parties choisies (ou Ctrl+K, *Nettoyer
les parties choisies…*) affiche la feuille à la place de la liste, pour les parties choisies, celles du filtre ou
toute la base. Ce qu'elles contiennent est compté en arrière-plan, et le nettoyage se fait en arrière-plan aussi, avec
sa progression et *Annuler* ; Ctrl+Z l'annule, et une version de la base est gardée d'abord au-delà de 1 000 parties
(voir [Sauvegardes et versions](#sauvegardes-et-versions)). L'export PGN a les mêmes éléments sous *Ce qu'il garde*, la
base inchangée.

### Les outils de l'annotateur
<!-- en: the-annotators-tools 1f6ff6a1 -->

Les longues parties annotées ont leurs propres outils sur l'Échiquier d'étude. Chaque modification qu'ils font s'annule
avec Ctrl+Z ; replier ne change rien à la partie.

- **Les variantes repliées.** Chaque profondeur de variante a sa couleur et son retrait : bleu, vert, violet, puis bleu
  de nouveau ; chacune commence sur une ligne à elle, et la ligne qu'elle quitte continue sous elle. Un clic sur **▾**
  replie une variante, sur **▸** la déplie. Repliée, elle montre son premier coup et ce qu'elle cache : *18.Kg1? … (13
  coups, 2 variantes incluses)*. **Alt+V** replie ou déplie la variante où vous êtes (sur les coups de la partie, la
  première après le coup affiché) ; **Alt+Maj+V** replie toutes les variantes sauf la ligne où vous êtes. *Tout
  replier*, *Tout sauf cette ligne* et *Tout déplier* sont au-dessus de la notation, à côté de *Variantes*, et dans
  Ctrl+K (*Replier toutes les variantes*, *Tout replier sauf cette ligne*, *Déplier toutes les variantes*). Entrer dans
  une variante repliée (un clic, les flèches, Ctrl+G, Ctrl+F) la déplie. Le repli est gardé avec la partie tant que
  RookStudio est ouvert (Ctrl+Tab, les parties récentes), et jamais écrit dans le PGN. D'autres programmes appellent
  cela réduire et développer les variantes.
- **Les longues analyses coupées.** *Nettoyer la partie…* a une ligne de plus : *Variantes coupées à [6] demi-coups*.
  Une variante plus longue est coupée après cette longueur, les variantes qui la quittent après la coupe partant avec
  elle ; les commentaires et les symboles des coups gardés restent. La feuille le compte d'abord (*1 ligne coupée, 2
  coups retirés (18.Kg1… se termine à 20…Nfxd3+)*), sur toute la partie ou après le coup affiché, et sur les parties
  d'une base en arrière-plan comme les autres éléments.
- **Un diagramme.** **Ctrl+D**, ou **⊞** au bout de la première rangée de symboles, marque un diagramme après le coup
  affiché, et le retire de nouveau. Il s'écrit `$220` dans le PGN, que le PDF dessine comme un diagramme. La notation
  dessine un petit échiquier après le coup, du côté où l'échiquier est montré, avec le coup et ses flèches ; un clic
  dessus va au coup. *Réglages* > *Apparence* > *Notation* > *Diagrammes* choisit lesquels : les marqués, les marqués et
  les moments clés du bilan (ses erreurs et ses gaffes), ou aucun. Seuls les diagrammes visibles sont dessinés.
- **Un coup nul.** **Alt+0** (ou Ctrl+K *Jouer un coup nul*, ou `--` tapé dans le champ de saisie) fait passer le camp
  au trait, pour que l'autre camp joue deux fois et montre sa menace. Il s'affiche **—** dans la notation et s'écrit
  `--` dans le PGN, comme d'autres programmes le lisent (`Z0` est lu aussi). Il est refusé en échec : le camp au trait
  doit d'abord répondre à l'échec.
- **La partie commence ici.** Le bouton droit sur un coup de la partie : *La partie commence ici* retire les coups avant
  lui et le coup lui-même ; la position après lui devient le départ de la partie (les étiquettes SetUp et FEN), le
  commentaire du coup devient le premier de la partie, et ses flèches celles de la position de départ. Les variantes
  qui quittaient la partie avant lui partent, les coups suivants gardent leurs notes. Seulement sur les coups de la
  partie, pas à l'intérieur d'une variante.
- **Les coups d'une variante dans la partie.** Le bouton droit sur une variante : *Insérer ses coups dans la partie*
  (*Insérer ses coups dans la ligne qu'elle quitte* pour une variante à l'intérieur d'une autre) place ses coups avant
  ceux de la ligne qu'elle quitte, qui sont rejoués après eux. Un coup qui ne convient plus reste en attente en orange
  avec ceux qui le suivent, le panneau de réparation proposant ce qui était le plus probablement voulu (voir [Une
  feuille de partie saisie, et les parties d'un
  événement](#une-feuille-de-partie-saisie-et-les-parties-dun-événement)) ; une ligne sous la notation dit combien de
  coups sont entrés et combien attendent. Les variantes propres à la variante suivent leurs coups. *Promouvoir la
  variante* est toujours là quand les coups qu'elle remplace doivent rester, en variante.
- **L'orthographe.** Pendant l'écriture d'un commentaire, les mots que le dictionnaire de sa langue ne connaît pas sont
  soulignés d'une vague rouge : la langue de l'onglet où vous écrivez (voir [Un commentaire en plusieurs
  langues](#un-commentaire-en-plusieurs-langues)), celle de l'interface pour un commentaire simple. Les coups et leurs
  numéros, les cases, les nombres, les symboles, les adresses web, les commandes `[%…]`, les mots en capitales et les
  noms des joueurs ne sont jamais soulignés. Le bouton droit sur un mot souligné propose les mots les plus proches (un
  clic en met un à sa place), *Ajouter au dictionnaire* (gardé dans votre profil, pour cette langue) et *Ignorer ici*
  (jusqu'à la fermeture de RookStudio). Chaque langue a un dictionnaire libre d'environ 1 Mo (plus pour le russe et le
  portugais), téléchargé seulement à votre demande : la première fois que vous écrivez dans une langue qui n'en a pas,
  une ligne sous le champ le propose, et un clic montre sa licence et sa taille avant *Télécharger*. L'anglais, le
  français, l'allemand, l'espagnol, l'italien, le portugais (Brésil) et le russe en ont un ; le chinois, qui ne s'écrit
  pas en mots séparés par des espaces, n'en a pas. *Réglages* > *Apparence* > *Orthographe* liste les dictionnaires,
  avec un bouton pour télécharger ou retirer chacun.

### Fusionner et comparer des parties
<!-- en: merging-and-comparing-games cb42492c -->

D'autres parties de la même ouverture, ou deux copies annotées d'une même partie, peuvent être mises dans la partie de
l'Échiquier d'étude, ou lues à côté d'elle.

**Fusionner.** Ctrl+K *Fusionner une partie…* affiche une feuille à la place des coups, *Fusionner des parties dans
celle-ci* : les parties récentes (celles de Ctrl+Tab) et le presse-papiers, quand il contient le PGN d'une partie ou de
plusieurs, à choisir avec ↑ ↓. Dans la liste de la page Bases, choisissez des parties et utilisez Ctrl+K *Fusionner
dans la partie de l'Échiquier* ; quand l'Échiquier n'a pas de partie, la première choisie s'y ouvre et les autres
fusionnent dans celle-ci. Ce qui est ajouté s'affiche en bleu dans un aperçu de la notation, un résumé dessous : *3
parties : 2 nouvelles variantes et 1 sous-variante, 129 coups ajoutés*, et ce qu'il est advenu de chaque partie.
**Entrée** fusionne, **Échap** revient. Ctrl+Z reprend tout d'un coup, et la partie n'est écrite dans sa base qu'avec
Ctrl+S, comme toujours.

- **Chaque partie devient une variante là où elle quitte la ligne**, en entier, ses joueurs, son année et son résultat
  dans un commentaire à sa fin : *(6.Be2 cxd4 7.cxd4 Nh6 … 15.Na4 Qa5 Sorel – Vidal, 2019, ½-½)*. Ses propres
  commentaires, symboles et flèches sur ces coups sont gardés, ainsi que ses variantes qui en partent, en
  sous-variantes. Cochez *chaque variante coupée 10 demi-coups après l'écart* pour ne garder que les dix premiers
  demi-coups après qu'elle a quitté la ligne, *…* avant ses joueurs ; la case dit combien de coups cela ajoute.
- **Une partie qui suit une variante et la quitte** devient une sous-variante de cette variante : les parties déjà dans
  l'arbre comptent, celles fusionnées avant elle comprises, et une partie va là où elle quitte la ligne la plus profonde
  qu'elle a suivie.
- **Une partie qui ne quitte jamais la ligne** n'ajoute rien, et le résumé le dit. Celle qui suit une ligne jusqu'à sa
  fin et continue est ajoutée après le dernier coup de cette ligne.
- **Les parties sont suivies par leurs coups, pas par leurs positions.** Une partie qui atteint une position de la
  ligne par un autre ordre de coups (une transposition) est fusionnée là où ses coups quittent la ligne.
- **Une partie qui part d'une autre position** n'est pas fusionnée, et le résumé le dit.

**Deux copies d'une même partie.** Une partie aux mêmes coups (ou aux premiers coups de l'autre), ou aux mêmes joueurs
et à la même date dont les coups ne diffèrent que vers la fin, est une copie : les notes des deux sont gardées sur les
coups qu'elles partagent. Les symboles, les flèches et les cases sont réunis, sans le même deux fois. Un commentaire
qu'une seule copie a est gardé tel quel ; deux commentaires différents sur un même coup restent l'un après l'autre, le
second après le nom de son annotateur (*Prépare b4. Moreau: En vue de b4.*) ; un commentaire identique est gardé une
fois. Un commentaire en plusieurs langues suit la même règle dans chaque langue (voir [Un commentaire en plusieurs
langues](#un-commentaire-en-plusieurs-langues)). L'annotateur est l'en-tête Annotator de la copie, sinon sa base et son
numéro, sinon *Copie 2*. Les variantes de la copie sont fusionnées là où elles partent, et une fin différente devient
une variante. Les en-têtes de la partie restent les siens.

Plus de 50 parties sont lues et fusionnées en arrière-plan, avec leur progression ; Échap annule. D'autres programmes
appellent cela fusionner ou joindre des parties.

**Comparer.** Ctrl+K *Comparer avec…* propose les parties récentes, la partie choisie dans la liste de la page Bases et
la partie du presse-papiers ; dans la liste de la page Bases, Ctrl+K *Comparer avec la partie de l'Échiquier* prend
celle choisie. L'onglet Coups montre alors les deux parties côte à côte, alignées coup par coup : les numéros des
coups, A (la partie de l'Échiquier) et B. Les coups où les positions diffèrent sont en orange. Un bandeau dit où elles
se séparent : *Elles se séparent à 11.Bh3 (A) / 11.h5 (B), et ne se rejoignent plus. B joue Bh3 1 coup plus tard.*
Quand B atteint une position ultérieure de A par un autre ordre de coups, il dit où elles se rejoignent. Survoler un
coup montre son commentaire et ses symboles.

L'Échiquier continue de montrer A, une partie à la fois. Un clic sur un coup de B montre la position de B, *B* dans la
ligne au-dessus de l'échiquier, A inchangée ; un clic sur l'échiquier ou Échap rend A. ← → parcourent la colonne
choisie ; **F3** va à la différence suivante (là où elles se séparent, là où l'une continue seule, un coup où l'une a
des notes que l'autre n'a pas), **Maj+F3** à la précédente. L'analyse reste sur la position de A : *Échanger A et B*
fait de B la partie de l'Échiquier, et A va dans les parties récentes. *Prendre B ici comme variante* ajoute les coups
de B depuis l'endroit où elle quitte A comme variante de A, comme le ferait une fusion. Pour deux copies, le bandeau dit
ce que chacune a que l'autre n'a pas (*Les mêmes coups : B a 4 commentaires, 2 variantes et 3 symboles que A n'a pas*),
un point bleu marque ces coups, et *Fusionner* joint les notes de B à celles de A. *Fermer* ou Échap termine la
comparaison. D'autres programmes appellent cela comparer des parties.

Ni la fusion ni la comparaison ne sont possibles pendant votre propre partie sur Lichess : chacune attend sa fin.

### Une feuille de partie saisie, et les parties d'un événement
<!-- en: a-score-sheet-typed-and-an-events-games 6343c533 -->

Une partie recopiée d'une feuille de partie en papier se tape coup après coup dans le champ de saisie (une lettre ou un
chiffre l'ouvre, Entrée joue le coup). Une feuille a ses erreurs d'écriture, et un coup qui ne peut pas être joué
n'arrête plus la saisie :

- **Un coup gardé tel qu'écrit.** Quand le champ de saisie dit *Pas un coup légal ici*, **Tab** garde le coup tel qu'il
  est écrit, à la fin d'une ligne, et la feuille continue. Il reste en attente en orange après le dernier coup de la
  ligne, encadré, avec chaque coup tapé après lui : dès qu'un coup est en attente, ceux qui le suivent le sont aussi,
  jusqu'à ce qu'il soit réparé. Une ligne sous la notation dit combien sont en attente. Rien n'est perdu : ils sont
  enregistrés avec la partie (Ctrl+S, et dans son PGN en une seule commande `[%rs pending "…"]` après le dernier coup
  de la ligne, relue telle quelle), gardés parmi les parties récentes (Ctrl+Tab) et dans chaque annulation.
- **Le panneau de réparation**, sous le champ de saisie, dit pourquoi le premier coup en attente ne peut pas être joué
  (*14.Nd3 ne peut pas être joué : pas de cavalier qui aille en d3*, une pièce clouée, un échec à parer, deux pièces
  qui y vont, un signe de prise sans rien à prendre…) et propose les coups les plus probablement voulus : une lettre
  mal lue (*la lettre B lue N*), une case mal lue (*la case d2 lue d3*), le signe de prise écrit ou oublié, une autre
  pièce du même type, le coup interverti avec le suivant du même camp, ou une paire de coups oubliée avant lui. Chacun
  dit jusqu'où les coups en attente se jouent alors : *tous les 46, jusqu'à 37.c7* ou *11 coups, s'arrête à 20.Qh5*,
  avec une barre. Ils sont classés selon ce nombre ; à nombre égal, la ligne qui coûte le moins juste après la
  réparation passe d'abord (le matériel deux demi-coups après elle : un coup qui donne la dame pour rien passe après),
  puis une lettre ou une case avant le signe de prise, une autre pièce ou une interversion, et une paire en dernier.
  Une paire n'est proposée que quand elle laisse la feuille se jouer au moins aussi loin que la meilleure des autres,
  pour les trois coups de l'autre camp au plus qui la font aller le plus loin. Le coup choisi s'affiche en flèche sur
  l'échiquier, et la souris sur un candidat montre ses coups.
- **Ses touches** : **Entrée** prend le coup choisi (un champ de saisie vide le prend aussi), **1** à **4**
  choisissent, *Corriger à la main* met le premier coup en attente dans le champ de saisie pour l'écrire comme il
  devrait se lire, **Échap** laisse les coups en attente pour plus tard (*Réparer* ou Ctrl+K *Réparer les coups en
  attente* fait revenir le panneau), **Ctrl+Z** reprend une réparation. Après une réparation, les coups en attente sont
  rejoués : ceux qui se jouent deviennent des coups, et si un autre ne peut pas être joué, le panneau revient pour lui.
- **Une paire oubliée.** Quand un seul coup de l'autre camp permet au coup en attente de se jouer, le panneau le dit :
  *21…Qh4 est le seul coup après lequel Qxh4 se joue aussi loin*. Quand les coups oubliés sont joués sur l'échiquier
  avant lui, les coups en attente se jouent aussitôt. Les coups du camp au trait qui conviennent avant lui sont ordonnés
  par votre moteur d'analyse (une courte recherche de quelques secondes en arrière-plan, jamais pendant l'une de vos
  parties jouées en ligne), sinon par les parties des arbres de vos bases, sinon par ordre alphabétique ; le premier est
  proposé, et *Un autre coup avant lui…* prend celui de votre feuille.
- **Ctrl+V** d'une feuille entière qui s'arrête à un coup joue les coups jusqu'à lui ; la suite reste en attente en
  orange, réparée de la même façon. Ouvrir un fichier PGN le lit comme avant : une ligne s'arrête à son premier coup
  illégal.
- **Une paire insérée ou retirée.** Le bouton droit sur un coup de la notation propose *Insérer deux coups avant…* (le
  champ de saisie prend les deux coups, un de chaque camp : `Rf1 Qh4`) et *Retirer ce coup et sa réponse*. Dans les
  deux cas, le reste de la ligne est rejoué, ses commentaires et ses temps gardés ; un coup qui ne convient plus reste en
  attente en orange, avec le même panneau, et une variante d'un coup qui ne se joue plus part. *Retaper ce coup…* (ou un
  double clic sur un coup) ouvre le champ de saisie sur lui : un autre coup prend sa place et le reste est rejoué.
  Ctrl+Z annule chacun d'eux.

**Les temps de pendule.** Un temps tapé après le coup, dans le même champ, s'écrit avec lui : `Bd3 1:12` est le temps
restant après le coup (`[%clk]` dans le PGN), `Bd3 +3:40` le temps qu'il a pris (`[%emt]`). `1:12` se lit en heures et
minutes quand l'en-tête TimeControl de la partie donne une heure ou plus, ou aucune, et en minutes et secondes en
dessous d'une heure ; `1:12:30` est toujours en heures, minutes et secondes, et le temps passé s'écrit `+m:ss` ou
`+h:mm:ss`. Un temps seul (`1:12`) va sur le coup affiché. Un temps qui n'en est pas un (`1:72`) est signalé dans le
champ, et rien n'est joué. Quand la partie a des temps, tapés ou lus, ils s'affichent en petit et en gris après chaque
coup (pas à côté de l'évaluation d'un moteur de tournoi, qui dit son propre temps), et dans les barres des joueurs comme
pour les parties jouées en ligne. `1-0`, `0-1` ou `1/2` tapé dans le champ de saisie, puis Entrée, donne le résultat de
la partie.

**Les parties d'un événement.** Ctrl+K *Préparer les parties d'un événement…* affiche une feuille à la place de la liste
de la base choisie : l'événement, son lieu, la date de la première ronde et l'intervalle des rondes (toutes le même
jour, chaque jour, chaque semaine), la cadence comme les joueurs l'écrivent (`90 min + 30 s`, `90+30`) ou comme le PGN
l'écrit (`5400+30`), et les joueurs, un par ligne avec leur Elo (`Martin, Paul 1920` ; Tab complète un nom d'après ceux
de la base). Les appariements sont un toutes rondes, selon les tables de Berger de la FIDE (avec un nombre impair de
joueurs, l'un est exempt à chaque ronde ; toutes les parties sont créées d'un coup), ou ronde par ronde, comme un
suisse : la ronde 1 proposée par Elo (la moitié haute contre la moitié basse) ou dans l'ordre de la liste (le premier
contre le deuxième…), un clic sur deux joueurs les échangeant et ⇄ les couleurs d'un échiquier ; Ctrl+K *Ajouter une
ronde à …* ajoute la ronde suivante, proposée selon les points, modifiable de la même façon. L'aperçu montre les
échiquiers d'une ronde et combien de parties seront créées. **Entrée** les crée, vides, chacune avec ses en-têtes :
Event, Site, la Date de sa ronde, Round, Board, White, Black, leurs Elo, TimeControl et Result `*`, en une seule
écriture dans la base ; **Ctrl+Z** les reprend tant qu'aucune n'a de coups ; **Échap** quitte la feuille.

Ctrl+K *Saisir la partie suivante de …* ouvre sur l'Échiquier la première partie sans coups. Un bandeau au-dessus de la
notation dit où elle se trouve : *Championnat du club 2024 · ronde 3, échiquier 2 · Garcia – Martin · 9 sur 28
saisies*. **Ctrl+Entrée** (*Enregistrer et suivante*) enregistre la partie dans la base et ouvre la suivante sans
coups, dans l'ordre des rondes et des échiquiers ; **Ctrl+←** et **Ctrl+→** vont à la partie précédente et à la
suivante. *Rondes* déplie la grille des rondes et des échiquiers sous le bandeau : en gris une partie saisie, en
surbrillance celle de l'Échiquier, simple une partie à saisir ; un clic l'ouvre.

### Flèches et cases
<!-- en: arrows-and-squares a46e6347 -->

Le bouton droit dessine sur l'Échiquier d'étude : un clic colore une case, un glissement d'une case à une autre
dessine une flèche, et le même geste de nouveau l'efface. Vert par défaut, rouge avec Maj, bleu avec Alt, jaune avec
les deux. Un clic gauche sur une case vide efface les flèches et les cases du coup. Elles appartiennent au coup affiché
et sont enregistrées avec la partie (en `[%cal]` et `[%csl]` dans le PGN). Sur l'échiquier 3D, le bouton droit dessine
sur l'échiquier et fait tourner la caméra à côté de lui ; le bouton du milieu la fait tourner aussi.

### Calques : ce qui attaque et ce qui défend
<!-- en: overlays-what-attacks-and-defends e519e88e -->

Alt+O ouvre une barre de calques au-dessus de l'Échiquier d'étude ; chacun est un bouton et un chiffre, de 1 à 8, tant
que la barre est ouverte, et plusieurs peuvent être activés à la fois :

1. *Attaquées* : les pièces qu'un adversaire attaque, orange quand elles sont défendues, rouge quand elles sont en prise
   (non défendues, ou attaquées par une pièce de moindre valeur) ;
2. *Sans défense* : les pièces que rien de leur camp ne défend, attaquées ou non, un disque gris dans leur coin ;
3. *Contrôle* : chaque case dans la couleur du camp qui la tient, bleu pour les Blancs et orange pour les Noirs,
   d'autant plus forte qu'il la tient davantage ;
4. *Mobilité* : combien de coups a chaque pièce, dans son coin ;
5. *Cases faibles* : les trous devant chaque camp, des cases qu'aucun de ses pions ne peut plus défendre ;
6. *Pions* : les pions isolés, doublés et passés ;
7. *Chemin* : les cases où la pièce sous la souris s'est tenue pendant la partie, depuis son départ ;
8. *Pièce levée* : une pièce prise en main, chaque case où elle peut aller teintée par l'analyse en cours, vert bon,
   jaune jouable, rouge mauvais (les coups de ses lignes ; rien sans analyse).

Les calques activés sont gardés dans la vue. Pendant une partie jouée en ligne, la barre est grisée et rien n'est
dessiné (fair-play) ; pendant une partie contre un moteur ou un exercice, le verdict de la pièce levée est désactivé.
Chacun est aussi dans Ctrl+K.

### Un échiquier libre, Chess960, miroir et couleurs
<!-- en: a-free-board-chess960-mirror-and-colours 4b6ba736 -->

L'éditeur de position (*Éditer la position*) a, dans une vue pour l'étude :

- *Transformer* : *Miroir gauche-droite* (la colonne a devient la colonne h), *Haut en bas, couleurs échangées* (la
  même position vue de l'autre côté, le trait avec elle) et *Couleurs seules échangées* (chaque pièce change de couleur
  là où elle se tient). Le roque et la prise en passant suivent, ou sont retirés quand ils ne conviennent plus, et
  l'éditeur le dit ;
- *Chess960* : un départ par son numéro, de 0 à 959 (518 est la position habituelle), avec *Placer*, ou *Au hasard* ;
  le roque est alors comme en Chess960 ;
- *Échiquier libre* : *Terminé* emmène alors le placement tel qu'il est, même un placement impossible (*Garder comme
  diagramme*), sur la page Échiquier.

Sur un échiquier libre (Ctrl+K *Échiquier libre* en ouvre un sur la position affichée), les pièces se déplacent à la
main, sans trait ni règles : un clic en prend une et un autre la pose, prenant ce qui se trouve là ; une pièce
glissée hors de l'échiquier, ou cliquée du bouton droit, s'en va. Rien ne s'écrit dans la notation, qui garde la
partie. *Copier le diagramme* (Ctrl+Maj+C) met le placement dans le presse-papiers en image ; *Éditer la position* le
ramène dans l'éditeur ; *Jouer depuis cette position* commence une partie à partir de lui dès qu'il est possible (la
vérification de l'éditeur dit sinon pourquoi) ; *Revenir à la partie* le quitte. *Miroir*, *Haut en bas*, *Couleurs
seules échangées* et *Départ Chess960 au hasard* sont aussi dans Ctrl+K.

### Rejouer une partie automatiquement
<!-- en: replaying-a-game-by-itself 6418a088 -->

Sur l'Échiquier d'étude, Espace ou le bouton de lecture à côté des boutons de navigation rejoue la partie à partir du
coup affiché, un coup toutes les 1, 2, 4 ou 8 secondes (choisi à côté du bouton, et gardé) ; un coup commenté reste
deux fois plus longtemps. Échap, une touche de navigation ou un clic sur l'échiquier l'arrête, et elle s'arrête à la
fin de la ligne. Quand une vidéo ou une leçon est à côté de la partie, Espace la lit et la met en pause à la place (voir
[Une vidéo à côté de la partie](#une-vidéo-à-côté-de-la-partie)).

Les parties de la liste d'une base se rejouent l'une après l'autre en vitrine : dans la liste, Ctrl+K *Rejouer ces
parties en vitrine* prend les parties choisies, sinon la liste telle qu'elle est filtrée. L'échiquier remplit la page,
avec les joueurs au-dessus et en dessous de lui, le coup et la place de la partie dans la liste ; il n'y a rien à
cliquer. Espace met en pause, la flèche droite passe à la partie suivante, Échap termine la vitrine ; après la dernière
partie, elle recommence, à moins que Ctrl+K *La vitrine : s'arrêter après la dernière partie* n'ait été choisi. Ni
l'une ni l'autre ne démarre pendant une partie jouée en ligne ou contre un moteur.

### Une vidéo à côté de la partie
<!-- en: a-video-beside-the-game 170d4ac4 -->

Une vidéo faite ailleurs (une leçon filmée au club, un direct, un commentaire enregistré avec un autre programme) peut
être jointe à la partie de l'Échiquier d'étude et lue à côté d'elle, au rythme de ses coups.

**La joindre.** Ctrl+K *Joindre une vidéo…*, ou *Joindre une vidéo…* dans le menu d'un coup (clic droit dans la
notation), ouvre la boîte de dialogue de fichiers du système. RookStudio lit les fichiers MP4, MOV, MKV, WebM et Ogg
dont les images sont en H.264, HEVC, VP8, VP9 ou AV1 et le son en AAC, MP3, Opus, Vorbis ou FLAC ; un autre fichier est
refusé avec ce qu'il contient. Une carte dans la page montre alors son nom, sa taille et sa durée, et deux choix :

- *La copier à côté de la base* (par défaut) : le dossier des médias de la partie garde sa propre copie, qui suit la
  base. Un gros fichier est copié en arrière-plan, avec sa progression ; Échap arrête la copie.
- *La laisser où elle est* : rien n'est copié, et la partie renvoie au fichier là où il est. Si le fichier est déplacé
  ou supprimé, le panneau vidéo le dit et propose *Le retrouver…*.

Entrée la joint, Échap annule. La partie a alors un en-tête `[Media "…"]`, que les autres programmes ignorent ; Ctrl+S
l'enregistre avec la partie, comme toute modification.

**Où elle est gardée.** À côté de la base, dans un dossier à part : *Club 2024.fcgdb.media/k3v9x2qd/* (les lettres sont
celles de la partie, choisies une fois). Une partie d'un fichier PGN garde ses médias à côté du fichier
(*games.pgn.media/…*). Une partie encore enregistrée nulle part les garde dans votre profil jusqu'à son enregistrement
dans une base, où ils la suivent ; un fichier PGN où elle est enregistrée en reçoit une copie à côté de lui. Le dossier
contient la vidéo (quand elle est copiée) et `media.json`, qui dit où est la vidéo et quand chaque coup est atteint.

**La regarder.** La vidéo se place au-dessus des onglets de la colonne, à la largeur de la colonne, pas plus haute
qu'environ 40 % de la fenêtre, et moins haute quand les coups ont besoin de la place : sous elle, la notation garde
environ huit lignes de coups, un quart de la fenêtre sur une plus grande. Quand la vidéo ferait moins de 120 pixels, les
barres de symboles de l'onglet Coups et son paragraphe de touches laissent la place aux coups : *Symboles ▸* fait
revenir les barres, et les touches sont dans l'infobulle de *(?)* à côté, et sous F1. Dans une fenêtre trop petite même
pour cela, la vidéo se replie d'elle-même sur son titre, le son et le suivi de l'échiquier continuant ; sa flèche
l'affiche quand même à 120 pixels. La flèche à sa gauche la replie (le son continue) et × la ferme (Ctrl+K *Afficher la
vidéo* la rouvre). L'échiquier reste où il est : une partie à la fois. Sous l'échiquier :

- *−10 s*, *▶ 06:40 / 18:05* (lecture ou pause), *+10 s*, et *1× · 1.5×* : à 1.5×, la voix garde sa hauteur ;
- la ligne de temps : un clic ou un glissement y va ; une marque signale chaque coup synchronisé avec elle.

<kbd>Espace</kbd> lit et met en pause tant que la vidéo est là (sinon, elle rejoue la partie automatiquement),
<kbd>Maj</kbd>+<kbd>←</kbd> et <kbd>Maj</kbd>+<kbd>→</kbd> reculent et avancent de dix secondes ; ces touches peuvent
être changées (voir [Vos touches, et les réglages aux valeurs
d'origine](#vos-touches-et-les-réglages-aux-valeurs-dorigine)). La vidéo se met en pause quand vous quittez l'Échiquier.

**La synchroniser avec les coups.** Activez *Synchroniser avec les coups* au-dessus de la vidéo, et lancez-la : quand un
coup est atteint dans la vidéo, cliquez dessus dans la notation, ou appuyez sur <kbd>→</kbd> pour aller au coup
suivant. Le coup est marqué au temps de la vidéo : *▶ 6:40* en petit et en bleu devant lui. Un clic droit sur le
repère, ou sur le coup, propose *Retirer son temps*. Désactivez *Synchroniser avec les coups* pour regarder.

**La relire.** La synchronisation désactivée et la vidéo en lecture, l'échiquier va au dernier coup marqué dont le temps
est passé, et la notation le montre. Un clic sur un coup marqué, ou sur son *▶ 6:40*, va à son moment dans la vidéo ;
un coup sans repère ne fait rien à la vidéo. Un repère reste sur son coup quoi que vous ajoutiez, supprimiez ou
commentiez ailleurs dans la partie ; il n'est perdu que quand un coup qui y mène est modifié.

**Copies et suppressions.** Une partie enregistrée en copie dans une autre base (Ctrl+Maj+S), ou copiée là depuis la
page Bases, emporte une copie de son dossier des médias : les deux parties ne partagent rien. Une copie dans la même
base reçoit un dossier à elle. Supprimer une partie laisse son dossier des médias à côté de la base, même après le
compactage de la base : supprimez le dossier vous-même quand vous n'en voulez plus.

**La page de la partie.** *Exporter…*, *Page HTML* : une partie avec une vidéo s'enregistre en dossier, `index.html` et
la vidéo à côté (copiée, même quand elle était liée). Dans le navigateur, l'échiquier suit la vidéo comme dans
RookStudio, et un clic sur un coup marqué va à son moment ; Espace lit et met en pause. Une partie sans vidéo reste un
seul fichier. Le PDF imprime la partie, sans la vidéo.

Pendant votre propre partie sur Lichess, le panneau vidéo reste fermé. D'autres programmes appellent cela joindre un
média à une partie, ou la synchronisation vidéo.

### Une leçon enregistrée sur l'échiquier
<!-- en: a-lesson-recorded-on-the-board f8c28c33 -->

Un entraîneur explique une partie à voix haute. Sur l'Échiquier d'étude, RookStudio enregistre ensemble la voix et
l'échiquier : les coups joués, les flèches et les cases dessinées, et les allers-retours dans la partie, chacun à son
moment. À la relecture, l'échiquier suit la voix, et un clic sur un coup va au moment où il a été montré. Rien ne quitte
l'ordinateur.

**Le microphone.** *Réglages* > *Apparence* > *Microphone*, sous les sons : celui par défaut du système, ou un
microphone par son nom (↻ cherche celui qui vient d'être branché). *Tester le microphone* montre son niveau pendant que
vous parlez ; rien n'est enregistré, et le test s'arrête quand vous quittez la page. Sous macOS, le système demande une
fois si RookStudio peut utiliser le microphone ; sous Windows, un microphone refusé aux applications de bureau
s'autorise dans *Paramètres › Confidentialité et sécurité › Microphone* de Windows. Si le microphone ne peut pas être
trouvé ou ouvert, Ctrl+R affiche une carte qui dit lequel et où il se choisit, et *Ouvrir le réglage Microphone* y
mène.

**L'enregistrement.** <kbd>Ctrl</kbd>+<kbd>R</kbd> sur l'Échiquier le lance. Sous l'échiquier, la barre
d'enregistrement : un point rouge pendant que le microphone écoute, *Enregistrement 04:12*, le chapitre (*chapitre 2 ·
Le plan des Noirs*), le nom du microphone et son niveau. Pendant ce temps, sur une partie qui a déjà une vidéo ou une
leçon, le panneau au-dessus des onglets de la colonne liste les chapitres de la leçon jusqu'ici ; la vidéo attend la fin
de l'enregistrement. Ensuite, expliquez, et utilisez l'échiquier comme d'habitude :

- les coups que vous jouez entrent dans la partie là où vous les jouez, en variantes quand ils la quittent ;
- les flèches et les cases que vous dessinez (bouton droit : Maj rouge, Alt bleu, les deux jaune) sont enregistrées à
  mesure que vous les dessinez ;
- les allers-retours (les flèches, un clic sur un coup) sont enregistrés aussi : la relecture les suit.

*Pause* arrête la voix et son horloge ; *Reprendre* continue. *Nouveau chapitre* (<kbd>Alt</kbd>+<kbd>C</kbd> pendant
l'enregistrement) commence un chapitre à ce moment : son titre se tape sur place et Entrée le garde ; Échap garde son
nom par défaut, *Chapitre 3*, que la barre montre alors seul (*chapitre 3*, et *chapitre 2 · Le plan des Noirs* une
fois nommé). Vous pouvez écrire des commentaires pendant ce temps ; ils sont gardés, pas enregistrés. Annuler et
supprimer des coups sont refusés pendant l'enregistrement, puisque cela réécrirait ce que la leçon a déjà dit.
<kbd>Ctrl</kbd>+<kbd>R</kbd> de nouveau (ou *Arrêter*) termine l'enregistrement ; le panneau le relit ensuite, ou
montre de nouveau la vidéo s'il en montrait une avant, la leçon à un clic sur *Leçon · Vidéo*. Après lui,
<kbd>Ctrl</kbd>+<kbd>Z</kbd> reprend tous les coups que l'enregistrement a ajoutés, en une étape ; la voix et ce qu'elle
a montré sur l'échiquier restent, et les moments qui montrent un coup qui n'est plus dans la partie sont sautés à la
lecture, ce que la leçon dit une fois.

Une partie a une seule leçon. <kbd>Ctrl</kbd>+<kbd>R</kbd> sur une partie qui en a une la continue à sa fin, dans un
nouveau chapitre, et la barre le dit.

**Où elle est gardée.** Dans le dossier des médias de la partie, à côté de sa base (voir [Une vidéo à côté de la
partie](#une-vidéo-à-côté-de-la-partie)) : la voix (Ogg Opus, environ 11 Mo par heure), et ce qu'elle a montré sur
l'échiquier, moment par moment, avec ses chapitres dans `media.json`. La partie nomme son dossier dans son en-tête
`[Media "…"]` ; enregistrez la partie (Ctrl+S) comme pour toute modification. La voix et les changements de l'échiquier
sont écrits à mesure : si RookStudio ou l'ordinateur s'arrête pendant un enregistrement, quelques secondes au plus sont
perdues, et la prochaine fois que la partie est sur l'Échiquier, une carte annonce *Une séance d'enregistrement a été
interrompue à 12:40* : *La garder* (ses coups reviennent dans la partie) ou *La retirer*, les fichiers qui partent
nommés d'abord.

**La relire.** Le panneau lit la leçon avec les commandes de la vidéo : *−10 s*, *▶ 06:40 / 18:05*, *+10 s*, *1× ·
1.5×*, et la ligne de temps, une marque à chaque chapitre. À la place d'une image, les chapitres : *1 · La française,
variante d'avance (0:00)*, *Chapitre 2 (4:00)* pour un chapitre qui a gardé son nom par défaut…, celui en cours en
bleu, chacun à un clic. L'échiquier suit la voix : ses positions, flèches et cases telles qu'elles étaient. Un clic sur
un coup va au premier moment où la leçon l'a montré (son infobulle dit quand) ; un coup qu'elle n'a jamais montré ne
fait rien. *▶ 6:40* devant un coup marque, avec parcimonie, le premier coup de chaque chapitre et les coups sur lesquels
la leçon reste dix secondes ou plus la première fois qu'elle les montre, là où la voix en parle. <kbd>Espace</kbd> lit
et met en pause, <kbd>Maj</kbd>+<kbd>←</kbd> et <kbd>Maj</kbd>+<kbd>→</kbd> reculent et avancent de dix secondes,
<kbd>Alt</kbd>+<kbd>←</kbd> et <kbd>Alt</kbd>+<kbd>→</kbd> vont au chapitre précédent et au suivant (aussi dans
Ctrl+K). Vos propres gestes sur l'échiquier mettent la leçon en pause et agissent comme d'habitude ; ▶ reprend là où
elle en était. Une partie avec une vidéo et une leçon lit l'une à la fois : *Leçon · Vidéo* dans le titre du panneau,
un clic sur l'autre la choisissant.

**La retirer.** Ctrl+K *Retirer la leçon…*, ou la même ligne dans le menu d'un coup : une carte montre sa durée, ses
chapitres, combien de changements d'échiquier elle contient, et les fichiers qui partent ; Entrée les retire. Les coups
qu'elle a ajoutés restent dans la partie, et une vidéo jointe reste.

**La page de la partie.** *Exporter…*, *Page HTML* : une partie avec une leçon s'enregistre en dossier, `index.html`, la
voix et les images à côté. Dans le navigateur, la leçon se rejoue comme dans RookStudio : l'échiquier suit la voix
(coups, flèches, cases), les chapitres sont listés, un clic sur un coup va à son moment, Espace et Maj+flèches
fonctionnent. Le PDF imprime la partie et ses images, pas la leçon.

Il n'y a ni enregistrement ni panneau de relecture pendant votre propre partie sur Lichess. D'autres programmes appellent
cela un enregistrement d'écran, une voix off ou un commentaire audio.

### Une image dans un commentaire
<!-- en: a-picture-in-a-comment a019012d -->

Une photo de la salle du tournoi, le scan d'une feuille de partie, un dessin : un commentaire peut montrer une image sous
lui.

Pendant l'écriture d'un commentaire, <kbd>Ctrl</kbd>+<kbd>L</kbd> ouvre la carte des liens : choisissez *Une image…*,
tapez sa légende si vous le souhaitez (elle est facultative), puis *Choisir l'image…* : la boîte de dialogue de fichiers
du système prend un fichier JPEG ou PNG. RookStudio le copie dans le dossier des médias de la partie (*pictures/*), et
le commentaire garde une commande qui le nomme, `[%rs picture "pictures/round3.jpg" "caption"]`, que les autres
programmes ignorent. Entrée garde le commentaire.

L'image s'affiche sous le commentaire dans la notation, haute d'environ 96 pixels, sa légende dessous. Un clic
l'agrandit par-dessus la notation ; un clic ou Échap ramène les coups. Un clic droit propose *Retirer l'image du
commentaire* (son fichier reste dans le dossier). Une image dont le fichier manque montre son nom et *Le retrouver…*,
qui met le fichier que vous choisissez là où le commentaire l'attend.

La page de la partie (*Exporter…*, *Page HTML*) devient un dossier avec ses images, un clic les agrandissant dans la
page ; le PDF les imprime sous leurs commentaires.

### En-têtes
<!-- en: headers 4e8fbaae -->

La ligne de titre en haut de la notation donne les joueurs, leur Elo, l'événement, la ronde, la date et le résultat ;
un clic dessus, ou Alt+H, déplie les en-têtes sur place. Tab passe au champ suivant et complète un nom d'après ceux de
la base ; une date qui n'en est pas une est signalée (`YYYY.MM.DD`, avec `??` pour ce qui n'est pas connu) ; le
résultat se choisit d'un clic ; le code ECO est proposé d'après les coups (les noms d'ouvertures de Lichess) et écrit
de lui-même à l'enregistrement quand il manque. Les autres en-têtes s'affichent tels que la partie les a, et un de plus
s'ajoute par son nom. Chaque champ changé est une modification (Ctrl+Z) ; Entrée replie les en-têtes, Échap rend au
champ sa valeur.

### Enregistrer une partie
<!-- en: saving-a-game d955858a -->

Ctrl+S enregistre la partie là où elle doit aller : une partie ouverte depuis une base y retourne, sous son numéro ;
une partie d'un fichier PGN retourne dans le fichier, à sa place (le fichier est réécrit aussitôt, ses autres parties
telles quelles). Toute autre partie ouvre un menu sous *Enregistrer*, où Entrée prend la première ligne : l'une de vos
bases (celle de la dernière fois en premier), un nouveau fichier PGN, ou la fin d'un fichier PGN. Ctrl+Maj+S
enregistre une copie de n'importe quelle partie ailleurs. Une partie sans joueurs ouvre d'abord ses en-têtes. Les
médias d'une partie (sa vidéo, sa leçon, les images de ses commentaires) partent avec elle, une copie emportant une copie
d'eux : voir [Une vidéo à côté de la partie](#une-vidéo-à-côté-de-la-partie).

Une base dans laquelle un autre programme écrit est en lecture seule pendant ce temps : la partie reste modifiée ici
jusqu'à ce qu'elle puisse être enregistrée.

### Positions et parties vers Lichess
<!-- en: positions-and-games-to-lichess 1fc6bb1d -->

**lichess.org…**, sous l'échiquier, envoie la position ou la partie à Lichess ; chaque action dit ce qu'elle envoie.
*Ouvrir la position sur lichess.org* ouvre sur elle l'échiquier d'analyse de Lichess, dans le navigateur : la position
va dans l'adresse, rien d'autre. *Partager la partie* l'importe sur Lichess sans compte et copie son adresse :
quiconque a l'adresse voit la partie, les noms de ses joueurs aussi. *Faire jouer la position*, avec une cadence (de
3+2 à 30+20, ou des jours par coup), crée un défi ouvert depuis la position : un lien pour chaque camp, à envoyer à son
joueur ; une telle partie n'est pas classée. *Mettre la partie en favori sur Lichess*, pour une partie qui en vient,
la met dans vos favoris : l'action envoie l'identifiant de la partie avec votre jeton, et demande une fois à Lichess la
permission de modifier vos préférences. *Vers une étude Lichess…* envoie la partie dans une de vos études ou dans une
nouvelle (voir [Vos études Lichess](#vos-études-lichess)).

Pendant que vous jouez une partie sur Lichess, aucune de ces actions ne touche à sa ligne : une position sur le chemin
de sa position, ou la partie qui passe par elle, ne quitte pas la machine (voir [Fair-play](#fair-play)). Le reste
demeure possible.

### Les parties récentes et la liste
<!-- en: recent-games-and-the-list ba602f73 -->

Ctrl+Tab montre les parties récentes, celle de l'échiquier en premier (douze au plus) : Ctrl+Tab de nouveau descend
dans la liste, Ctrl+Maj+Tab remonte, et relâcher Ctrl ouvre la partie choisie, avec sa liste, son fichier, ses
modifications et son historique d'annulation. Une partie dont les modifications ne sont pas enregistrées est gardée
telle quelle jusqu'à ce que vous y reveniez. *Récentes*, sur le bandeau, les liste aussi : un clic en ouvre une, et le
bouton droit sur une partie modifiée abandonne ses modifications (Ctrl+Y les rétablit).

Une partie ouverte depuis la liste d'une base y garde sa place : Ctrl+← et Ctrl+→ ouvrent la partie précédente et la
suivante de la liste, ou de son filtre, au même coup quand la partie passe par la position affichée.

### L'onglet Arbre
<!-- en: the-tree-tab 33be3133 -->

L'onglet Arbre donne les coups joués depuis la position affichée : leurs parties, les parts des victoires des Blancs,
des nulles et des victoires des Noirs, le score, l'Elo moyen, la performance du camp au trait (d'après la table de la
FIDE) et la dernière année où le coup a été joué. Ses sources sont des boutons au-dessus des coups :

- **Mes bases** : vos bases additionnées, coup par coup (le bouton droit choisit lesquelles ; la part de chacune
  s'affiche au curseur sur les parties) ;
- chaque base dont l'arbre d'ouvertures est construit, et chaque livre Polyglot de la bibliothèque ;
- **Maîtres (Lichess)**, **Lichess** (le bouton droit choisit ses cadences et ses classements) et le joueur dont vous
  avez importé les parties : l'explorateur d'ouvertures de Lichess, qui demande un compte associé (voir [Associer votre
  compte](#associer-votre-compte)).

Le coup sous la souris, ou choisi avec ↑ ↓, s'affiche en flèche bleue sur l'échiquier ; un clic ou Entrée le joue, et
`*` ou son étoile le marque dans le répertoire actif (voir [La page Ouvertures](#la-page-ouvertures)). Quand la ligne
de la partie quitte la base, l'onglet dit à quel coup, et si ce coup est une **nouveauté**, ce que confirme une
recherche de position (*Voir la dernière position connue*). L'arbre d'une base est construit après chaque import, et
de nouveau en arrière-plan après qu'une partie y a été enregistrée, sa progression affichée avec *Annuler*. Les notes
de vos études de théorie accompagnent les coups, quelle que soit la source : une colonne *Théorie*, et *Ce que disent
vos études* sous les coups (voir [Études de théorie](#études-de-théorie)). *Rapport sur cette position*, à droite des
parties, ouvre son rapport d'ouverture (voir [Le rapport d'ouverture](#le-rapport-douverture)) ; la cloche à côté suit la
position (voir [Dans vos lignes, et les positions suivies](#dans-vos-lignes-et-les-positions-suivies)). L'ouverture de
la position, sous les noms de Lichess, s'affiche au-dessus des coups quelle que soit la source, et sous l'échiquier ; un
clic la montre dans le catalogue (voir [Le catalogue des ouvertures](#le-catalogue-des-ouvertures)).

### Parties de référence
<!-- en: reference-games 28f65a51 -->

L'onglet Références cherche les parties les plus fortes de la position dans vos bases, en arrière-plan : les plus
fortes d'abord (selon le classement moyen des joueurs), puis les plus récentes ; un clic en ouvre une. Tôt dans
l'ouverture, trop de parties atteignent la position pour chercher les plus fortes : l'onglet Arbre en dit plus.
*Toutes les parties de la position dans « … »* les liste dans la base. Pour les écrire dans la partie, voir [Une partie
annotée avec les parties antérieures](#une-partie-annotée-avec-les-parties-antérieures).

### L'onglet Finales
<!-- en: the-endgames-tab 330bcfca -->

Le sixième onglet de l'Échiquier d'étude, Alt+6, dit ce que les tables de finales disent de la position affichée, une
fois qu'il reste sept pièces ou moins, ou huit avec un pion de chaque camp sur une même colonne (les tables op1 de
Lichess) ; grisé au-delà, il le dit quand on le choisit. En haut, le verdict (*Gain des Blancs*, *Nulle*, *Gain des
Blancs, mais nulle par la règle des 50 coups*), d'où il vient et la distance de la fin : les coups jusqu'au mat jusqu'à
six pièces (DTM, comme l'appellent d'autres programmes), à sept les coups jusqu'à une prise ou un coup de pion (DTZ), à
huit les coups jusqu'à la prochaine prise, promotion ou mat (DTC). Puis les coups, groupés selon l'issue qu'ils
laissent au camp qui les joue, les meilleurs d'abord : *Garder le gain*, *Garder la nulle*, *Gâcher le gain : nulle*,
*Perdre*… Un coup qui gâche le résultat est dit avec la raison : la réponse qui le réfute et ce que disent alors les
tables (*→ 52…Rxh7 · Gain des Noirs : mat en 19 coups*). Un coup survolé montre sa ligne principale sur l'échiquier ;
un clic le joue, en variante quand la partie a pris un autre chemin, comme sur l'échiquier. Quand la partie continue
depuis la position, l'assistant dit ce qu'a fait son coup, instruit par les tables (*52.Txh7 perd : après 52…Rxh7, les
tables donnent le mat aux Noirs en 19 coups. 52.g5 gardait la nulle théorique (tables à 7 pièces).*), écrit d'après
leurs seuls verdicts : il ne le dit que quand elles le disent.

Vos tables sur le disque répondent d'abord (Syzygy, celles qu'utilisent l'adjudication des tournois et les finales de
la page Entraînement : leur verdict et les coups jusqu'à une prise ou un coup de pion, pas de distance au mat) ; celles
de Lichess répondent pour les positions qui leur manquent, une fois autorisées. La première fois, l'onglet demande :
pour cette position, toujours, ou pas maintenant (*Toujours* peut être changé sur la page Lichess, sous *En ligne pour
l'analyse*). Seul le FEN de la position part vers tablebase.lichess.ovh, sans compte, une requête à la fois : la
position que vous regardez, et les lignes principales de ses coups, celles qui gâchent le résultat d'abord et les autres
quand elles sont survolées. Chaque réponse est gardée dans votre profil et n'est jamais redemandée. L'onglet Analyse
garde le verdict et sa distance, avec un lien vers cet onglet. L'onglet est verrouillé pendant qu'une de vos parties se
joue sur Lichess, comme l'onglet Analyse, et masqué pendant une partie contre un moteur jusqu'à sa fin.

### Plus loin avec l'explorateur
<!-- en: the-explorer-more 1471aca0 -->

Avec les sources de Lichess dans l'onglet Arbre, **les parties que nomme l'explorateur** viennent sous les coups : les
parties de maîtres qui atteignent la position (*Parties de maîtres*), ou les parties fortes jouées sur Lichess ; un
clic demande la partie à Lichess et l'ouvre sur l'échiquier, à la position que montrait l'arbre.

Avec la source *Lichess* (tous ses joueurs), *Chaque coup mois par mois* demande à Lichess, pour chaque coup listé,
combien de parties l'ont joué mois par mois : une ligne de ses deux dernières années dans la colonne *Par mois*, verte
quand il est plus joué ces derniers temps, rouge quand il l'est moins ; sous la souris, ses parties des six derniers
mois contre celles des six mois d'avant. Le résumé dit la même chose de la position. Cela coûte une requête par coup,
aussi l'option reste-t-elle désactivée tant que vous ne la demandez pas ; l'explorateur des maîtres n'a pas de mois.

### Le rapport d'ouverture
<!-- en: the-opening-report afcea637 -->

Le **rapport d'ouverture** d'une position rassemble ce que vos bases en savent. Il s'ouvre depuis *Rapport sur cette
position* de l'onglet Arbre, depuis une ligne de la page Ouvertures (le bouton droit sur une lacune : *Rapport
d'ouverture*), depuis le catalogue (*Son rapport d'ouverture*) et depuis Ctrl+K, *Rapport d'ouverture* ; il s'affiche à la place de la page Échiquier, Échap revenant à
la position. Il est refait à chaque ouverture, en arrière-plan à basse priorité, section par section avec sa
progression et *Annuler* : une fraction de seconde pour la plupart des positions, une seconde environ pour une position
de millions de parties.

En haut : la position, son ouverture (les ouvertures nommées de Lichess) et les coups qui y mènent ; puis ses sources,
celles de l'onglet Arbre : vos bases dont l'arbre d'ouvertures est construit (celles qu'additionne *Mes bases*), avec
leurs parties ; **Maîtres (Lichess)** et **Lichess** avec les vitesses et les classements de l'onglet Arbre, cochées
quand l'onglet Arbre les montre, ou d'un clic (elles demandent la position à l'explorateur de Lichess, comme le fait
l'onglet Arbre, et demandent un compte associé) ; et d'où viennent les évaluations. *Au répertoire* ajoute la première
ligne principale au répertoire actif (Ctrl+Z la retire) ; *Imprimer…* fait du rapport un PDF, son résumé marqué comme
celui de l'assistant, et *Page HTML* une page à part dont les lignes principales se rejouent sur un échiquier (voir
[Exporter et imprimer](#exporter-et-imprimer)). Six sections suivent (Ctrl+Page suiv. et Ctrl+Page préc. passent de
l'une à l'autre) :

- **Lignes** : les coups joués depuis la position avec les chiffres de l'onglet Arbre (parties, gains des Blancs,
  nulles et gains des Noirs, score, Elo moyen, performance, dernière année) et une évaluation : celle de Lichess, gardée
  hors ligne (voir [Les évaluations de Lichess hors ligne](#les-évaluations-de-lichess-hors-ligne)), sinon celle du
  moteur de l'analyse (un million de nœuds sur un thread, pour les cinq premiers coups qui n'en ont pas) ; sa source et
  sa profondeur sous le curseur. Un clic, ou ↑ ↓ et Entrée, joue le coup sur la page Échiquier. Puis les **lignes
  principales** : les suites les plus jouées, tant qu'elles gardent un cinquième des parties de leur premier coup, avec
  les parties qui vont jusqu'à leur fin et le score des Blancs ; un clic en montre une sur la page Échiquier ;
- **Plans et structures** : les structures de pions au 20e coup (dix coups plus loin pour une position plus tardive)
  dans les parties de la position, telles que les nomment les faits de l'assistant, *déjà sur l'échiquier* quand la
  position en a déjà une ; et ce que font les joueurs dans les quinze coups suivants : les poussées de pions (une, ou
  deux à la suite : *b4 puis b5*) et les trajets des pièces (comme la recherche Manœuvre suit une pièce) joués dans un
  dixième des parties ou plus, trois pour chaque camp, avec leur part et le score des Blancs. Un plan que connaissent
  les faits de l'assistant est nommé (*L'attaque de minorité : b4 puis b5*). Ce sont des fréquences, pas des conseils ;
  elles demandent 50 parties, et une position de plus de 20 000 parties est comptée sur un échantillon régulier de
  celles-ci. Un clic montre ces parties dans la liste ;
- **Parties clés** : la plus forte (le classement moyen des joueurs le plus haut), la plus récente à 2500 et plus en
  moyenne, et la première partie d'une nouveauté répétée depuis, chacune avec sa raison et le plan qu'elle joue ;
  *Ouvrir* la montre sur la page Échiquier à la position (*Revenir au rapport* y ramène) ;
- **Nouveautés** : le long des lignes principales, les coups joués pour la première fois dans les cinq dernières années
  de vos bases et répétés depuis, avec leur première année, combien de fois ils ont été répétés et leur score ; et votre
  propre partie qui a quitté vos bases là (vos noms sont ceux de *Réglages › Vos noms*). La première année d'un coup
  vient des arbres, qui contiennent toutes les parties qui atteignent sa position dans leurs 60 premiers demi-coups ;
  votre partie est confirmée par une recherche de la position, comme l'onglet Arbre confirme une nouveauté ;
- **Caractère** : le genre de parties que donne la position, en chiffres de ses parties (voir [Le caractère d'une
  ouverture](#le-caractère-dune-ouverture)) ;
- **Résumé** : le résumé du rapport par l'assistant, écrit par son modèle d'après les seuls chiffres et faits du
  rapport (voir [Le résumé du rapport](#le-résumé-du-rapport)).

Une position qu'atteignent moins de 50 parties donne ses coups et ses parties, sans plans ni structures (*Ajouter les
joueurs de Lichess comme source*). Sans base dont l'arbre couvre ses parties, le rapport est fait des maîtres de
Lichess, avec *Reconstruire l'arbre de …* et *Importer une base*. Hors ligne, vos bases et les évaluations gardées hors
ligne répondent, et les sources de Lichess montrent les derniers chiffres que le rapport a gardés pour la position,
datés. Sans moteur ni évaluations de Lichess gardées hors ligne, les évaluations restent vides et le résumé n'en dit
rien (*Télécharger Gaia…*). Pendant qu'une de vos parties se joue en direct sur Lichess, le rapport est verrouillé, et
revient de lui-même à sa fin ; sur la position d'une partie par correspondance, les lignes et les chiffres de vos bases
restent (Lichess autorise un livre et une base), les évaluations, l'explorateur de Lichess et le résumé attendent. Rien
ne quitte la machine sinon ce qu'envoie l'onglet Arbre : les sources Lichess cochées.

### Le caractère d'une ouverture
<!-- en: an-openings-character cb3e97a6 -->

L'onglet **Caractère** du rapport d'ouverture dit à quel genre de parties mène la position, en chiffres de ses parties,
jamais en conseils. Il compte les parties où sont comptés les plans et les structures (toutes, ou un échantillon
régulier de 20 000), à partir de 50 parties. Les coups sont numérotés depuis le début de chaque partie ; pour une
position après le coup 15, les chiffres sont lus dix coups après elle, puis encore dix coups plus tard, et les titres
disent à quels coups.

- **Parties décisives** : les parties gagnées par l'un ou l'autre camp, parmi celles qui ont un résultat, avec les gains
  des Blancs, les nulles et les gains des Noirs ;
- **Plus de dames au coup 20** : les parties dans lesquelles les deux dames ont quitté l'échiquier au coup 20, de
  quelque façon que ce soit ;
- **Longueur** : la longueur moyenne des parties en coups (le dernier coup des Blancs compte seul pour un), et la
  longueur que la moitié d'entre elles ne dépasse pas ;
- **Atteignent le coup 20 · le coup 30** : les parties encore en cours à ces coups ;
- **Ruptures de pions** : dans les quinze coups après la position, les coups de pion qui prennent un pion ou viennent en
  attaquer un (un levier : *…c5* contre d4, *cxd4*), chacun avec la part des parties qui le jouent en barre ; les huit
  les plus joués, dans un centième des parties au moins ;
- **Échanges dans les 20 premiers coups** : une pièce prise par une pièce de même nature (un fou par un fou…), comptée
  dans chaque partie et divisée par le nombre de parties ;
- **Colonnes ouvertes au coup 20** : les colonnes sans pion d'aucun camp, avec leur part des parties qui y arrivent ;
- **Les ordres de coups qui y mènent** : les coups depuis le départ habituel par lesquels les parties atteignent la
  position, un autre premier coup compris, avec leurs parties et leur part ; les parties d'autres ordres, ou partant
  d'une position mise en place, sont comptées en dessous ;
- **Où sont les pièces au coup 20** : pour les cavaliers blancs, les fous blancs, les cavaliers noirs ou les fous noirs,
  un échiquier dont les cases sont plus sombres là où une telle pièce se trouve dans plus de parties, la part d'une case
  au curseur, et les six cases où elle se trouve le plus ;
- **Quand chaque pièce bouge pour la première fois** : le coup moyen auquel chaque pièce bouge pour la première fois,
  selon la case d'où elle part, dans les parties où elle bouge (le roque déplace le roi et sa tour) ;
- **Ce qui reste au coup 30** : les cavaliers, fous, tours et dames de chaque camp en moyenne, dans les parties qui y
  arrivent.

Un clic sur une rupture de pions ou un ordre de coups montre ces parties dans la liste de leur base, comme le fait un
plan. Les chiffres sont imprimés avec le rapport, et dans sa page HTML, après les plans et les structures.

### Le résumé du rapport
<!-- en: the-reports-summary a859f9a6 -->

Le résumé s'écrit par passages : la structure de pions, les plans de chaque camp, les coups joués, la ligne
principale, les évaluations. Le modèle de l'assistant écrit chacun d'après les seuls chiffres de ce passage, tenu par
une grammaire qui ne le laisse nommer que les coups de la position, les lignes du rapport, leurs cases et leurs
chiffres ; puis le vérificateur lit chaque phrase : un chiffre doit être un de ceux que le rapport donne pour ce que
nomme la phrase, un coup un de ceux de la position ou de ses lignes, un plan ou une structure un de ceux qu'a le
rapport et du camp qu'elle dit, et elle ne donne aucun conseil. Un passage refusé est réécrit une fois ; refusé deux
fois, le passage de la version type reste, et le curseur dessus dit pourquoi. *Sur quoi il s'appuie* liste les
chiffres, les faits et les évaluations utilisés ; une carte dit ce que le vérificateur a refusé. *La version type*
montre le résumé des phrases types, *Réécrire* fait écrire le modèle autrement, *Copier* le copie. Sans le modèle (pas
téléchargé, un autre fichier GGUF, ou pendant qu'un tournoi sur cette machine occupe le processeur), les phrases types
l'écrivent d'après les mêmes chiffres, en anglais ou en français. Sur le processeur, un résumé prend quelques secondes
par passage.

### Le bilan d'une partie
<!-- en: the-review-of-a-game 7c5c4437 -->

Sur l'Échiquier d'étude, la partie d'un tournoi montre en haut de l'onglet *Bilan* ce que pensaient ses deux moteurs, dès
son ouverture et sans aucune analyse : les chances des Blancs au fil de la partie selon chaque moteur à ses propres
coups (d'après la part de gains, de nulles et de pertes qu'il a donnée, retournée pour les Noirs, sinon d'après son
évaluation convertie comme le fait le bilan), le livre ombré, les passages où les deux moteurs voyaient des parties
différentes teintés ; en dessous, le temps de chaque coup, celui des Blancs au-dessus de la ligne et celui des Noirs en
dessous ; le temps, la profondeur moyenne et la vitesse de chaque moteur. Puis ses moments, chacun à un clic : comment
chaque moteur voyait la partie à la sortie du livre, où ils n'étaient pas d'accord, où les tables de finales sont
entrées dans une recherche, où un mat a été vu, et comment la partie s'est terminée. Une fois la partie analysée, la
courbe du bilan est dessinée par-dessus les leurs, plus épaisse.

Sur l'Échiquier d'étude, l'onglet *Bilan* à côté de la notation lit l'analyse de la partie (Alt+G) comme le ferait
un entraîneur :

- en haut, les chances des Blancs au fil de la partie, avec les moments clés en points (foncés pour un bon coup,
  orange pour une erreur) ; un clic va au coup ;
- la théorie de la partie dans l'une de vos bases (celle de l'onglet Arbre, sinon la première) : ses coups du livre ne
  sont pas jugés, et sa nouveauté est nommée ; le livre s'arrête avant la première erreur que voit le moteur. Les coups
  qu'a joués le livre d'ouvertures d'un tournoi (`{book}` dans le PGN) ne sont pas jugés non plus ;
- **Moments clés** : les coups des points, chacun avec son verdict (une erreur avec les chances qu'elle a perdues et le
  meilleur coup, un seul coup avec le deuxième meilleur coup du moteur : *Seul coup. Gaia : +0.62, le suivant +0.31.*),
  et l'endroit où commence la finale ;
- **Les moments clés, en mots**, **L'histoire de la partie**, et **Ce qu'il faut travailler**, pour chaque camp, avec
  les coups qui le montrent ; un clic va au coup.

La même partie reçoit toujours le même bilan : les mêmes scores, symboles, moments clés et commentaires, quoi que
fasse la machine. L'analyse de la partie sur l'Échiquier d'étude compte des nœuds plutôt que du temps : chaque position
est cherchée sur 20 000 nœuds à la première passe, quatre fois plus à chaque passe, jusqu'au choix à côté du bouton
(320 000, 1 280 000, 5 120 000 ou 20 480 000 nœuds par position, ou *jusqu'à l'arrêt*), sur un seul thread et
depuis un hash vide, pour que le résultat d'une position ne dépende que du moteur et de la position. Plusieurs
positions sont cherchées à la fois, un processus de moteur chacune : autant que l'analyse a de threads, ou la moitié
des cœurs du processeur, jusqu'à quatre, quand c'est davantage ; moins pendant qu'un tournoi joue sur cette machine,
qui garde ses cœurs. Là où le coup joué était le choix du moteur et où la position n'est pas déséquilibrée, une seconde recherche de
la position avec deux lignes donne le deuxième meilleur coup : un seul coup est annoncé avec lui.

Les positions de la finale à sept pièces ou moins peuvent être jugées exactement par les tables de Lichess,
interrogées une fois pour cette partie ou toujours. *Commenter les moments clés* écrit un commentaire de l'assistant
sur chacun, en arrière-plan, à côté du commentaire qu'un coup peut déjà avoir (l'analyse de Lichess, le vôtre, celui
d'un annotateur), qui n'est jamais remplacé ; *Annoter la partie* écrit les évaluations, les symboles et les meilleures
lignes dans la notation. Ctrl+Z retire l'un comme l'autre.

**L'histoire de la partie** est écrite par le modèle de l'assistant quand il est là, en arrière-plan, à partir des
faits du bilan : ses verdicts et ses évaluations, les moments clés, l'ouverture, la finale et la façon dont la partie
s'est terminée, avec ce qu'ont dit les tables de Lichess. Chaque passage est tenu à ces faits par le vérificateur des
commentaires : chaque coup, évaluation et nom qu'il cite doit venir du bilan. Un passage refusé est réécrit ; refusé
deux fois, il cède la place à celui de la version type. Une carte de la couleur de l'assistant dit que le modèle a
écrit l'histoire et qu'elle a été vérifiée, et ce que le vérificateur a refusé. *La version type* montre à sa place
l'histoire écrite par les commentaires types, *La réécrire* la fait raconter autrement par le modèle (Ctrl+K aussi),
*La copier* copie l'histoire affichée. Sans le modèle (pas téléchargé, ou un autre fichier GGUF qui n'a pas appris les
commentaires de RookStudio), ou pendant qu'un tournoi occupe le processeur de cette machine, l'histoire est la version
type, comme elle le dit. Rien ne quitte la machine.

### La difficulté de jeu d'une partie
<!-- en: how-hard-the-game-was-to-play b5a22f0d -->

Une fois une partie analysée dans l'espace Échecs (Alt+G), une courte passe cherche de nouveau chaque position hors
théorie, en arrière-plan : cinq lignes, 200 000 nœuds, un thread, depuis un hash vide, pour que le résultat soit le
même d'une machine à l'autre. Elle attend pendant que l'analyse de l'Échiquier tourne, est gardée avec la partie dans
le profil, et refaite quand la partie change.

Sous la courbe du bilan, une bande pour chaque camp montre la difficulté de chacune de ses positions (la théorie
hachurée, puis calme, technique, tranchant et très tranchant) ; l'infobulle d'une case dit combien de coups y tenaient,
un clic y va. L'onglet Bilan ajoute, pour chaque camp, ses positions tranchantes, sa précision dans celles-ci, les
coups qui y ont tenu, sa plus longue série difficile, et si sa partie était *facile à jouer* (moins d'un tiers de ses
positions tranchantes) ou *exigeante*, puis une phrase sur qui a eu la partie la plus difficile. Chaque moment clé dit
combien de coups y tenaient et si l'un d'eux a été joué. Le dossier d'un joueur ajoute sa précision dans ses positions
tranchantes, d'après celles de ses parties dont la difficulté est connue.

### Ce qu'écrit l'annotation
<!-- en: what-the-annotation-writes f27f84d4 -->

*Annoter la partie* écrit le bilan dans la notation, chaque mot tenu aux chiffres de l'analyse :

- l'évaluation après chaque coup, et les symboles ?!, ? et ??, □ pour un seul coup, N pour une nouveauté ;
- après une erreur, la ligne qu'il fallait jouer, terminée par son évaluation ;
- **!** pour un meilleur coup difficile à trouver (la première passe du bilan en préférait un autre, et il devance le
  suivant de 10 points de score attendu), **!!** pour un sacrifice correct ou le seul coup gagnant, **!?** pour une
  tentative risquée qui réussit (un sacrifice ou un échec, pas le meilleur, à moins d'une imprécision derrière, et la
  réponse jouée perd) ;
- après un bon coup, un autre qui vaut autant (*ou 9…Rh8 …*) ;
- aux moments clés, le coup tentant évité à juste titre, une prise, un échec ou le choix de la première passe qui perd
  au moins autant qu'une erreur, avec la réponse qui le réfute (*Pas 8.Fxh7+? Rxh7 9.Cg5+ Fxg5*) : le moteur d'analyse
  en pèse trois au plus par coup ;
- la nouvelle menace d'un coup, de mat ou sur une pièce (*avec la menace 13.Dh7#*) ;
- un mot en tête de la partie pour un camp qui a joué à 90 % ou plus sans erreur.

Ce qu'elle écrit se choisit sous son bouton (▾), et est gardé pour la prochaine fois : la perte dès laquelle part une
meilleure ligne (l'imprécision, l'erreur ou la gaffe) et sa longueur, les évaluations, les alternatives, les marques,
les coups tentants, les menaces, l'éloge, et huit sortes de signalements dits d'un mot là où chacun apparaît pour la
première fois (pièces en prise, matériel non pris, pièces enfermées et clouées, positions tranchantes, menaces de mat,
pions passés, attaques doubles, pièces fortes), jusqu'à un coup donné. Une ligne sous le bouton les résume ; *Les
réglages d'origine* les remettent. L'annotation tourne en arrière-plan ; ce qu'un annotateur a écrit reste (un coup
qu'il a jugé garde son symbole), et Ctrl+Z retire toute l'annotation.

### Une partie annotée avec les parties antérieures
<!-- en: a-game-annotated-with-earlier-games 6a909a6f -->

Ctrl+K *Annoter avec les parties antérieures…* sur l'Échiquier d'étude écrit dans la partie ce qu'ont joué les parties
antérieures de sa ligne. Une feuille prend la place des coups : ce qui sera écrit s'affiche en bleu dans un aperçu de la
notation, les réglages à côté (dessous quand la colonne est étroite), et une ligne dit ce qui est lu (*Lu dans Mes
bases : 3 bases, 2 400 000 parties*). Les bases sont lues en arrière-plan, avec les positions lues jusqu'ici ; Échap
annule. **Entrée** écrit tout, **Échap** revient. Ctrl+Z reprend tout d'un coup, et *Nettoyer la partie…* retire plus
tard les variantes et les commentaires.

- **Les écarts, en courtes variantes** (proposé). La ligne de la partie est parcourue de son premier coup à sa
  nouveauté. À chaque coup où les parties antérieures ont joué un autre coup plus souvent que celui de la partie (une
  égalité laisse la partie sur la voie principale : rien n'est écrit), la partie la plus forte d'un autre coup (le
  classement moyen des joueurs, puis la plus récente, comme le dit l'onglet Références), quand elle est classée
  au-dessus des joueurs de la partie (n'importe quelle partie quand la partie n'a pas de classements), voit ses coups
  suivants écrits en variante, six demi-coups par défaut, terminée par ses joueurs, son année et son résultat :
  *(6.Be2 cxd4 7.cxd4 Nh6 8.b3 Nf5 Sorel – Vidal, 2019, ½-½)*. Les coups sont comptés dans toutes les sources, les
  maîtres de Lichess aussi. Une variante par coup au plus. À la nouveauté, la partie la plus récente qui avait atteint
  la position, quelle que soit sa force, *la dernière partie connue ici*. Une variante que la partie a déjà, commençant
  par le même coup, est laissée telle quelle.
- **Les parties suivies, en commentaires.** Plus court à lire : là où la partie la plus forte qui avait suivi la ligne
  jusque-là cesse de la suivre, son nom après le dernier coup qu'elles avaient en commun, *jusqu'ici : Kovacs – Ibarra,
  2022, 1-0* ; puis la plus forte suivante qui la suit encore, jusqu'à la nouveauté.

Dans les deux cas, la nouveauté reçoit **N** : le premier coup qu'aucune partie antérieure n'avait joué, à moins qu'une
partie antérieure n'ait atteint la position d'après par d'autres coups, comme le dit la théorie du bilan ; un coup qui a
déjà N n'en garde qu'un. Un commentaire avant le premier coup dit jusqu'où allait la théorie : *Parties antérieures (Mes
bases) : 1 860 parties jusqu'à 10…Kb8 ; la partie quitte la théorie à 11.Bh3.* Un coup de théorie est un coup qu'au
moins cinq parties antérieures ont joué (un réglage, de 1 à 100). Les commentaires sont écrits en texte simple, ou dans
la langue de l'interface là où le commentaire a déjà des langues marquées (voir [Un commentaire en plusieurs
langues](#un-commentaire-en-plusieurs-langues)). Un clic sur les joueurs d'une référence ouvre leur partie, quand elle
vient d'une de vos bases.

**Antérieure** veut dire jouée avant la date de la partie, comparée sur ce que disent les deux dates : une partie de la
même année sans son mois n'est pas comptée ; une partie sans date compte comme antérieure, et une partie à annoter sans
date prend toutes les parties. La partie elle-même et ses copies ne comptent jamais : sa propre fiche dans la base, une
partie de son année qui seule a joué sa nouveauté et, pour une partie sans date, une partie des mêmes joueurs et de la
même longueur. Tôt dans l'ouverture, les positions qu'atteignent plus d'un dixième des parties (ou plus de 50 000)
n'ont pas de référence : la partie la plus forte y a joué une autre ouverture, et l'onglet Arbre en dit plus.

**Lire dans.** *Mes bases* (chacune de vos bases de la page Bases), *Une base choisie…* (une de plus, ou seule : celle
d'un tournoi, un fichier ouvert, l'une des vôtres), et *Lichess · Masters* une fois votre compte Lichess associé,
décoché par défaut. Les maîtres sont interrogés avec une requête pour chaque position de la ligne et une de plus pour
chaque référence écrite, une à la fois, et la feuille les compte (*Lichess Masters : 23 requêtes*). Seul le FEN de la
position part vers Lichess, avec votre jeton, et rien de vos bases ; les parties des maîtres des années antérieures à
celle de la partie sont comptées. Si Lichess cesse de répondre, la feuille dit où et pourquoi, et vos bases continuent
seules. La commande est refusée pendant qu'une de vos parties se joue sur Lichess. Sans base, la feuille le dit et
propose d'en choisir une. Les réglages sont gardés pour la fois suivante ; *Les réglages d'origine* les rétablit.

**De nombreuses parties.** Dans la liste de la page Bases, Ctrl+K *Annoter avec les parties antérieures…* fait de même
pour les parties choisies, celles du filtre ou toute la base, avec les mêmes réglages, en arrière-plan avec sa
progression et *Annuler*. Au-delà de 1 000 parties, une version de la base est gardée d'abord ; Ctrl+Z l'annule d'un
seul geste. Lichess n'y est pas proposé : une requête pour chaque position de chaque partie, ce serait trop. Quand la
base annotée est l'une de celles lues, chaque partie compte les autres selon leur date, jamais elle-même.

D'autres programmes appellent ces parties des parties de référence, et le premier coup qu'aucune partie antérieure
n'avait joué une nouveauté (NT).

### Chaque coup expliqué
<!-- en: every-move-explained 5f600fec -->

*Expliquer chaque coup*, dans l'onglet *Bilan* (ou Ctrl+K), donne à chaque coup de la partie une ligne, dans l'onglet
*Explications* à côté des coups ; sans bilan, la partie est d'abord analysée (Alt+G), et ses coups expliqués une fois
le bilan fait. Les lignes arrivent en arrière-plan, chacune dès qu'elle est écrite, avec le nombre de lignes faites et
*Annuler* ; celles déjà écrites restent, et *Expliquer le reste* les termine plus tard.

- **La théorie** est regroupée : une ligne pour chaque nom d'ouverture qu'atteignent ses coups, trois au plus, avec les
  parties de vos bases qui ont atteint sa dernière position (*théorie, 61 204 parties de vos bases*).
- **Un coup trop simple pour plus** est dit en un mot : *Reprise forcée.*, *Seul coup légal.*
- **Les autres** reçoivent une phrase du modèle de l'assistant, écrite d'après les faits de la position, sa grammaire
  ne le laissant nommer que des coups légaux, chaque phrase lue par le vérificateur ; une phrase que le vérificateur
  refuse est remplacée par la phrase type, et survoler *phrase type : le vérificateur a refusé la phrase du modèle* dit
  pourquoi. Sans le modèle, les phrases types les écrivent ; quand elles n'ont rien à dire, ce sont les mots du bilan
  lui-même (*Le moteur préférait 14…Ff5.*).

Chaque ligne dit d'où elle vient : la théorie, le modèle, une phrase type, un mot, le bilan. *Tous les coups*, *Les
coups qui comptent* (les coups marqués, les coups uniques, les tournants, la nouveauté) et *Les moments clés* choisissent
lesquels s'affichent ; un clic va au coup. Le résumé les compte et donne le temps que prend un coup, faits rassemblés
et phrase du modèle vérifiée : environ un quart de seconde pour la phrase sur un GPU, quelque 3 secondes par coup sur
un processeur partagé avec d'autres travaux (32 coups expliqués en une minute et demie). Elles sont gardées avec le
bilan, à côté des coups, jamais dans la partie : *Les écrire dans la partie* en fait des commentaires de l'assistant,
marqués comme les siens dans le PGN, à côté du commentaire qu'un coup a déjà, qui n'est jamais remplacé ; Ctrl+Z les
retire tous. Rien ne quitte la machine. Verrouillé pendant qu'une de vos parties se joue sur Lichess, masqué pendant
une partie contre un moteur jusqu'à sa fin.

### La visite guidée et « Pourquoi pas ? »
<!-- en: the-guided-visit-and-why-not f67b11ea -->

*Visite guidée*, dans l'onglet *Bilan* (ou Ctrl+K), vous fait parcourir les moments clés du bilan l'un après l'autre
(ses coups marqués quand il n'en a pas) : l'échiquier montre la position avant le coup de la partie, et demande *Avant
de voir pourquoi : qu'auriez-vous joué ?* Joue le coup sur l'échiquier ou tapez-le ; rien n'est montré avant votre
réponse, ni l'évaluation, ni une flèche, ni la notation de la partie, et Espace dit *Je ne sais pas*. Puis votre réponse
est jugée comme *Deviner les coups* juge une proposition (voir [Deviner les coups](#deviner-les-coups)) : le coup du
moteur 3 points, un coup aussi bon 2, un coup jouable 1, sinon 0, par le moteur de l'analyse, une seconde pour chacun ;
l'échiquier montre votre coup en bleu, celui du moteur en vert et celui de la partie en orange, avec une explication
tenue aux faits du bilan et ce sur quoi elle s'appuie (le moteur du bilan et sa ligne, les faits des positions). Entrée
passe au moment suivant, *Voir la ligne* joue la ligne du moteur sur l'échiquier, Échap arrête. Une mauvaise réponse,
aucun point ou *Je ne sais pas*, devient une carte à revoir aujourd'hui, comme vos erreurs (voir [Vos erreurs en
exercices](#vos-erreurs-en-exercices)) : la position, le coup du moteur à trouver.

**Pourquoi pas ?** (Alt+Q) pose d'une seule touche la question *Comparer* de l'assistant (voir
[Questions](#questions)), partout où un coup s'affiche : après un coup essayé sur l'échiquier (une variante, comme
toujours), il oppose ce coup à celui de la partie ; sur le coup même de la partie, le meilleur du bilan contre lui ; le
bouton droit sur une ligne d'un moteur dans l'onglet Analyse, ou sur un coup de l'onglet Arbre, propose *Pourquoi
pas … ?* ; dans la visite guidée, *Pourquoi pas un autre coup ?* oppose votre réponse, ou le coup de la partie, à celui
du moteur. La réponse arrive dans l'onglet Questions (dans la visite, en dessous) : le moteur après chacun des deux
coups (un thread, 300 000 nœuds par position), les faits des deux positions, les parties et le score de vos bases, la
suite ; *Ajouter à la notation* l'écrit, comme pour toute question. Pas de conversation libre : l'assistant répond ce
qu'établissent le moteur, vos bases et les faits. Les deux sont verrouillés pendant qu'une de vos parties se joue sur
Lichess, et masqués pendant une partie contre un moteur jusqu'à sa fin.

### Exporter et imprimer
<!-- en: exporting-and-printing c7485950 -->

*Exporter…* sous l'Échiquier d'étude, à côté de *Copier le FEN* et de *lichess.org…*, ouvre la feuille Export à la
place de la page ; Échap y revient. Ses formats sont des pastilles en haut, celui choisi la dernière fois déjà choisi
(<kbd>Ctrl</kbd>+<kbd>Page suiv.</kbd> et <kbd>Ctrl</kbd>+<kbd>Page préc.</kbd> les parcourent) ; sa gauche montre le
fichier tel qu'il sera, sa droite ce qui y entre, et chaque format garde ses réglages pour la fois suivante. Entrée
enregistre : la boîte de dialogue du système s'ouvre dans le dossier choisi la dernière fois. Tout est fait par
RookStudio, sur votre disque : rien n'est envoyé nulle part (partager une partie sur lichess.org, c'est le rôle de
*lichess.org…*, voir [Positions et parties vers Lichess](#positions-et-parties-vers-lichess)).

- **Page HTML** : un seul fichier qui contient tout, qui s'ouvre sans Internet, sur un téléphone aussi, et peut être
  envoyé tel quel. L'échiquier aux couleurs et aux pièces de l'application, les coups, leurs commentaires et leurs
  variantes ; un clic sur un coup le montre, dans une variante aussi, avec les flèches et les cases dessinées à ce
  coup ; <kbd>←</kbd> <kbd>→</kbd> <kbd>Origine</kbd> <kbd>Fin</kbd> parcourent les coups et <kbd>F</kbd> retourne
  l'échiquier. Ce qu'il contient se coche : les commentaires, les variantes, les flèches et les cases, les commentaires
  de l'assistant (marqués comme les siens), les évaluations et leur courbe, les pendules. Son poids est estimé avant
  l'enregistrement. Depuis la page Bases, ou depuis la page Échiquier quand sa partie a été ouverte depuis la liste
  d'une base, la page contient cette partie ou les parties du filtre, choisies dans une liste en haut
  (<kbd>Page préc.</kbd>, <kbd>Page suiv.</kbd>) ; au-delà de 200 parties elle serait trop lourde à ouvrir, et la
  feuille demande : une page par partie dans un dossier, avec leur liste (`index.html`), ou les 200 premières. Une
  partie avec une vidéo, une leçon ou des images dans ses commentaires s'enregistre en dossier : la page, `index.html`,
  qui rejoue la partie au rythme de sa vidéo ou de sa leçon, et ses médias à côté d'elle (voir [Une vidéo à côté de la
  partie](#une-vidéo-à-côté-de-la-partie), [Une leçon enregistrée sur
  l'échiquier](#une-leçon-enregistrée-sur-léchiquier)). Une partie aux commentaires en plusieurs langues montre la
  langue du navigateur du lecteur.
- **Diagramme, PNG ou SVG** : la position affichée, avec les flèches et les cases dessinées à ce coup (le bouton
  droit), les coordonnées, un point près du bord du camp au trait, les Noirs en bas quand c'est aux Noirs de jouer (si
  coché), le dernier coup (si coché) et une légende sous l'échiquier, qui commence par *Trait aux Blancs* et s'écrit
  comme vous voulez (*Les Blancs jouent et gagnent*). Aux couleurs de l'application, ou en noir et blanc pour
  l'impression. Le PNG fait 480 pixels de large, ou le double pour un écran dense ; le SVG n'a pas de taille et se
  dessine net à n'importe laquelle. *Copier l'image*, ou <kbd>Ctrl</kbd>+<kbd>Maj</kbd>+<kbd>C</kbd> de n'importe où
  sur la page Échiquier (et *Copier le diagramme* dans la palette de commandes), met le PNG dans le presse-papiers,
  pour un message ou un document.
- **GIF ou vidéo**. Le GIF, court, pour un message ou un forum : la partie aux couleurs de l'application, d'un coup à un
  autre (*Seulement de … à …* pour un passage), une image par coup à la vitesse choisie, la dernière tenue plus
  longtemps ; les noms des joueurs et le résultat dans un bandeau, le coup sous l'échiquier, le dernier coup marqué et
  les flèches de la partie, selon ce qui est coché. Il est fait en arrière-plan, avec sa progression et *Annuler*, et
  son poids est estimé avant : au-delà de 2 Mo, la feuille dit qu'il est lourd pour un message ou un forum, et propose
  un passage ou une taille plus petite. La vidéo, un MP4 : voir [Une partie en vidéo](#une-partie-en-vidéo).
- **Fiche d'exercices** : des positions à résoudre, sur papier (voir [Fiches d'exercices et feuilles de
  partie](#fiches-dexercices-et-feuilles-de-partie)).
- **Texte et Word** : la partie pour un document à vous (voir [Mise en page, Word et codes
  QR](#mise-en-page-word-et-qr-codes)).
- **Impression · PDF** : un PDF fait par RookStudio, le même sur tous les systèmes, son aperçu étant la page exacte.
  *Ouvrir pour imprimer* (Entrée, <kbd>Ctrl</kbd>+<kbd>P</kbd>) le donne au lecteur du système, qui imprime ;
  *Enregistrer le PDF…* le garde là où vous le choisissez. Le papier est A4 ou Letter, selon la langue et le pays du
  système, ou comme choisi. Une partie s'imprime sur une ou deux colonnes, ses en-têtes en haut de la page, avec des
  diagrammes à ses moments clés (les erreurs du bilan, sinon les coups marqués !!, ??, ? et !), à chaque commentaire
  avec des flèches ou des cases (ou `[#]`, ou un diagramme marqué avec Ctrl+D), tous les 10 coups, ou aucun ; les
  commentaires de l'assistant et les évaluations à côté des coups quand c'est coché ; les images des commentaires sous
  eux ; un commentaire écrit en plusieurs langues dans la langue de l'interface ou dans toutes (*Commentaires en*). Son
  texte peut être sélectionné et copié : ses polices sont incorporées, Inter ou Source Serif, et la police chinoise du
  système quand la page a des caractères chinois. Quand le système n'a pas de lecteur de fichiers PDF, le PDF est
  enregistré et son dossier s'ouvre.
- **PGN**, depuis la page Bases : la partie choisie ou les parties du filtre. *Écrire les noms dans les parties*
  (désactivé au départ, les parties telles qu'elles ont été lues) écrit White et Black comme les a la table des noms de
  la base (voir [Noms des joueurs](#noms-des-joueurs)), avec les identifiants FIDE et les titres des joueurs quand elle
  les connaît ; la base elle-même ne change pas. *Ce qu'il garde* laisse de côté les commentaires, les variantes, les
  symboles, les flèches et les cases, les évaluations et les temps de pendule ou les questions d'entraînement (voir
  [Nettoyer une partie](#nettoyer-une-partie)). Les parties du filtre d'une base qui a une introduction commencent par
  celle-ci, le commentaire d'une partie sans coups, tant que *Son introduction en premier, comme une partie sans coups*
  est coché (voir [Les textes d'une base](#les-textes-dune-base)).

Ce qu'un export montre nomme les joueurs comme le fait la table des noms, comme les montre la liste des parties. Les
pages HTML et les PDF se terminent par la mention des pièces dessinées (*Cburnett*, licence BSD 3-clause ; *Chessnut*,
Apache 2.0 ; *Celtic* et *Fantasy*, MIT ; *Merida*, GPL 2 ou ultérieure) ; le PNG d'un diagramme la porte dans son
texte, son SVG dans un commentaire.

*Imprimer…* est aussi là où il y a quelque chose à lire sur papier : un répertoire sur la page Ouvertures (chaque ligne
sous celle qu'elle quitte, un diagramme à chaque embranchement, vos notes, et sa couverture et ses lacunes en annexe,
quand elles sont mesurées ; un répertoire vide n'a rien à imprimer, ses coups à marquer d'abord d'une étoile dans
l'onglet Arbre), le dossier d'un joueur, un rapport d'ouverture et le tableau croisé d'un tournoi (sur des pages en
paysage, chaque joueur listé ; le classement, les matchs, les échiquiers et les joueurs d'une compétition par équipes,
les rondes d'une élimination directe match par match). Le dossier, le rapport et le tableau croisé ont aussi *Page
HTML* : le même contenu en page à part, leurs lignes rejouables sur un échiquier à côté du texte. Les textes d'une base
deviennent un PDF ou une page depuis leur carte ou depuis un texte lu (*Exporter…*, *Imprimer…*) : les textes d'abord,
puis les parties vers lesquelles ils renvoient, chaque lien suivi du numéro de sa partie dans le document (voir [Les
textes d'une base](#les-textes-dune-base)). L'Échiquier de l'espace Moteurs garde ses propres exports (*Copier le
PGN*, *Enregistrer la partie en PGN…*).

### Fiches d'exercices et feuilles de partie
<!-- en: worksheets-and-score-sheets be47e50b -->

Une **fiche d'exercices** imprime quatre, six, neuf ou douze positions par page, avec un titre, une ligne pour le nom
et la date, et deux lignes pour répondre. *Fiche d'exercices…* se trouve sur une collection d'exercices et sur *Mes
erreurs* (voir [Collections d'exercices](#collections-dexercices) et [Vos erreurs en
exercices](#vos-erreurs-en-exercices)), et *Fiche d'exercices*, parmi les formats de la feuille Export, prend les
diagrammes marqués d'une partie ou les parties du filtre. *Choisir…* garde ou écarte chaque position (un clic, ou
Espace). Elles viennent telles quelles, les plus faciles d'abord, ou mélangées : *Mélanger de nouveau* donne une autre
feuille des mêmes positions, pour un second groupe.

Les solutions sont sur une page à part à la fin, à garder ou à donner plus tard ; ou en QR code à côté de chaque
position, qui contient la solution elle-même (un téléphone l'affiche sans Internet) ; ou pas données. Les positions sans
solution sont comptées, avec *Les écarter*.

*Diagramme, PNG ou SVG* enregistre aussi plusieurs diagrammes d'un coup : les diagrammes marqués d'une partie, un tous
les quelques coups, ou les parties du filtre à la position trouvée. Un nouveau dossier reçoit les images, numérotées
dans l'ordre, et rien n'est écrasé ; ou bien *Un seul PDF, six par page…*.

**Feuilles de partie** : *Feuilles de partie…* au-dessus du tableau croisé d'un tournoi les imprime avec les noms d'une
ronde, ou remplies avec les coups joués ; Ctrl+K *Feuilles de partie vierges…* en imprime de vides. Deux sur une page
A4, à couper, ou une seule ; 40, 60 coups ou plus par feuille, une colonne pour le temps si vous le voulez. Une partie
plus longue que sa feuille continue sur une seconde.

### Mise en page, Word et QR codes
<!-- en: page-layout-word-and-qr-codes f01a17f4 -->

*Mise en page*, parmi les réglages d'un PDF, propose *Normale*, *Compacte* et *Grands caractères*. *Changer…* règle le
papier, la police (Inter, ou Source Serif, à empattements), la taille du texte, les marges, 10 mm de plus au bord
intérieur pour relier, un en-tête à vous sur chaque page et les numéros de page ; *Garder cette mise en page sous un
nom…* ajoute la vôtre aux autres (un clic droit la retire). Chaque type de document, une partie, un répertoire, une
fiche d'exercices, garde la sienne.

Un répertoire s'imprime en variantes ou **en tableau** : une ligne par variante, une colonne par coup, un coup déjà
donné plus haut n'étant pas répété ; un tableau par branche, ou un seul, avec vos notes dans la dernière colonne si vous
le voulez.

**Texte et Word** donne une partie à un document à vous :

- *Enregistrer le document Word…* écrit un `.docx`, que LibreOffice, Pages et Google Docs ouvrent aussi : les en-têtes,
  les coups, les commentaires, et des diagrammes aux moments clés. Ses styles ont un nom : changez *Échecs coups* dans
  le document et toute la partie suit. Enregistré en `.txt`, il n'a que le texte ;
- *Copier avec la mise en forme* met la même chose dans le presse-papiers, à coller dans un document déjà ouvert (sous
  Windows et Linux) ;
- *Copier le texte* : le texte seul, pour un message.

Les pièces s'écrivent avec vos lettres, les lettres anglaises, ou en figurines.

**Un QR code**, à côté d'un diagramme (*de la position* ou *de la partie*), ou imprimé avec une partie : un téléphone
l'ouvre sur l'échiquier de lichess.org. Le créer n'envoie rien : les coups sont dans l'adresse, sans les noms ni les
commentaires, et Lichess les voit quand quelqu'un scanne le code. Une longue partie donne un code fin : imprimez-le sur
5 cm de large au moins, ou prenez celui de la position. Une partie qui ne commence pas à la position habituelle n'a que
celui de la position.

### Une partie en vidéo
<!-- en: a-game-as-a-video 856cb9c6 -->

*Vidéo, MP4*, dans le format *GIF ou vidéo*, filme l'échiquier avec les joueurs, le coup, son commentaire et les coups
d'avant. L'image est large, carrée, ou en hauteur pour un téléphone, de 720p à 2160p. Le curseur sous l'aperçu parcourt
les coups.

Un coup reste le temps réglé, plus longtemps quand il a un commentaire, le temps de le lire ; ou la partie garde son
propre rythme, d'après ses pendules, en cinq minutes au plus. Les commentaires, les flèches, le dernier coup, la barre
d'évaluation et un titre se cochent. La vidéo est muette, sauf si vous demandez les sons des coups, ou les coups
annoncés à voix haute quand la voix de votre langue est là.

L'échiquier peut être celui en 3D, vu comme la page Échiquier le montre : immobile, ou avec la caméra qui tourne
lentement autour de lui. Dans ce second cas, chaque image est redessinée par la carte graphique, et cela prend de
nombreuses minutes.

La vidéo est fabriquée sur votre ordinateur, en arrière-plan : vous pouvez fermer la feuille, et elle attend tant qu'un
tournoi se joue ici. Annulée, elle ne laisse aucun fichier.

## Bases
<!-- en: databases e5980ed0 -->

La page **Bases** contient vos bases de parties : leur liste à gauche, les parties de celle choisie à droite. Une base
est un dossier à part (`Name.fcgdb`), lu vite même avec des millions de parties.

### Importer des parties
<!-- en: importing-games 585f61e7 -->

*Nouvelle base* en crée une, nommée sur place ; *Ajouter une base…* liste un dossier de base créé ailleurs, ses
fichiers laissés où ils sont. *Importer dans cette base…* prend un fichier PGN, ou un fichier `.zst`, `.gz` ou `.zip`
qui en contient un ; un fichier déposé sur la page va dans la base choisie, ou dans une nouvelle base qui porte son
nom, et *Coller des parties* importe le texte PGN du presse-papiers. L'import tourne en arrière-plan avec une faible
priorité (un tournoi à côté ne perd pas de temps), avec sa progression, sa vitesse et *Annuler*. Les parties
enregistrées restent s'il s'arrête (toutes les 262 144 parties, et à la fin), et importer de nouveau le fichier
n'ajoute que celles qui manquent ; les parties déjà dans la base sont écartées.

À la fin, un bandeau sur la base dit ce qui est arrivé : les parties ajoutées, celles déjà présentes, et celles
endommagées parmi les parties ajoutées (un coup illisible ou illégal, un texte coupé, une position de départ qui n'en
est pas une), chacune gardée jusqu'à ce coup avec son texte tel quel ; *Les voir dans la liste*, ou un clic sur l'une
d'elles, montre le fichier à sa ligne. Les parties déjà là, venues d'une autre source, la même partie avec ses en-têtes
écrits autrement, sont signalées avec *Les fusionner* et *Les voir d'abord* (voir [Parties en
double](#parties-en-double)). Un disque plein, un arrêt demandé ou une autre erreur dit ce qui est gardé et ce
qu'il faut, avec *Reprendre l'import* et *Ouvrir le dossier de la base* ; un fichier dont la lecture ne peut pas
continuer dit pourquoi, les parties lues avant étant gardées. Puis l'arbre d'ouvertures de la base se construit, en
arrière-plan. Un fichier PGN qui commence par une introduction, le commentaire d'une partie sans coups, la propose comme
celle de la base (voir [Les textes d'une base](#les-textes-dune-base)), et les thèmes des nouvelles parties sont
trouvés quand ceux de la base l'ont été (voir [Les thèmes des parties](#les-thèmes-des-parties)).

Un fichier dont les octets ne sont pas du texte (un programme, une image, une archive que l'import ne connaît pas) est
refusé avant d'être lu comme un PGN : rien n'est importé, et une nouvelle base créée pour lui n'est pas gardée.

Les parties des variantes de Lichess (leur balise `Variant`) sont importées selon leurs règles et gardent leur
variante : voir [Les variantes des échecs](#les-variantes-des-échecs).

Un fichier EPD ou FEN (`.epd`, `.fen`) est accepté aussi, importé ou déposé : chaque position devient une partie qui
part d'elle, ses opérations gardées : `id` comme événement de la partie, les commentaires `c0` à `c9` et les autres
opérations (`bm`, `am`…) dans son premier commentaire. Les lignes qui ne sont pas des positions sont signalées dans le
rapport.

Une base dans laquelle un autre programme écrit (un autre RookStudio qui y importe, par exemple) s'ouvre en lecture
seule : la liste, l'arbre et les recherches fonctionnent ; l'import et l'enregistrement de parties attendent que ce
programme ait fini. *Retirer de la liste* laisse les fichiers d'une base où ils sont.

### Les bases elles-mêmes
<!-- en: the-databases-themselves eb5ce57a -->

La liste des bases est regroupée par genre : *Brouillon*, *Mes parties*, *Parties*, *Ouvertures*, *Entraînement*, puis
les tournois et les fichiers PGN *Lus sans copie*. Une base glissée sur un autre groupe change de genre ; *Genre*, sous
son nom, fait de même. La **base brouillon** de la session est toujours en haut : les parties y vont depuis la liste
(C, puis *Brouillon*), depuis l'Échiquier (Ctrl+K, *Mettre cette partie dans la base brouillon*) ou depuis une
recherche, le temps de les trier avant qu'elles rejoignent leur base ; elle est gardée jusqu'à ce que vous la vidiez.

F2, ou *Renommer* à côté de son nom, renomme sur place la base choisie : Entrée renomme aussi son dossier, quand rien
d'autre ne l'utilise (un import, l'arbre d'ouvertures en construction), Échap garde le nom. *La décrire* ajoute une
ligne qui dit ce qu'elle contient, affichée sous son nom. Sa carte liste aussi ses textes, une introduction et des
articles gardés avec ses parties (voir [Les textes d'une base](#les-textes-dune-base)).

*Chercher des bases…* lit votre dossier personnel et ses sous-dossiers en arrière-plan (les dossiers cachés et le
profil du programme exclus), ou un autre dossier avec *Un autre dossier…* ; les bases trouvées s'affichent, celles déjà
listées grisées, et *Ajouter les … bases choisies* liste celles qui sont cochées, lues là où elles sont. *Ajouter une
base…* liste un dossier de base (`.fcgdb`) créé ailleurs, ou restaure une sauvegarde (`.zip`, voir [Sauvegardes et
versions](#sauvegardes-et-versions)).

*Supprimer…* (ou Suppr) montre sur place ce qui part : ses parties et sa place sur le disque vont dans la corbeille du
système, d'où vous pouvez la récupérer (puis *Ajouter une base…*), et elle quitte la liste avec ses versions ; les
parties copiées dans d'autres bases y restent. Entrée la met à la corbeille, Échap la garde. Quand la corbeille refuse
(un lecteur réseau, une clé USB), on vous dit pourquoi, la base revient dans la liste, et seul *Supprimer
définitivement* efface ses fichiers, qui ne peuvent plus être récupérés.

### Sauvegardes et versions
<!-- en: backups-and-versions 304331ea -->

Une **version** est la base telle qu'elle était, gardée dans votre profil avant chaque grand changement : un import, un
compactage, des en-têtes modifiés sur plus de 1 000 parties. Les trois dernières sont gardées, listées sous la base
choisie avec ce qu'elles précédaient et leurs parties ; *Restaurer comme nouvelle base* en liste une à côté, sans
jamais toucher à la base elle-même. Une version ne prend pas de place : ses fichiers sont ceux de la base, liés,
puisqu'une base ne réécrit jamais un fichier. Une base sur un autre disque que celui de votre profil n'en a pas (ce
serait une copie entière), et la page le dit. *Aussi une version chaque jour où la base change* en garde aussi une par
jour, pour les sept derniers jours.

*Sauvegarder…* écrit la base dans un seul fichier `.zip`, en arrière-plan avec sa progression et *Annuler*, sans
l'arbre d'ouvertures (il est reconstruit). Le fichier se rouvre avec *Ajouter une base…*, ou en le déposant sur la page
Bases : il est restauré comme nouvelle base, son contenu vérifié, l'original jamais touché. Ctrl+K a *Renommer la
base*, *Supprimer la base…*, *Sauvegarder la base…*, *Restaurer une sauvegarde…* et *Chercher des bases…*.

### Les textes d'une base
<!-- en: a-databases-texts 6f42795c -->

Une base garde des textes à côté de ses parties : une introduction, des panoramas d'une ouverture, des leçons, chacun
renvoyant vers ses parties et ses positions. Ce sont des fichiers du dossier de la base (`texts/`, un fichier Markdown
par texte, ses images à côté), si bien qu'ils vont partout où va la base : une copie de son dossier, un renommage, une
sauvegarde et sa restauration, une version (voir [Sauvegardes et versions](#sauvegardes-et-versions)).

Sur la page Bases, la carte de la base choisie les liste sous *Ses textes · 3* : ↓ en choisit un (↑ ↓ les parcourent),
Entrée ou un double clic le lit, **E** le modifie, **Alt+↑** et **Alt+↓** le déplacent dans la liste, Échap n'en
choisit aucun (Entrée rouvre alors la liste des parties). **Ctrl+N** (ou *Nouveau texte… · Ctrl+N*, ou Ctrl+K *Nouveau
texte dans cette base*) en écrit un nouveau (voir [Écrire un texte](#écrire-un-texte)) ; sur les autres pages, Ctrl+N
reste une nouvelle partie. *Chercher des mots dans ses textes* liste les textes qui les contiennent. *Exporter…* en fait
un PDF ou une page HTML : les textes d'abord, puis les parties vers lesquelles ils renvoient, chaque lien suivi du
numéro de sa partie dans le document (*partie 3*, ou *partie retirée*), voir [Exporter et
imprimer](#exporter-et-imprimer). Un texte supprimé est remis par *Le remettre · Ctrl+Z* sur la carte.

**Lire** un texte l'affiche à la place de la page ; Échap, ou *Retour*, revient en arrière. Ses intertitres,
paragraphes, gras et italiques, listes, tableaux et images sont mis en page, ses diagrammes dessinés en échiquiers, et
ses liens mènent plus loin :

- un clic sur un diagramme ouvre sa position sur la page Échiquier, l'onglet Arbre sur cette base ;
- un clic sur une partie l'ouvre sur la page Échiquier à son coup, *Revenir au texte* y ramenant ; une partie que la
  base n'a plus (supprimée, ou ses en-têtes changés depuis) reste grise, *partie retirée* ;
- un clic sur une position l'ouvre sur la page Échiquier.

Ctrl+F cherche des mots dans le texte (Entrée la suivante, Maj+Entrée la précédente, Échap ferme la recherche).
*Modifier · E*, *Exporter…* et *Imprimer…* sont sur la ligne de son titre.

**L'introduction**, un seul texte de la base au plus, s'affiche repliée au-dessus de sa liste des parties quand la
liste s'ouvre : son titre et ses trois premières lignes, *Lire la suite* la dépliant, *Replier* la repliant. *Ne plus
l'afficher* cesse de l'afficher là, pour cette base : un choix de votre profil, la base elle-même restant telle quelle ;
le texte reste parmi les autres, *Afficher de nouveau l'introduction au-dessus de la liste* sur la carte la ramène, et
Ctrl+K *Lire l'introduction* la lit.

**Dans un fichier PGN**, une introduction est le commentaire d'une première partie sans coups, que d'autres programmes
montrent tel quel. Un export PGN des parties du filtre commence par elle quand *Son introduction en premier, comme une
partie sans coups* est coché. Un fichier PGN importé qui commence ainsi (un long commentaire, ou un commentaire avec un
intertitre ou un diagramme) la propose sur la carte de l'import, jamais gardée sans votre clic : *La garder comme
introduction de la base* (*En faire l'introduction de la base* quand elle en a une, qui reste alors parmi les textes),
la partie sans coups qui la contenait étant marquée supprimée ; *La laisser comme partie* la garde telle qu'elle est
venue. Les textes d'une base ChessBase sont comptés à son import et laissés de côté (voir [Bases
ChessBase](#bases-chessbase)).

Une base dans laquelle un autre programme écrit a ses textes en lecture seule jusqu'à ce que ce programme la libère ;
un tournoi ou un fichier PGN lu sans copie n'en garde aucun (importez-le d'abord).

### Écrire un texte
<!-- en: writing-a-text 724ff765 -->

Un texte s'écrit à la place de la page : *Nouveau texte… · Ctrl+N* sur la carte de la base, **E** sur un texte choisi
là, ou *Modifier · E* pendant sa lecture. En haut, son titre (*Introduction* pour le premier texte d'une base),
*L'introduction de la base* (coché, il devient celui affiché au-dessus de la liste, à la place du précédent),
*Enregistrer · Ctrl+S* et *Supprimer…*. La source est à gauche, telle que vous la tapez, et son aperçu à droite, tel
qu'il se lira.

Les boutons au-dessus de la source écrivent au curseur :

- *Intertitre* : `## ` au début de la ligne ;
- *Diagramme de la position de l'Échiquier · Ctrl+D* : la position de la page Échiquier maintenant, dessinée en
  échiquier là où elle se trouve (grisé pour une partie d'une variante) ;
- *Lien vers la partie choisie · Ctrl+L* : la partie choisie dans la liste de cette base, sinon la partie de
  l'Échiquier quand elle vient de cette base, au coup affiché ; la ligne sous les boutons la nomme (*La partie choisie :
  …*) ;
- *Lien vers la position de l'Échiquier* : des mots qui ouvrent la position de l'Échiquier, *cette position*, que vous
  remplacez dans la source par les vôtres.

Le texte est du Markdown : `**bold**`, `*italic*`, `- ` au début d'une ligne pour une liste, `## ` pour un intertitre,
`![A caption](picture.png)` pour une image placée dans le dossier `texts` de la base. Les boutons écrivent trois
marques propres à RookStudio, que d'autres programmes montrent telles qu'elles sont écrites :

```
[diagram 8/8/4k3/8/2K5/8/3P4/8 w - - 0 1]
[%rs game "the game of round 5" "Club 2026" 41 "Duval, Anne" "Lindqvist, Erik" "2026.03.14" "5" 23]
[%rs position "this position" "8/8/4k3/8/2K5/8/3P4/8 w - - 0 1"]
```

un diagramme sur une ligne à lui, une partie (ses mots, sa base, son numéro, ses joueurs, sa date et sa ronde, le
demi-coup où elle s'ouvre ; une partie dont le numéro a changé est retrouvée par ses en-têtes), et une position.
Ctrl+Z annule, y compris ce que les boutons ont écrit.

Ctrl+S enregistre (*Enregistré.*). Échap, ou *Retour*, quitte ; avec des modifications non enregistrées, il demande
d'abord sur place : *Enregistrer et quitter · Entrée*, *Quitter sans enregistrer*, ou *Continuer d'écrire · Échap*.
*Supprimer…* demande aussi (*Supprimer « Plans de la Najdorf » ?*) : *Supprimer · Entrée* retire son fichier du dossier
de la base, *Le garder · Échap* le garde ; sur la carte de la base, Ctrl+Z le remet.

### Les fichiers du gestionnaire de fichiers
<!-- en: files-from-the-file-manager b12bbff1 -->

Un double clic sur un fichier `.pgn`, `.fen` ou `.epd` peut ouvrir RookStudio : une partie sur l'Échiquier, plusieurs
sur la page Bases, lues sans copie (*Importer dans une nouvelle base* les copie en un geste) ; plusieurs positions sont
importées dans une nouvelle base qui porte le nom du fichier. Les types se choisissent au premier démarrage (`.pgn`
coché), puis dans les *Réglages*, *Fichiers*. Sous Windows, RookStudio s'inscrit dans
les paramètres de votre compte : il devient le programme des types qu'aucun autre programme n'a pris, et *Ouvrir avec*
le propose pour les autres. Sous Linux, il est déclaré à votre bureau (un fichier desktop dans vos applications, les
types FEN et EPD), et le gestionnaire de fichiers le propose : c'est vous qui le choisissez. Sous macOS, l'application
déclare elle-même les types. Un fichier donné sur la ligne de commande (`rookstudio game.pgn`) s'ouvre de la même
façon.

### La liste des parties
<!-- en: the-game-list 4351c6a6 -->

La liste donne pour chaque partie son numéro, ses joueurs, leur Elo, son résultat, son événement, sa date, son code ECO
et sa longueur ; un clic sur un titre de colonne la trie. Les graphies d'un joueur réunies dans la table des noms de la
base (voir [Noms des joueurs](#noms-des-joueurs)) s'affichent sous le nom du joueur, et sous la souris le nom dit
comment la partie l'écrit. Le filtre rapide au-dessus prend des mots libres : joueurs, événement, année, code ECO,
résultat (`carlsen 2024 B90`). ↑ ↓ parcourent la liste et la partie choisie s'affiche à côté, sur un petit échiquier
avec ses coups ; Entrée ou un double clic l'ouvre sur la page Échiquier. Des millions de parties défilent et se trient
aussitôt. **Parties**, **Tournois**, **Joueurs**, **Annotateurs**, **Sources**, **Équipes** et **Thèmes**, à côté du nom
de la base au-dessus de la liste (Alt+1 à Alt+7), passent de ses parties à ses noms et aux thèmes de ses parties (voir
[Joueurs, annotateurs, sources et équipes](#joueurs-annotateurs-sources-et-équipes), [Tournois et tableaux
croisés](#tournois-et-tableaux-croisés) et [Les thèmes des parties](#les-thèmes-des-parties)). L'introduction d'une base
s'affiche repliée au-dessus de sa liste (voir [Les textes d'une base](#les-textes-dune-base)). *Exporter…*, après le
nombre de parties, fait de la partie choisie ou des parties du filtre une page à rejouer, un GIF animé, un PDF ou un
fichier PGN, les noms des joueurs de la table des noms écrits dedans si on le demande (voir [Exporter et
imprimer](#exporter-et-imprimer)). *Tirer des exercices…*, dans la barre de la liste, fait trouver au moteur, en
arrière-plan, les positions de ces parties où un seul coup gagne ou sauve la partie, une collection à résoudre (voir
[Des exercices tirés d'une base](#des-exercices-tirés-dune-base)).

### Choisir des parties
<!-- en: choosing-games a168e0d6 -->

Ctrl+clic ajoute une partie à celles choisies ou l'en retire, Maj+clic choisit toutes les parties depuis la dernière
cliquée, Espace la partie sous le curseur, Ctrl+A toutes les parties du filtre ; une barre au-dessus de la liste dit
combien sont choisies. Ce qui suit agit sur les parties choisies, sinon sur la partie sous le curseur. **C** les copie
dans une autre base (ou *Brouillon*), **D** les déplace, en arrière-plan avec leur progression. **Suppr** les
supprime : une partie supprimée reste dans la base, grisée sous la pastille *Supprimées* de la barre (qui les affiche ou
les masque), et Entrée sur elle la rétablit ; *Compacter la base* retire définitivement les parties supprimées (voir
[Maintenance](#maintenance)). **K** les marque, **E** modifie leurs en-têtes, **N** les nettoie (voir [Nettoyer une
partie](#nettoyer-une-partie)), **Ctrl+T** les classe dans un de vos thèmes (voir [Vos propres
thèmes](#vos-propres-thèmes)). Ctrl+Z annule la dernière de ces modifications, et les parties copiées sont retirées de
leur nouvelle base.

### Les colonnes de la liste
<!-- en: columns-of-the-list 1411b757 -->

*Colonnes…*, au-dessus de la liste, affiche ou masque les colonnes qui ne sont pas là par défaut : lieu, ronde,
annotateur, ouverture, cadence, notes, Elo moyen, la variante (voir [Les variantes des
échecs](#les-variantes-des-échecs)), les trois premiers thèmes de la partie (voir [Les thèmes des
parties](#les-thèmes-des-parties)). Chaque base garde ses propres colonnes, leur ordre et leurs largeurs, telles que
vous les laissez.

### Marques et positions critiques
<!-- en: marks-and-critical-positions 538f0092 -->

Les **marques** d'une partie disent ce qu'elle est pour vous : meilleure partie, partie décisive, partie modèle,
nouveauté, théorie des ouvertures, tactique, stratégie, finale, et un drapeau orange. K ouvre leur menu sur les parties
choisies, un chiffre de 1 à 9 posant ou retirant une marque ; la colonne *Marques* les montre en points, et l'aperçu
les nomme. Elles sont écrites dans le PGN de la partie comme une balise lisible (`[Marks "model novelty"]`), et les
médailles d'une base ChessBase importée y sont lues.

Une **position critique** se marque sur l'Échiquier : Alt+K sur la position (Ctrl+K, *Marquer cette position comme
critique*). Elle est gardée dans la partie comme ses flèches, et l'aperçu de la liste des parties donne les positions
critiques de la partie choisie.

### Joueurs, annotateurs, sources et équipes
<!-- en: players-annotators-sources-and-teams b0ec75c4 -->

L'onglet **Joueurs** liste les joueurs de la base avec leurs parties, leur score, leurs classements et leurs années ;
↑ ↓ en choisissent un, Entrée montre ses parties dans la liste, **D** ouvre son dossier, **F** sa fiche FIDE, **N**
réunit une autre graphie de son nom dans *Noms des joueurs* (voir [Noms des joueurs](#noms-des-joueurs)).
**Annotateurs**, **Sources** et **Équipes** listent ces noms avec leurs parties : Entrée montre les parties ; deux
graphies d'un même nom se choisissent avec Ctrl+clic ou Espace, puis **F** les fusionne, chaque partie de l'autre
graphie étant réécrite avec celle gardée (*Garder l'autre graphie* les inverse), Ctrl+Z l'annulant.

### Les thèmes des parties
<!-- en: themes-of-the-games 2a9eea9f -->

**Thèmes**, le septième onglet au-dessus de la liste d'une base (Alt+7, ou Ctrl+K *Thèmes de cette base*), trie ses
parties selon ce qui s'y passe : dix-huit thèmes que RookStudio trouve d'après les seuls coups, sans moteur, et un arbre
à vous (voir [Vos propres thèmes](#vos-propres-thèmes)).

La première fois que l'onglet montre une base, ses parties sont examinées en arrière-plan, sur les cœurs que la machine
laisse libres, avec leur progression, *Pause* et *Annuler* ; les thèmes trouvés s'affichent à mesure. Un cœur examine
environ 165 000 parties par seconde : une base de cinq millions de parties prend environ une demi-minute. Ce qui est
trouvé est gardé à côté de la base, comme sa table des noms, et suit ses copies, ses sauvegardes et ses versions ; rien
n'est écrit dans les parties. Les parties qu'un import ajoute à une base dont les thèmes ont été trouvés sont examinées
une fois l'import fini ; celles remplacées ou rétablies, la prochaine fois que l'onglet montre la base ; et quand une
nouvelle version de RookStudio change les règles, chaque partie est examinée de nouveau. Une passe annulée garde ce
qu'elle a trouvé (*12 000 de ses 48 000 parties examinées*, *Examiner les autres*). Une base dans laquelle un autre
programme écrit a ses thèmes trouvés pour la session seulement.

À gauche, les thèmes par groupe, chacun avec ses parties, puis *Vos thèmes* ; ↑ ↓ en choisissent un, et la règle d'un
thème s'affiche au curseur. Au milieu, le thème choisi : ses parties et leur part de la base, puis le score du camp qui
l'avait face au score des Blancs dans la base (*Le camp qui l'avait : +512 =401 −397, 54.4 % (la base : 52.8 % pour les
Blancs). Avec les Blancs 56.1 %, avec les Noirs 51.9 %.*), ou, pour un thème de tout l'échiquier (roques opposés, un
centre ouvert, une finale…), le score des Blancs dans ses parties. Puis :

- *Ouvrir ces parties · Entrée* : la liste avec ces seules parties ;
- *Rechercher avec ce thème · Ctrl+F* : le panneau de recherche avec son critère *Thème* réglé sur lui, pour ajouter
  d'autres critères ;
- *Arbre de ces parties* : l'onglet Arbre de l'Échiquier sur ces parties, leurs coups depuis sa position par année et
  par classement (voir [L'arbre d'un filtre, par année et par Elo](#larbre-dun-filtre-par-année-et-par-elo)).

| Groupe | Thème | Trouvé quand |
|---|---|---|
| L'attaque | Attaque contre le roi | Trois pièces d'un camp ou plus, dont sa dame, attaquent les cases autour de l'autre roi (celle où il se trouve et celles d'à côté) trois coups de suite, entre les coups 9 et 40 |
| | Roques opposés | Les Blancs ont roqué d'un côté et les Noirs de l'autre, les dames encore sur l'échiquier |
| Matériel donné | Sacrifice gagnant | Une prise ou un échec d'un camp en retard d'un pion au plus, après quoi il reste en retard de deux pions ou plus pendant les deux réponses suivantes de l'adversaire (une pièce mineure compte 3, une tour 5, une dame 9), suivi d'un échec de sa part dans les deux coups, dans une partie qu'il a gagnée dans les vingt coups |
| | Gambit | Dans ses dix premiers coups, un camp a poussé un pion pris aussitôt, et avait encore un pion ou plus de retard cinq coups plus tard |
| Les pions | Pion dame isolé | Un pion en d4 (d5 pour les Noirs) sans pion c ni pion e de son camp, l'autre camp n'ayant pas de pion d mais un pion c ou e, gardé huit coups de suite entre les coups 12 et 30 |
| | Carlsbad | d4 contre d5, le camp sans son pion c (son pion e sur sa case de départ ou avancé d'une case) contre le camp sans son pion e (son pion c sur sa case de départ ou avancé d'une case), cinq coups de suite |
| | Étau de Maroczy | Des pions en c4 et e4 sans pion d, contre un pion d en d6 ou d7, aucun pion c et aucun pion e au-delà de e5, cinq coups de suite |
| | Hérisson | Des pions en a6, b6, d6 et e6 (a3, b3, d3 et e3 pour les Blancs) sans pion c, contre des pions en c4 et e4 et aucun pion d, cinq coups de suite |
| | Attaque de minorité | Après une structure Carlsbad, son camp sans pion c amène son pion b en b5 (b4 pour les Noirs) tant que d4 fait encore face à d5 et que le pion c de l'autre camp est sur sa case de départ ou avancé d'une case |
| Les pièces | Paire de fous | Un camp garde ses deux fous contre un adversaire qui ne les a plus tous les deux, dix coups de suite à partir du coup 11 |
| | Fous de couleurs opposées | Chaque camp a un fou, sur des cases de couleurs opposées, cinq coups de suite |
| | Fianchetto | Un fou sur la deuxième case de son cavalier (g2, b2, g7 ou b7) derrière le pion du cavalier avancé d'une case, cinq coups de suite |
| Le centre | Centre ouvert | Aucun pion sur les colonnes d et e, huit coups de suite entre les coups 9 et 40 |
| | Centre fermé | Les pions d et e des Blancs bloqués chacun par un pion noir juste devant lui, huit coups de suite entre les coups 9 et 40 |
| Sans les dames | Milieu de partie sans dames | Aucune dame sur l'échiquier dès avant le coup 26, chaque camp gardant deux tours et une pièce mineure ou autant (13 en pièces), le matériel égal à un pion près, cinq coups de suite |
| Les finales | Finale de tours | Rois, tours et pions seuls, au moins une tour chacun, deux coups de suite ou à la fin de la partie |
| | Finale de pièces mineures | Rois, fous, cavaliers et pions seuls, au moins une pièce mineure chacun, deux coups de suite ou à la fin de la partie |
| | Finale de pions | Rois et pions seuls, deux coups de suite ou à la fin de la partie |

Les règles demandent qu'un thème dure, pour qu'une gaffe d'une partie rapide ne soit pas lue comme un plan : sur un mois
de parties de Lichess (CC0, surtout du blitz), l'attaque contre le roi a été trouvée dans environ 3 % d'entre elles, un
sacrifice gagnant dans 6 %, un fianchetto dans 30 %. L'attaque contre le roi, un sacrifice, un gambit, les formations
de pions, la paire de fous et un fianchetto appartiennent au camp qui les avait, et une partie peut les avoir pour les
deux camps ; les autres thèmes sont de tout l'échiquier.

Ailleurs : la colonne *Thèmes* de la liste (*Colonnes…*) donne les trois premiers thèmes de chaque partie, ceux trouvés
puis les vôtres, et l'aperçu de la partie choisie une ligne *Thèmes :*. L'onglet **En-têtes** de la recherche a un
critère *Thème* : *Peu importe*, un thème trouvé, ou l'un des vôtres ; pour un thème d'un camp, *peu importe l'issue*,
*le camp qui l'avait a gagné* ou *le camp qui l'avait a perdu*. Une recherche gardée le garde (voir
[Rechercher](#rechercher)). Le dossier d'un joueur donne ses scores par thème (voir [Le style d'un
joueur](#le-style-dun-joueur)).

### Vos propres thèmes
<!-- en: your-own-themes f107eada -->

Vos propres thèmes sont un arbre gardé dans la base, avec ses copies, ses sauvegardes et ses versions : un thème est un
dossier de parties, une partie peut être dans plusieurs, et un thème peut en contenir d'autres.

**Ctrl+T** classe des parties dans l'un d'eux : dans la liste des parties, les parties choisies, sinon celle sous le
curseur (Ctrl+K *Classer dans un thème… · Ctrl+T*) ; sur la page Échiquier, la partie affichée, quand elle vient d'une
de vos bases (*Classer cette partie dans un thème… · Ctrl+T*). Une boîte au milieu de la fenêtre demande lequel : tapez
quelques lettres de l'un des vôtres, ou le nom d'un nouveau (*Entrée : un nouveau thème « Plans de la Najdorf »*) ; ↑ ↓
choisissent, Entrée les y classe, Échap quitte. La page dit alors combien de parties sont allées où, et Ctrl+Z (ou
*Annuler · Ctrl+Z*) les en retire.

Dans l'onglet Thèmes, sous *Vos thèmes* :

- **N** (ou *+ Nouveau thème… (N)*) en crée un : son nom, puis Entrée ;
- **F2** (ou *Renommer · F2*) renomme le thème choisi ;
- glisser un thème sur un autre le met dedans, sur *Vos thèmes* le remet en haut ; *Un thème à l'intérieur* en crée un
  nouveau là ;
- **Suppr** (ou *Retirer · Suppr*) montre d'abord ce qui part (*Retirer « Plans de la Najdorf » et les 2 thèmes qu'il
  contient ?*) : Entrée le retire, Échap le garde ; ses parties restent dans la base, et Ctrl+Z remet le thème ;
- *Suivre une recherche gardée…* fait de ses parties celles que trouve une recherche gardée dans le panneau de recherche
  (voir [Rechercher](#rechercher)), retrouvées à chaque import, en plus de celles classées à la main ; *règle*
  s'affiche à côté de son nombre, et *Ne plus la suivre* y met fin. Les critères de la recherche sont copiés dans la
  base, pour que le thème aille partout avec elle.

Le nombre d'un thème est celui de ses propres parties, pas de celles des thèmes qu'il contient. *Ouvrir ces parties*,
*Rechercher avec ce thème* et *Arbre de ces parties* fonctionnent comme pour les thèmes trouvés, et le score du camp est
celui des Blancs dans ses parties. Vos thèmes ne sont pas des marques : les marques (meilleure partie, nouveauté…)
restent ce qu'elles sont, une colonne et un critère (voir [Marques et positions
critiques](#marques-et-positions-critiques)). Un tournoi ou un fichier PGN lu sans copie, et une base dans laquelle un
autre programme écrit, ne prennent aucun de vos thèmes : leurs thèmes restent tels quels.

### Les en-têtes de nombreuses parties
<!-- en: headers-of-many-games b4a371d6 -->

**E** ouvre les en-têtes des parties choisies (ou d'un tournoi, depuis l'onglet **Tournois**) : chaque champ est gardé
tel quel, remplacé par une valeur, ou effacé, et les classements peuvent être pris dans la table des joueurs (un
classement des douze mois autour de la partie) ou effacés. Avant que rien ne change, les 300 premières parties montrent
ce que chacune deviendrait ; *Appliquer* les écrit en arrière-plan, Ctrl+Z l'annulant. Plus de 1 000 parties : une
version de la base est gardée avant (voir [Sauvegardes et versions](#sauvegardes-et-versions)).

### Le rapport sur une base
<!-- en: the-report-on-a-database 5db2774c -->

*Rapport*, sous une base ou à côté du filtre rapide de la liste (*Rapport sur ce filtre*), affiche une page à la place
de la liste : ses parties par année, les résultats avec leurs parts, le classement moyen et son étendue, la longueur
moyenne, les ouvertures les plus jouées (leur code ECO avec leur nom), les joueurs et les événements qui ont le plus de
parties. Une ouverture cliquée filtre la liste par son code ECO ; un joueur ou un événement ouvre l'onglet **Joueurs**
ou **Tournois**. En dessous, *La qualité des coups* de ses dix joueurs les plus présents, d'après leurs parties
analysées, le reste analysé sur votre clic (voir [La qualité des coups](#la-qualité-des-coups) ; Ctrl+K *Analyser les
parties des joueurs de ce rapport*). *Exporter en PDF…* et *Page HTML…* en font un fichier (voir [Exporter et
imprimer](#exporter-et-imprimer)) ; Échap revient. Ctrl+K a *Rapport sur cette base* et, un filtre tapé, *Rapport sur ce
filtre*.

### Fiches FIDE
<!-- en: fide-cards cdb94a31 -->

La **fiche FIDE** d'un joueur (titre, fédération, année de naissance, identifiant FIDE, classements standard, rapide et
blitz) est demandée à Lichess, qui tient la liste de la FIDE, sans compte et seulement quand vous le demandez : *Fiche
FIDE de …*, dans le menu du clic droit sur un nom de la liste des parties ou dans l'aperçu de la partie. Une partie qui
donne l'identifiant FIDE du joueur (*WhiteFideId*, comme le font les diffusions de Lichess) envoie cet identifiant ;
sinon, le nom est envoyé, et quand plusieurs joueurs de la liste de la FIDE s'appellent ainsi, vous choisissez lequel
c'est. La fiche est gardée dans votre profil pour ce nom : elle s'affiche ensuite sous la souris sur le nom, et dans
l'aperçu. *Sur lichess.org* y ouvre la page du joueur, *Dossier de …* son dossier (voir [Le dossier d'un
joueur](#le-dossier-dun-joueur)). Un joueur rapproché de la liste de classement FIDE dans la table des noms de la base
montre à la place la fiche de la liste, sans demander à Lichess. La fiche propose aussi la photo du joueur et son
classement mois par mois, chacun demandé à Lichess quand vous le demandez (voir [La photo d'un joueur et son historique
FIDE](#la-photo-dun-joueur-et-son-historique-fide)).

### La photo d'un joueur et son historique FIDE
<!-- en: a-players-photo-and-fide-history cad50461 -->

Une fiche FIDE (le clic droit sur un nom, l'aperçu de la partie, **F** dans l'onglet Joueurs, Ctrl+K *La fiche FIDE de
…* dans un dossier, Entrée dans la liste de la FIDE) a deux choses de plus, chacune demandée à Lichess seulement quand
vous le demandez, sans compte, et jamais pendant une de vos parties sur Lichess (voir [Fair-play](#fair-play)).

**La photo** : à côté des lignes de la fiche, *Afficher la photo · Lichess, ~5 Ko*. Un clic demande à Lichess la photo
que nomme sa fiche FIDE : une requête, ou deux pour une fiche venue de la liste de la FIDE ou gardée par une version
antérieure (la fiche de Lichess d'abord, pour l'adresse de la photo, puis la photo). C'est une petite image WebP,
d'environ 5 Ko, gardée dans votre profil à côté des fiches avec son crédit dessous (*Photo : …*), et jamais envoyée
nulle part. *Pas de photo sur Lichess* quand il n'y en a pas. **Photos des joueurs**, sur la fiche elle-même : *sur
demande* (le clic ci-dessus), *toujours* (chaque fiche affichée demande d'elle-même sa photo à Lichess, une requête par
joueur, jamais pendant une partie sur Lichess) ou *jamais* (aucune photo affichée ni demandée ; celles gardées restent
dans votre profil).

**Son classement FIDE, mois par mois** : une courbe de son classement standard (dans la couleur d'accent), rapide et
blitz (plus clairs), les années dessous, les classements d'un mois sous la souris. *Demander à Lichess · Entrée*
demande une fois à Lichess les mois qu'il garde (une requête avec l'identifiant FIDE) ; jusque-là, la courbe a les mois
des listes FIDE de votre profil. Elle est gardée, et complétée par chaque liste FIDE que vous téléchargez ensuite, le
mois d'une liste ne remplaçant jamais celui que Lichess a donné (*De Lichess, demandé le … ; complété par les listes
FIDE que vous téléchargez*). Un mois du calendrier de la FIDE sans classement est un trou dans la courbe, pas une pente.
Quand Lichess ne répond pas, la fiche le dit avec *Réessayer* ; *Lichess demande d'attendre une minute* veut dire
exactement cela.

Ce qui quitte la machine : l'identifiant FIDE, ou l'adresse de la photo sur le serveur d'images de Lichess, quand vous
cliquez (ou, avec *toujours*, quand une fiche s'affiche) ; rien d'autre, et rien sur vous.

### Le dossier d'un joueur
<!-- en: a-players-dossier 479f9e23 -->

Le **dossier** d'un joueur rassemble ce que vos bases savent de lui. Il s'ouvre depuis son nom : *Dossier de …* dans
le menu du clic droit sur un nom de la liste des parties, dans l'aperçu d'une partie ou sur une fiche FIDE ; Ctrl+K,
*Dossier : Duval* ; *Préparer une partie contre* de la page Lichess (voir [Préparer une
partie](#préparer-une-partie)). Il s'affiche à la place de la page, Échap revenant en arrière. Il est refait à chaque
ouverture, d'après vos bases telles qu'elles sont, en arrière-plan à basse priorité avec sa progression et *Annuler*
(quelques secondes au plus, même pour un joueur de milliers de parties parmi des millions) ; rien n'en est gardé, sauf
l'échantillon auquel son style est comparé et les analyses de ses parties, qui resservent.

Ses parties sont trouvées par la table des noms de chaque base (voir [Noms des joueurs](#noms-des-joueurs)) : toutes les
graphies d'un joueur réunies, dans chacune de vos bases sauf celles des parties d'un compte Lichess ou chess.com
(*Lichess · nom*, *chess.com · nom* : ce sont les sources en ligne). Un joueur rapproché de la liste de classement FIDE
se distingue de ses homonymes par l'identifiant FIDE que donnent les parties, et les parties jouées avant qu'il ait pu
jouer sont écartées. Quand la liste de la FIDE a plusieurs joueurs de ce nom, le dossier demande lequel, celui dont le
classement correspond à ses parties proposé en premier : ↑ ↓ choisissent, Entrée garde le choix dans les tables des
noms, et le dossier ne prend alors que les parties de ce joueur (Ctrl+Z annule ; *Pas maintenant* montre toutes les
parties de ce nom).

En haut : le titre du joueur, sa fédération, son année de naissance et ses classements FIDE quand il est rapproché de la
liste, et ce dont il est fait : vos bases, avec leurs parties et leurs années, et Lichess et chess.com quand ils sont
cochés. *Ses parties dans la liste* les montre sur la page Bases ; *Imprimer…* fait du dossier un PDF de quelques pages,
*Page HTML* une page à part dont les lignes se rejouent sur un échiquier (voir [Exporter et
imprimer](#exporter-et-imprimer)). Puis ses onglets, Alt+1 à Alt+6 (Ctrl+Page suiv. et Ctrl+Page préc. passent de l'un à
l'autre) :

- **Vue d'ensemble** : ses premiers coups avec les Blancs et son score, ses réponses avec les Noirs aux premiers coups
  qu'il rencontre le plus, son classement au fil des années, ses résultats contre des joueurs plus forts et plus
  faibles, ses structures de pions, et vos parties contre lui (vos noms sont ceux de *Réglages › Vos noms*) ; puis ses
  dernières parties. Un clic en ouvre une sur la page Échiquier avec le dossier comme liste : Ctrl+← et Ctrl+→
  parcourent ses parties, et *Revenir au dossier* y ramène. En dessous, les lieux où il a joué, sur une carte (voir [Les
  lieux des parties](#les-lieux-des-parties)) ;
- **Ouvertures** : ses lignes avec les Blancs et avec les Noirs, par code ECO, chacune avec ses parties, ses gains,
  nulles et pertes, son score et la dernière année où il l'a jouée. Un clic ouvre la ligne sur la page Échiquier, son
  onglet Arbre sur ses seules parties, de son côté (*Duval, Anne avec les Blancs*). En dessous, les lacunes de vos
  répertoires contre lui : les lignes qu'il joue trois fois ou plus et que vos répertoires laissent sans réponse, les
  plus fréquentes d'abord ;
- **Classement et structures** : son classement année par année, la moyenne de l'Elo que donnent ses parties classiques
  chaque année (pas de courbe sous trois ans), son plus haut et ce que dit la liste de la FIDE ; ses structures de pions
  au 20e coup, telles que les nomment les faits de l'assistant (aucune sous cinq parties), un clic montrant ces parties
  dans la liste avec la recherche Structure partant de ses pions ; et quand vous avez fait le bilan de parties à lui
  (Alt+G), sa précision dans chaque phase et où tombent ses erreurs nettes ;
- **Son style** : ses chiffres face à la moyenne des parties des bases, en six cartes, puis son score selon la force de
  ses adversaires, ses adversaires et ses événements (voir [Le style d'un joueur](#le-style-dun-joueur)) ;
- **Ses coups** : sa précision, sa perte et son accord sur ses parties analysées, où tombent ses erreurs et ce qu'elles
  lui ont coûté, et *Joue comme* (voir [La qualité des coups](#la-qualité-des-coups) et [Joue comme](#joue-comme)) ;
- **En ligne**, avec Lichess, chess.com ou les deux cochés : ses lignes avec les Blancs et avec les Noirs dans ces
  parties, un clic en ouvrant une comme ci-dessus ; ce qu'il joue sur l'échiquier et sur chaque site côte à côte, avec
  son niveau là-bas ; vos parties contre lui en ligne ; et les lacunes de vos répertoires sur toutes ces parties.
  *Cadences* retire une cadence, ou la remet : chaque site les compte à sa façon (5 minutes et 5 secondes par coup font
  un blitz sur chess.com, une partie rapide sur Lichess). C'est le seul onglet d'un joueur sans partie dans vos bases.

Ce qui montre des parties du dossier dans la liste (*Ses parties dans la liste*, une structure, une ligne de son style,
un pays) met *Dossier* à la place de *Bases* au-dessus de la liste : ce bouton, ou Échap, revient au dossier.

*+ Lichess…* lui associe son compte Lichess, le lien gardé dans les tables des noms, et coche la source : ses parties de
la dernière année arrivent comme pour une partie préparée contre lui ; un clic sur la pastille de la source la retire,
ou la remet. *+ chess.com…* fait de même avec son compte chess.com et ses douze derniers mois. Un nom trouvé seulement
dans les parties d'un compte, un de vos adversaires sur chess.com par exemple, est pris pour un compte de ce site : le
dossier est fait des parties que vous avez, et *Ses derniers mois…* demande les autres au site. Sous vingt parties, le
dossier dit qu'il donne des indices plutôt que des tendances. Un joueur sans partie dans vos bases est signalé, avec
*Depuis une source…*, *+ Lichess…* et *+ chess.com…* pour en faire venir. Rien ne quitte la machine, sauf, une fois un
site coché par vous, ce qu'envoie la [préparation d'une partie](#préparer-une-partie). Hors ligne, les sources montrent
les parties que vous avez. Pendant que vous jouez contre lui sur Lichess, ou par correspondance sur chess.com, le
dossier ne montre rien de lui.

### Le style d'un joueur
<!-- en: a-players-style b6f18f34 -->

**Son style**, le quatrième onglet du dossier (Alt+4, ou Ctrl+K *Le style de Duval*), donne des statistiques des parties
d'un joueur, sans moteur, chacune à côté de la moyenne des parties des bases du dossier : en bleu ce qui s'en écarte
plus que le hasard ne l'expliquerait, en gris ce qui reste dedans. Il se fait en arrière-plan une fois le dossier fait,
avec sa progression et *Annuler*. Ses cartes :

- **Résultats et longueur** : ses parties décisives, ses nulles en moins de 25 coups, la longueur moyenne de ses
  parties, et ses victoires qui ont atteint une finale (six pièces ou moins en plus des rois et des pions, comme les
  bilans découpent une partie) ;
- **Le risque** : ses sacrifices pour 10 parties, tels que la colonne *Éclat* les trouve sans moteur (du matériel
  donné, deux pions ou plus de retard après la réponse et encore après la suivante, voir [Sacrifices et
  combinaisons](#sacrifices-et-combinaisons)) ; ses gambits avec les Blancs et les roques opposés, selon les règles de
  l'onglet Thèmes (voir [Les thèmes des parties](#les-thèmes-des-parties)) ; ses défaites en moins de 30 coups ;
- **Les échanges et le roi** : les deux dames hors de l'échiquier au coup 25, son premier roque petit ou grand, son roi
  au centre au coup 20 (pas roqué, sur la colonne d ou e) ;
- **Les finales** : combien de fois il en atteint une, son score dans celles-ci, et ses finales de tours, de pièces
  mineures et de pions ;
- **Son répertoire** : les ouvertures (codes ECO, tels que le dossier les nomme d'après leurs positions) qu'atteignent
  80 % de ses 100 dernières parties avec chaque couleur, face aux joueurs des mêmes bases avec autant de parties ; le
  coup où ses parties sortent des parties connues, en moyenne : le premier après lequel moins de cinq autres parties de
  sa base atteignent la position (son arbre d'ouvertures, ses propres autres parties comptées) ; les ouvertures nommées
  qu'il a jouées avec une couleur pour la première fois dans les douze derniers mois (pas comparées) ;
- **Par thème** : son score dans les parties d'un thème de l'onglet Thèmes (*Roques opposés*, ou *Pion dame isolé, à
  lui* quand il l'avait), les thèmes dont le score se détache de ses autres parties d'abord, puis les plus rencontrés,
  cinq au plus.

Sous elles, **Selon la force de l'adversaire** : son score contre des adversaires de 200 points ou plus en dessous de
lui, de 100 à 199 en dessous, à moins de 100, de 100 à 199 au-dessus, et de 200 ou plus au-dessus, face au score que la
table de la FIDE attend pour l'écart de classement de chaque partie (B.02 8.1.2, sans son plafond de 400 points), avec
un verdict contre des adversaires plus forts et contre des plus faibles : *au-dessus du score attendu*, *comme attendu*,
*en dessous du score attendu*, ou *trop peu de parties pour le dire*. Les tranches suivent les classements de chaque
partie plutôt que des classements fixes : elles se lisent de même pour un joueur de club et pour un grand maître, et ne
mélangent pas les années où un joueur était plus faible avec celles où il était plus fort. Puis **Ses adversaires et
ses événements** : ceux qu'il a le plus rencontrés, ses événements, les éditions d'un même événement ensemble (*Open
d'automne · 6 fois · 54 parties*).

Chaque ligne ouvre ses parties dans la liste de leur base (un menu demande laquelle quand elles sont dans plusieurs), et
Échap sur cette liste revient au dossier.

**La moyenne** est celle d'un échantillon des parties à la pendule des bases : 5 000 de chaque cadence au plus, sur 3
millions de parties examinées au plus, dans un ordre à elles, le même à chaque passe ; les propres parties du joueur,
les parties par correspondance, les parties depuis une position mise en place et les parties sans coups en sont
écartées. Elle est pondérée par les cadences et les couleurs des parties du joueur : une partie de blitz à lui est
comparée à des parties de blitz, ses chiffres avec les Blancs à ceux des Blancs. L'échantillon est fait une fois et
gardé pour les prochains dossiers des mêmes bases ; rien ne quitte la machine.

**Bleu ou gris** : un chiffre est en bleu quand son écart à la moyenne est plus grand que sa marge à 95 % : un test de
proportions pour une part, un intervalle t pour une moyenne, les deux comptant l'incertitude propre de l'échantillon ;
l'étendue du répertoire face à un intervalle de prédiction t de 10 à 60 joueurs des mêmes bases. Sous 30 parties à la
pendule, rien n'est comparé : ses chiffres s'affichent seuls. Sur beaucoup de parties, un petit écart passe en bleu : le
bleu dit qu'un écart n'est pas le hasard, pas qu'il est grand.

**Un score est comparé au sien** : les lignes qui sont un score (*Son score dans celles-ci*, *Par thème*) sont
comparées à son score dans ses autres parties aux mêmes cadences et couleurs (*69 %*, *autres parties 78 %*), pas à la
moyenne des bases, au-dessus de laquelle un joueur fort se trouve partout. Le test est un intervalle t de l'écart à
95 %, chaque groupe avec sa propre dispersion, une nulle comptant une demie, à partir de 30 parties dans chaque groupe ;
l'infobulle de la ligne le dit, avec la moyenne des bases pour information. Le score d'un sacrifice gagnant reste
comparé à celui des bases : sa règle le met à 100 %.

Pendant que vous jouez contre lui sur Lichess, l'onglet ne montre rien de lui, comme le reste du dossier (voir
[Fair-play](#fair-play)).

### La qualité des coups
<!-- en: the-quality-of-the-moves f82440ac -->

**Ses coups** résume les parties analysées de nombreux joueurs : leur précision, leur perte moyenne, la fréquence à
laquelle ils ont joué le coup de l'analyse, leurs gaffes. Il est à trois endroits de l'espace Échecs :

- le tableau croisé d'un tournoi : *Ses coups*, le sélecteur à côté de *Tableau croisé* (Alt+2) ; le cinquième onglet
  d'une compétition par équipes (Alt+5), le troisième d'une élimination directe (Alt+3) ;
- le rapport sur une base ou un filtre : sa section *La qualité des coups*, pour ses dix joueurs les plus présents (voir
  [Le rapport sur une base](#le-rapport-sur-une-base)) ;
- le dossier d'un joueur : son cinquième onglet (Alt+5, ou Ctrl+K *Ses coups : Duval*), avec où tombent ses erreurs et
  ce qu'elles lui ont coûté.

Une ligne par joueur, ↑ ↓ en choisissant une : *Analysées* (*7 sur 9*, ses parties d'ici qui ont une analyse) ;
*Précision*, la formule de Lichess comme la donne le bilan d'une partie, la moyenne de celles de ses parties ; *Perte*,
la perte moyenne par coup en centièmes de pion ; *Accord*, la part de ses coups qui sont le premier choix de l'analyse,
sur les coups pour lesquels l'analyse d'un moteur donne un meilleur coup (les propres évaluations d'une partie n'en
donnent aucun) ; *?? /100*, ses gaffes pour 100 coups (un coup qui perd 30 points de chances de gain, tel que le bilan
le juge, voir [Analyser une partie entière](#analyser-une-partie-entière)) ; et *Joue comme* (voir [Joue
comme](#joue-comme)). Un clic sur un nom, ou **D** sur la ligne choisie, ouvre son dossier.

**Ce qui est déjà analysé sert d'abord** : les bilans gardés dans votre profil (ceux de l'Échiquier, des files, de
cette analyse : un seul stock, si bien qu'une partie analysée ici s'ouvre avec son bilan sur l'Échiquier) ; puis les
propres évaluations d'une partie (`[%eval]` : l'analyse de Lichess, celle d'une diffusion) quand elles notent au moins
9 de ses 10 coups, comptées à part (*11 d'après leurs propres évaluations*). Une partie avec des évaluations sur
certains coups seulement est analysée par le moteur, les siennes laissées de côté. Les parties qu'on a demandé à
Lichess d'analyser sont souvent les moins bonnes : mesurées sur les parties de Lichess, de 0,7 à 3,8 points de
précision sous les autres parties des mêmes joueurs. Un chiffre lu sur elles seules ne flatterait personne. Écartées :
les parties en cours, sans coups, d'une variante ou en Chess960 ; une partie dans deux bases compte une fois.

**Le reste est analysé ici**, sur votre clic : *Analyser les 42 parties qui ne le sont pas · Gaia 4.5.1, 0,3 s par
coup, 8 cœurs · environ 12 min*, puis *Commencer · Entrée*. *Changer le moteur ou le temps…* choisit le moteur (le
moteur d'analyse de l'Échiquier au départ) et le temps par coup : *0,3 s*, *1,3 s* ou *5 s*, les passes du bilan
jusqu'à 320 000, 1 280 000 ou 5 120 000 nœuds par position, un cœur chacune (le temps indiqué est celui d'un
cœur de mille nœuds par milliseconde). Elle tourne en arrière-plan, sur les cœurs que laissent les tournois comme le
font les files, quelques parties à la fois, avec *Pause* et *Annuler* : d'abord la lecture de Maia-3 pour *Joue comme*,
la part la moins coûteuse, puis celle du moteur. Elle attend pendant que vous jouez une partie sur Lichess, et pendant
que l'analyse de l'Échiquier tourne. Les tableaux se remplissent à mesure que les parties arrivent ; chaque analyse
reste, une par partie, comme un bilan, et ce qui a été fait reste après *Annuler*. Une analyse sert aux trois
endroits : les parties d'un autre endroit rejoignent celle en cours (*Y ajouter ses 12 parties*). Ctrl+K la lance
aussi : *Analyser les parties de ce tournoi*, *de ce filtre*, *des joueurs de ce rapport*.

**Où tombent ses erreurs**, dans le dossier, la précision de ses coups dans chaque cas, ses coups et ses parties au
curseur :

- *Par phase* : ouverture, milieu de partie, finale, comme le bilan découpe une partie ;
- *Selon la position* : tranchante (un seul coup tient, ou l'évaluation oscille d'une profondeur à l'autre) ou calme,
  mesuré seulement là où le bilan de l'Échiquier a mesuré la difficulté de la partie (voir [La difficulté de jeu d'une
  partie](#la-difficulté-de-jeu-dune-partie)) ;
- *Contre* : des joueurs plus faibles ou plus forts, à 100 points de classement ou plus d'écart dans la partie ;
- *Quand il est* : gagnant (+2.00 ou plus pour lui avant son coup), à égalité (−0.50 à +0.50) ou perdant (−2.00 ou
  moins) ; les positions entre les deux ne comptent dans aucune catégorie.

**Ce qu'elles lui ont coûté** : les parties où il avait +2.00 ou plus avant un de ses coups et n'a pas gagné, et les
points ainsi perdus (½ pour une nulle, 1 pour une défaite). *Les voir* les liste ; un clic en ouvre une au coup qui a
rendu le plus d'une position gagnante, les autres comme liste de l'Échiquier (Ctrl+← et Ctrl+→).

**Des statistiques, jamais un soupçon** : ces chiffres ne prouvent rien sur la façon dont une partie a été jouée.
L'accord avec un moteur dépend du moteur, de son temps et du genre de positions : l'accord d'un joueur fort est élevé
dans les positions calmes, où les bons coups sont évidents ; aucun seuil ne sépare un jeu honnête de quoi que ce soit
d'autre ; et quelques parties disent peu de chose (sous 20, le dossier dit *des indices, pas des tendances*). L'accord
est montré, jamais interprété, et rien d'une partie en ligne en cours n'est lu.

### Joue comme
<!-- en: plays-like a54d0767 -->

**Joue comme** estime le classement d'un joueur d'après ses coups : le classement auquel Maia-3 (le réseau 5M, quel que
soit le réseau qu'utilise la page Jouer) trouve ses coups les plus probables, calibré sur des parties Lichess de
classements connus (la base de Lichess, CC0, novembre 2026). C'est une estimation, pas une mesure : toujours avec sa
marge à 95 %, son échelle et ses parties (*≈ 2 280 ± 220, un classement rapide Lichess, sur 212 parties*). Il ne
demande aucune analyse de moteur.

Les parties lues : 20 au moins d'une même classe de cadence ; des échecs standard depuis la position de départ, 30
demi-coups ou plus ; le classement de l'adversaire connu (Maia-3 lit un coup avec les classements des deux joueurs :
une partie sans lui est comptée et signalée, écartée). Le blitz (la base plus 40 fois l'incrément de 179 à 478 s) donne
*un classement blitz Lichess* ; les parties plus lentes (à partir de 479 s, ou sans cadence : surtout des parties sur
l'échiquier) *un classement rapide Lichess* ; les parties de bullet et par correspondance ne sont pas estimées. Un
joueur avec 20 parties des deux a les deux lignes.

**Sa marge** : environ ± 390 en blitz ; à une cadence plus lente, ± 250 à 20 parties, jusqu'à ± 220 à 200 (des joueurs
d'un même classement diffèrent d'autant, quel que soit leur nombre de parties) ; une fois et demie plus large sous
1 200. Au-delà des classements mesurés (600 à 2 700 en blitz, 700 à 2 500 à une cadence plus lente), il donne la
borne (*plus de 2 500*). **Ses limites** : mesuré sur des parties en ligne de joueurs qui jouent beaucoup ; les
parties sur l'échiquier, à une cadence plus lente encore, n'ont pas été mesurées ; au-dessus de 2 400, l'estimation
est environ 100 points trop haute, et peu de joueurs forts ont été mesurés aux cadences lentes.

**Le 5M** : sans lui, rien ne se rabat sur la précision. *Ses coups* dans le dossier propose son téléchargement sur
place, celui de la page Jouer : 21 Mo depuis Hugging Face, sa licence l'AGPL-3.0, vérifié à l'arrivée, jamais
téléchargé de lui-même (voir [Un adversaire qui joue comme un humain](#un-adversaire-qui-joue-comme-un-humain)). Ce qui
quitte la machine : ce téléchargement, sur votre clic ; les parties sont lues sur la machine.

Dans un tableau croisé, la colonne s'affiche quand un joueur y a 20 parties d'une même classe ; sinon son dossier (D) la
donne sur toutes ses parties. Chaque camp d'une partie coûte environ 4,4 s d'un cœur (sept évaluations par coup), lu une
fois et gardé à côté de l'analyse de la partie, sous le nom du réseau : un autre réseau les relit.

### Les lieux des parties
<!-- en: the-places-played 99ee55d8 -->

Où les parties d'un joueur, ou d'une base, ont été jouées, sur une carte dessinée par RookStudio :

- dans le dossier d'un joueur, une carte de la *Vue d'ensemble* : *Les lieux des parties*, ses pays ombrés selon ses
  parties, leur liste à côté, les trois qui en ont le plus (*France 212 · Allemagne 87 · Espagne 40 · 9 autres pays*) ;
- dans l'onglet *Tournois* d'une base, *Carte · M* (ou **M**) met la carte à la place de la liste : ses parties par
  pays, avec leurs parties et leurs tournois ; M de nouveau ramène la liste.

Ctrl+K a *Les lieux des parties* pour les deux. Un pays sous la souris dit ses parties ; un clic dessus, sur la carte ou
dans la liste, montre ces parties dans la liste des parties (Échap revenant au dossier quand elle en vient).

Le pays d'une partie se lit dans son `Site` : un code à sa fin (*Paris FRA*, *London (ENG)*), les fédérations de la FIDE
d'abord, puis les codes de pays de la carte, sinon le nom d'un pays, en anglais ou tel que le pays l'écrit (*España*,
*Schweiz*) ; sinon dans la balise `EventCountry` de son événement. L'Angleterre, l'Écosse et le pays de Galles comptent
comme le Royaume-Uni, FRG et GDR comme l'Allemagne ; URS, TCH, YUG, SCG et INT n'en donnent aucun, ces pays étant
plusieurs de ceux d'aujourd'hui. Une partie dont le lieu ne dit aucun pays (en ligne, ou une ville seule) est comptée à
part (*42 parties sans pays*).

La carte est celle de Natural Earth (domaine public), livrée avec le programme : aucune tuile n'est téléchargée, rien
n'est demandé en ligne. Les pays trop petits pour son échelle sont des points à leur capitale.

### Tournois et tableaux croisés
<!-- en: tournaments-and-crosstables 07feea90 -->

*Tournois*, à côté de *Parties* au-dessus de la liste d'une base, montre ses tournois : les parties d'un même
événement, de son lieu et de son année (un tournoi de décembre à janvier reste un seul tournoi ; le même événement en
deux lieux, avec des joueurs à eux, en fait deux). Les parties en ligne, qui n'ont en commun aucun événement dont les
rondes sont indiquées, ne sont dans aucun : une base de telles parties dit qu'elle n'a pas de tournoi et propose
*Parties*. Chaque tournoi donne son système, ses joueurs, ses rondes, l'Elo moyen de ses joueurs et ses parties,
*286 sur 288* en orange quand des parties manquent. La liste est triée par Elo moyen ; un clic sur un en-tête la trie
autrement, et son filtre (Ctrl+L) prend des mots de l'événement, du lieu ou de l'année. La liste d'une grande base se
fait en arrière-plan avec sa progression (quelques secondes pour dix millions de parties), et elle est gardée jusqu'à
ce que la base change. *Carte · M* (ou **M**) montre les parties de la base par pays à la place de la liste (voir [Les
lieux des parties](#les-lieux-des-parties)).

Le système est deviné d'après les parties : toutes rondes quand chacun a joué contre chacun (toutes rondes
aller-retour quand chaque paire s'est rencontrée deux fois), compétition par équipes quand ses parties donnent des
équipes qui se rencontrent en matchs (voir [Les compétitions par équipes](#les-compétitions-par-équipes)), élimination
directe quand ses paires jouent plusieurs parties dans une ronde (voir [Les éliminations
directes](#les-éliminations-directes)), suisse sinon ; *?* quand ce n'est pas sûr (une paire s'est rencontrée plus
souvent que son système ne le permet, des parties manquent dans un groupe aussi petit que celui d'un toutes rondes). Un
clic sur le système le change, gardé pour le tournoi. Ctrl+K *Tableau croisé de ce tournoi* ouvre le tableau croisé du
tournoi de la partie choisie dans la liste, sinon de la partie de l'Échiquier.

Un clic sur un tournoi, ou Entrée, ouvre son **tableau croisé** à la place de la liste, Échap revenant en arrière ;
Ctrl+K en ouvre un aussi (*Tableau croisé : Open d'automne*). Ses joueurs sont ceux de la table des noms de la base
(voir [Noms des joueurs](#noms-des-joueurs)) : toutes les graphies d'un joueur réunies. Les parties venues deux fois de
deux sources (les mêmes joueurs avec les mêmes couleurs, des rondes qui peuvent n'en faire qu'une) sont comptées une
fois, et la ronde de chaque partie est lue dans son étiquette Round (*9.2* : ronde 9, échiquier 2).

- Le tableau croisé d'un toutes rondes a une case pour chaque adversaire : 1, ½ ou 0 (un résultat par cycle dans un
  toutes rondes aller-retour), + et − pour un forfait ; puis les points, les départages, les victoires, la performance
  et la variation de classement.
- Celui d'un suisse a les numéros de départ, par classement, puis une case pour chaque ronde : *4n½* est une nulle
  contre le numéro 4, avec les Noirs ; *exempt*, le seul joueur non apparié de la ronde (les points d'un
  gain, la règle de la FIDE pour une exemption attribuée par l'appariement) ; *–*, une ronde sans partie. Les dix
  premiers s'affichent, leurs parties entre eux dans la couleur d'accent ; *Tous les joueurs* montre les autres.

Un clic sur une partie l'ouvre sur la page Échiquier, les parties du tournoi comme liste (Ctrl+← et Ctrl+→, *Revenir
au tableau croisé*) ; un clic sur un nom ouvre le dossier du joueur (voir [Le dossier d'un
joueur](#le-dossier-dun-joueur)). La performance et la variation de classement disent sous la souris comment elles ont
été comptées. *Imprimer…* fait du tableau croisé un PDF sur des pages en paysage, chaque joueur listé, et *Page HTML*
une page à part (voir [Exporter et imprimer](#exporter-et-imprimer)). *Ses coups*, à côté de *Tableau croisé* (Alt+1 et
Alt+2), montre à la place la précision, la perte et l'accord des joueurs sur les parties du tournoi (voir [La qualité
des coups](#la-qualité-des-coups)).

Au-dessus du tableau croisé, une ligne pour chaque chose qui ne va pas dans les données, avec ce qui la corrige :

- **des parties manquantes** (une paire d'un toutes rondes qui ne s'est pas rencontrée, deux joueurs d'un suisse sans
  partie dans une ronde) sont comptées « ? », et les points, les départages et les variations de classement qui les
  lisent disent « ? ». *Les chercher dans vos autres bases* les trouve sous d'autres graphies, *La copier dans ce
  tournoi* en ajoute une, son événement, son lieu et ses joueurs écrits comme ceux du tournoi (Ctrl+Z la retire) ;
  *Fixer les résultats à la main* donne à chacune son résultat, comme le fait un clic sur un « ? », gardé avec le
  tournoi dans votre profil, la base inchangée ;
- **un joueur sous deux noms** : deux noms qui peuvent être ceux d'un même joueur, jamais appariés ensemble, leurs
  rondes séparées ; *Les réunir* les joint dans la table des noms (Ctrl+Z annule) ;
- **des parties venues deux fois** : *Les fusionner* garde chacune en une seule partie, avec les champs les plus
  complets de chaque source, comme le font les doublons de la maintenance (Ctrl+Z annule) ; celles dont les coups ou
  les résultats diffèrent sont montrées dans la liste à la place ;
- **un forfait** : un résultat décisif sans coups (un PGN n'a pas de mot pour cela) compte dans les points, ni dans la
  performance ni dans la variation de classement ;
- **un système pas sûr** : un clic le choisit.

Une diffusion suivie a aussi son tableau croisé : *Tableau croisé*, à côté du classement dans la colonne de la
mosaïque, le montre à la place des échiquiers (*La mosaïque*, ou Échap, les ramène). Il est fait des rondes que
RookStudio suit et de celles qu'il a gardées dans la base *Diffusions* : ● une partie en cours (un clic la suit sur la
page Échiquier), · une partie à venir, les points, les parties jouées et la variation de classement jusqu'ici. Le
classement propre de Lichess reste à côté, et rien de plus n'est demandé à Lichess pour lui ; une diffusion par équipes
garde le classement par équipes de Lichess, à côté des onglets d'une compétition par équipes ou d'une élimination
directe quand ses parties en forment une.

### Les compétitions par équipes
<!-- en: team-events 040f9010 -->

Un tournoi dont les parties donnent les équipes de leurs joueurs (`WhiteTeam` et `BlackTeam`) et forment des matchs,
deux équipes se rencontrant sur deux échiquiers ou plus dans une ronde, chacune ne rencontrant aucune autre équipe dans
cette ronde, est une **compétition par équipes** : la liste des tournois dit *compétition par équipes*, et un clic
dessus, ou Entrée, ouvre son tableau croisé à la place de la liste, Échap revenant en arrière. Un open dont les parties
donnent les clubs des joueurs ne forme pas de matchs et reste un suisse ; une compétition par équipes mal lue se corrige
par un clic sur son système, comme pour les autres (voir [Tournois et tableaux croisés](#tournois-et-tableaux-croisés)).
Les graphies des équipes sont réunies comme celles des joueurs.

L'échiquier d'une partie est sa balise `Board`, sinon il est lu dans sa ronde (*5.2* : ronde 5, échiquier 2), compté
depuis le premier échiquier du match quand les échiquiers se suivent sur toute la ronde (*3.5* à *3.8* pour un deuxième
match de quatre échiquiers) ; une partie sans échiquier prend le premier qui reste. Un match dont les résultats ne sont
pas tous connus n'est décidé que quand son avance est plus grande que les parties qui manquent.

Son tableau croisé a quatre onglets, Alt+1 à Alt+4, et pour un tournoi d'une base un cinquième, *Ses coups* (Alt+5, voir
[La qualité des coups](#la-qualité-des-coups)) :

- **Équipes** : le classement, par points de match (2 par match gagné, 1 nul, 0 perdu ; d'autres programmes les
  appellent points d'équipe), puis points d'échiquier (les points des parties de l'équipe, aussi appelés points de
  partie), puis le Sonneborn-Berger des équipes (les points de match de chaque adversaire multipliés par les points
  d'échiquier marqués contre lui, la règle des Olympiades sans sa coupure) ; une égalité qui reste partage ses places,
  et *?* tient lieu d'un match pas encore décidé. L'équipe choisie, par un clic ou les flèches, montre ses matchs ronde
  par ronde et ses joueurs avec leurs parties, leurs points et leur performance ; un clic sur un match l'ouvre dans
  *Matchs* ;
- **Matchs** : ronde par ronde, les parties de chaque match échiquier par échiquier, la première équipe (les Blancs au
  premier échiquier) à gauche, un point pour la couleur de chaque joueur ; Entrée ou un clic ouvre la partie sur la
  page Échiquier, les parties du tournoi comme liste ;
- **Échiquiers** : les joueurs de chaque échiquier, la meilleure performance d'abord (celle de la FIDE, sur leurs
  parties contre des adversaires classés) ;
- **Joueurs** : le tableau croisé des joueurs ronde par ronde (*4n½* : contre le numéro 4, avec les Noirs, une nulle),
  avec leur équipe.

Un clic sur le nom d'un joueur ouvre son dossier. Les parties sans deux équipes sont écartées et signalées (*3 parties
sans équipe, écartées du tableau croisé*), *Les voir* les montrant dans la liste ; elles restent dans le tableau croisé
des joueurs. *Imprimer…* et *Page HTML* donnent le classement, les matchs échiquier par échiquier, les échiquiers et le
tableau croisé des joueurs (voir [Exporter et imprimer](#exporter-et-imprimer)). Une diffusion suivie dont les parties
forment une compétition par équipes montre les mêmes onglets, le classement par équipes propre à Lichess restant à
côté.

### Les éliminations directes
<!-- en: knockouts 71f1f5e7 -->

Un tournoi dont les paires jouent plusieurs parties dans une ronde est une **élimination directe** : la liste des
tournois dit *élimination directe*, et son tableau croisé s'ouvre sur place comme les autres. Un match est fait des
parties de deux joueurs dans une ronde. Ses étapes sont ses cadences, une plus courte étant un départage (*Parties
classiques*, *Départage en rapide*, *Départage en blitz*), sinon ses parties principales et celles d'une sous-ronde
(*3.1.3* après *3.1*), puis un armageddon, reconnu au mot *armageddon* dans son événement ou sa ronde, ou aux pendules
(la première pendule des Blancs au-dessus de celle des Noirs d'au moins 30 secondes et d'au moins un dixième du temps
des Blancs : les parties doivent donner leur `[%clk]`).

Qui se qualifie, dans cet ordre : le joueur en tête dans la première étape qui n'est pas à égalité ; sinon les Noirs
d'un armageddon nul ; sinon celui qui joue une ronde suivante (*joue la ronde suivante*). Un joueur dont le premier
match vient après la première ronde est *exempt* dans les rondes d'avant, ce qui couvre aussi un match dont les parties
ne sont pas dans la base (*Aucune partie dans cette ronde : une exemption, ou ses parties ne sont pas dans la base.*) ;
un match dont des résultats manquent est *pas terminé*, un match à égalité sans plus de parties *à égalité, pas décidé*.

Son tableau croisé a deux onglets, Alt+1 et Alt+2, et pour un tournoi d'une base un troisième, *Ses coups* (Alt+3, voir
[La qualité des coups](#la-qualité-des-coups)) :

- **Tableau** : une colonne par ronde (*Quarts de finale*, *Demi-finales*, *Finale* quand les matchs se divisent par
  deux à chaque ronde, sinon *Ronde 3*), une carte par match avec le score de chaque étape, le joueur qualifié en vert.
  ↑ ↓ choisissent un match dans la ronde, ← → vont au match d'où viennent ses joueurs ou à celui où ils vont, et un clic
  en choisit un aussi. Sous le tableau, le match choisi : qui se qualifie et comment, chaque étape avec son score et ses
  parties (*partie 1*, *partie 2*…), un clic en ouvrant une sur la page Échiquier ; Entrée ouvre sa première partie ;
- **Joueurs** : le tableau croisé des joueurs ronde par ronde, avec leurs parties de départage.

Les parties dont la ronde ne dit rien sont écartées du tableau et signalées, *Les voir* les montrant. *Imprimer…* et
*Page HTML* donnent ses rondes match par match. Une diffusion suivie dont les parties forment une élimination directe
montre les mêmes onglets.

### Départages, performance et variation de classement
<!-- en: tie-breaks-performance-and-rating-change 18737372 -->

Les départages ordonnent les joueurs à égalité de points, l'un après l'autre : ceux de la FIDE par défaut, la ligne
au-dessus du tableau disant lesquels. Le règlement actuel des départages de la FIDE (C.07, en vigueur depuis le
1er mars 2026) n'en recommande aucun pour un système, aussi RookStudio prend-il ceux des propres compétitions de la
FIDE : pour un toutes rondes, comme le Tournoi des candidats 2026, Sonneborn-Berger, les victoires, la confrontation
directe ; pour un suisse, comme le Grand Swiss 2025, le classement moyen des adversaires tronqué 1, Buchholz tronqué 1,
Buchholz, la confrontation directe (le classement moyen écarté quand un joueur n'a pas de classement, comme le demande
C.07). Un clic sur un départage, dans cette ligne ou sur son en-tête, le met en premier, le déplace, le remplace ou le
retire ; *+* en ajoute un ; *Ceux de la FIDE* remet les leurs. L'ordre est gardé pour le tournoi.

Ce sont ceux de la FIDE : confrontation directe, victoires (les forfaits et les exemptions qui valent un gain
comptent), parties gagnées, parties avec les Noirs, victoires avec les Noirs, score cumulatif, Buchholz, Buchholz
tronqué 1, Buchholz médian, Sonneborn-Berger, Koya, le classement moyen des adversaires (aussi tronqué 1) et la
performance. Dans un suisse, une ronde sans partie compte dans le Buchholz et le Sonneborn-Berger comme le dit la FIDE
(C.07, article 16) : comme contre un adversaire qui a le score du joueur lui-même, au plus une nulle par ronde (au plus
le score de l'adversaire prévu pour un forfait), et les rondes d'un joueur après son retrait comptent comme des nulles
pour ses adversaires.

La **performance** est celle de la FIDE : le classement moyen des adversaires classés rencontrés sur l'échiquier, plus
l'écart que la table de la FIDE associe au score dans ces parties (arrondi au centième). La **variation de
classement** suit la formule de la FIDE : pour chaque partie jouée sur l'échiquier contre un adversaire classé, le
score moins le score attendu d'après la table de la FIDE (un écart compté 400 au plus, sous 2650), multiplié par K. K
est celui du joueur sur la liste de classement de la FIDE quand il y est rapproché dans la table des noms et que la
liste est de l'année du tournoi ou de la suivante (voir [La liste de classement FIDE](#la-liste-de-classement-fide)) ;
sinon les règles de la FIDE le donnent : 40 jusqu'à la fin de l'année de ses 18 ans tant qu'il est sous 2300, 10 à
partir de 2400, 20 sinon, moins quand 700 serait dépassé sur l'ensemble de ses parties. Un tournoi rapide ou blitz suit
les règles rapide et blitz de la FIDE. Un forfait ne compte que dans les points.

### Rechercher
<!-- en: searching 1c0d083e -->

*Rechercher* (Ctrl+F) ouvre le panneau de recherche à côté de la liste, en sept onglets (Ctrl+Page suiv. et Ctrl+Page
préc. passent de l'un à l'autre) ; la liste suit chaque critère à mesure qu'il est tapé :

- **En-têtes** : un joueur et sa couleur, l'adversaire, l'événement, les années, les codes ECO, l'Elo minimal des deux
  joueurs, le résultat, la variante (échecs standard, Chess960 ou l'une des variantes de Lichess, voir [Les variantes
  des échecs](#les-variantes-des-échecs)) ; les mots des commentaires (*tous les mots* ou *l'un d'eux*, *Mots entiers*
  ou non, sans tenir compte des accents ni des majuscules), les parties *Avec* des commentaires, des variantes ou un
  symbole choisi dans la liste, l'annotateur et la ronde, les coups au moins et au plus, l'*Elo moyen* des deux joueurs
  au moins, les *Surprises* (le moins bien classé a gagné, d'au moins tant de points, 200 au départ), et le matériel *À
  la fin* (une finale de tours, de dames, de pièces mineures ou de pions, des fous de couleurs opposées) ; le *Thème*
  des parties, trouvé par le programme ou à vous, avec le résultat du camp qui l'avait (voir [Les thèmes des
  parties](#les-thèmes-des-parties)) ; *Parties endommagées seulement* ;
- **Position** : la position de la page Échiquier, ou une position mise en place (*Placer les pièces…*) : ses parties
  sont trouvées en arrière-plan, celles qui ne peuvent pas l'atteindre (leurs pions, leur matériel) étant écartées sans
  être rejouées ; *Entre le coup … et le coup …* et *Aussi dans les variantes* (celles écrites dans les parties
  annotées, une partie trouvée là s'ouvrant au coup où sa variante la quitte), comme pour les pièces d'un motif ;
- **Matériel** : un préréglage (finales de tours, sans dames, la paire de fous contre fou et cavalier, une dame contre
  deux tours) ou les pièces de chaque camp comptées (`2`, ou `0-2`), pendant au moins tant de demi-coups ;
- **Motif** : des pièces posées sur l'échiquier à la souris (un clic pose la pièce choisie, un nouveau clic l'enlève ;
  Maj et un clic, une case vide ; les autres cases, n'importe quoi), *Les Blancs n'ont que ces pions*, trois exemples,
  et des conditions au-delà : ce qui attaque, défend ou cloue quoi, une ligne de coups (voir [Motifs](#motifs)) ;
- **Manœuvre** : le trajet d'une pièce, comme un cavalier qui va en b1, d2, f1, g3 (voir [Manœuvres](#manœuvres)) ;
- **Structure** : les pions de la page Échiquier, exactement ou à un ou deux pions près (voir [Structures de
  pions](#structures-de-pions)) ;
- **Caractère** : les pions et les fous d'une position, à un moment de la partie (voir [Le caractère des pions et des
  fous](#le-caractère-des-pions-et-des-fous)).

Chaque recherche donne ses parties et son temps ; *Ajouter au filtre* et *Retirer du filtre* les combinent, *Voir dans
la liste* (Entrée) montre le résultat, *Tout effacer* recommence. Les recherches réglées s'additionnent : un motif, et
un matériel, et des en-têtes. Une recherche qui rejoue les parties (un motif, un trajet, une structure) continue en
arrière-plan avec sa progression et *Annuler* ; les premières parties qu'elle trouve sont déjà dans la liste, et une
recherche annulée les garde, *Reprendre (le reste seulement)* cherchant dans les parties qu'elle n'avait pas
atteintes. Pendant un import dans la base, une recherche couvre les parties déjà enregistrées, et se refait d'elle-même
à la fin.

La liste montre alors chaque partie à la position trouvée, dans une colonne *Trouvée à* (le coup qui y a mené) : Entrée
ou un double clic ouvre la partie à ce coup, comme le font la partie suivante ou précédente de la liste depuis la page
Échiquier.

*Garder cette recherche…* la nomme d'après ses critères (un motif d'après le nom de son préréglage). Ce sont ses
critères qui sont gardés, pas ses parties, pour n'importe quelle base (ses nouvelles parties sont trouvées la fois
suivante) ; les recherches gardées s'affichent en haut du panneau, où un clic applique leurs critères et le bouton
droit en renomme ou en supprime une, et dans Ctrl+K (*Recherche : …*, ou *Motif : …* pour un motif seul).

### Motifs
<!-- en: patterns 5821a112 -->

L'onglet **Motif** dit ce qui est vrai dans une position : d'abord les pièces du petit échiquier, puis des conditions,
une par ligne, toutes vraies à la fois. Un clic sur un mot d'une ligne le change : les pièces (un cavalier blanc, la
dame noire ou une tour noire, n'importe quelle pièce noire, sur des cases ou n'importe où), le verbe (*est sur*,
*attaque*, *défend*, *cloue … sur …*, *est en prise*, *est passé*, et leur contraire), le camp au trait, l'échec, le
mat. *+ Une condition* en ajoute une, × la retire. *La même pièce qu'à la ligne 1*, dans le menu des pièces, fait
parler deux lignes d'une même pièce : un cavalier qui attaque le roi, et le même cavalier qui attaque la dame ou une
tour, c'est une fourchette.

Les préréglages fixent un motif entier : *Fourchette de cavalier*, *Clouage sur le roi*, *Mat du couloir*, *Attaque
double de la dame*, *Sacrifice en h7*, *Pion passé protégé* ; ils sont aussi dans Ctrl+K (*Motif : Fourchette de
cavalier*), sur la base choisie.

*puis… (une ligne)* ajoute une ligne de positions après la première : chaque étape un coup (« le fou blanc prend en h7
avec échec ») ou une position, au demi-coup suivant ou en tant de demi-coups au plus (*chaque étape au demi-coup
suivant*, *en 3 demi-coups au plus*). Un coup peut aussi se jouer sur le petit échiquier (*+ Une étape*, *un coup joué
sur le petit échiquier* : un clic sur la pièce, puis sur sa case). Dans chaque partie, la position trouvée est la
première du motif.

Ce qui ne peut jamais être trouvé est dit avant de chercher, et rien n'est lancé : un cavalier en c7 et c7 vide, les
Blancs et les Noirs au trait, un pion sur sa première rangée ; un clic retire l'une des deux conditions. Une recherche
qui trouve plus de la moitié des parties le dit (*Très large*) : *Ajouter une condition*, ou *La garder telle quelle*.

### Le langage des motifs
<!-- en: the-pattern-language af783ff9 -->

Le même motif est un texte sous le constructeur (*Texte*, ou Alt+T) : changer l'un change l'autre, et une recherche
gardée garde son texte, qui peut être copié et partagé. Ses mots sont ceux de CQL, le langage des requêtes d'échecs :

```
; Knight fork                       a comment (// also)
piece $n in N                       $n: one white knight, the same in every line
$n attacks k                        one condition a line, all true in the same position
$n attacks [qr]
btm

Bd3 Nf3 Qd1 Pe5 kg8 ph7 _f6         men on squares, side by side
line --> move from B to h7 capture check
     --> move from k to h7 capture
     --> .{0,2} --> move from N to g5 check
```

- Les pièces en lettres FEN : K Q R B N P pour les Blancs, k q r b n p pour les Noirs, A et a pour n'importe quelle
  pièce blanche ou noire, `_` pour une case vide, `[qr]` pour l'une de plusieurs ; les cases après la lettre (`Nf3`,
  `R[a1,h1]`, `p[a-h7]`), ou seules là où un mot attend des cases (`move to [g5,h5]`).
- `attacks`, `defends`, `pin from … through … to …`, `en prise`, `passed`, `check`, `mate`, `stalemate`, `wtm` et
  `btm` (le camp au trait), `not`, `or`, `only P` (les Blancs n'ont pas d'autres pions que ceux nommés sur leurs
  cases).
- `line -->` puis une étape après chaque flèche, au demi-coup suivant : `move from … to … capture … promote …` et ce
  qui est vrai après le coup, ou une position ; `.{0,2}` avant une étape laisse passer d'abord deux demi-coups
  quelconques.
- Deux noms (`$n`, `$q`) sont toujours deux pièces ; un nom suit sa pièce à travers les coups d'une ligne.

Une ligne qui ne se lit pas est nommée, avec le mot auquel elle ressemble (*Ligne 2 : « atacks » n'est pas un mot
connu — « attacks » ?*) ; le reste de CQL est signalé comme non lu. Le constructeur garde la dernière version qui se
lisait, et rien n'est cherché tant que le texte ne se lit pas de nouveau.

### Manœuvres
<!-- en: manoeuvres 9ac8f6fb -->

L'onglet **Manœuvre** cherche le trajet d'une pièce : un clic sur une pièce du petit échiquier (la position de la page
Échiquier), puis un clic sur chaque case où elle va (b1, d2, f1, g3) ; Retour arrière retire la dernière case.
*D'autres coups entre* laisse le camp jouer d'autres coups en attendant ; *La même pièce tout du long* demande une
seule pièce, sinon n'importe quelle pièce de son espèce sur chaque case à tour de rôle ; *En 15 coups au plus* compte
les coups du camp du premier du trajet à son dernier. *Depuis n'importe quelle position*, ou *Depuis la position de
la page Échiquier* : le trajet une fois qu'une partie atteint cette position.

Les résultats disent où la même pièce est allée ensuite (en f5 dans 31 % des parties), et les trajets voisins, qui se
séparent du sien après son premier coup (b1–d2–b3) ; un clic en applique un. La flèche grise sur l'échiquier est la
suite la plus jouée, pas une condition. Depuis la page Échiquier, Ctrl+K *Cette manœuvre* prend la pièce sous la
souris et ses coups dans la partie.

### Structures de pions
<!-- en: pawn-structures 5c6eb547 -->

L'onglet **Structure** cherche les seuls pions de la page Échiquier, les pièces mises de côté : *Exactement*, *À un
pion près* ou *À deux pions près* (un pion de plus, de moins ou sur une autre case, d'un côté ou de l'autre, compte
pour un pion), *Les deux camps*, ou *Les pions blancs* ou *Les pions noirs* seuls, *Les couleurs inversées aussi*,
tenue au moins tant de demi-coups. *Reprendre les pions de la page Échiquier* les reprend à nouveau ; *Placer les
pions…* les change case par case. Son nom s'affiche quand les faits de l'assistant le connaissent (Carlsbad, Maroczy,
hérisson, Stonewall, les chaînes de pions, Benoni, pion dame isolé).

Les résultats donnent les parties qui la tiennent exactement et celles qui en sont proches, les ouvertures qui y
mènent le plus, et les variantes à un pion près avec leurs parties et le score des Blancs (« le pion b blanc en b4 »,
« sans le pion a noir ») ; un clic en applique une. Depuis la page Échiquier, Ctrl+K *Parties avec cette structure*
cherche aussitôt ses pions.

### Le caractère des pions et des fous
<!-- en: the-character-of-the-pawns-and-bishops c087d202 -->

L'onglet **Caractère** cherche un genre de position plutôt qu'une position : les pions *Sur une aile*, *Sur les deux
ailes* ou *Symétriques* ; le centre *Bloqué* (un pion d ou e contre un pion juste devant lui), *Ouvert* (sans pion d
ni e) ou *En tension* (des pions qui peuvent se prendre) ; pour les Blancs ou les Noirs, des pions *doublés*, un pion
*isolé* ou *passé*, un *pion dame isolé*, une majorité à l'aile dame ou à l'aile roi ; les fous *De couleurs
opposées*, *La paire contre les cavaliers*, *Un bon fou* ou *Un mauvais fou* (mauvais quand plus de la moitié de ses
propres pions sont sur sa couleur, l'un d'eux bloqué ; bon avec un tiers au plus) ; et *Quand* : *À un moment*, *Au
coup…*, *À la fin*, ou pendant *N coups d'affilée*. La recherche tourne en arrière-plan comme celle des autres onglets
et se combine avec eux (« le pion dame isolé des Noirs, des fous de couleurs opposées à la fin ») ; chaque partie
trouvée s'ouvre à la première position qui l'a.

### Des parties comme celle de l'Échiquier
<!-- en: games-like-the-one-on-the-board c653e22d -->

Alt+L sur l'Échiquier d'étude (ou Ctrl+K *Des parties comme celle-ci*) montre, à la place de ses onglets, les parties
de vos bases qui ressemblent à celle de l'échiquier, selon une ressemblance choisie d'un clic :

- *La même finale* : les mêmes pièces que la position affichée, les pions à quelques cases d'écart au plus ;
- *La même attaque* : les rois sur des ailes opposées et les pions du même camp qui montent contre l'autre roi ;
- *Les mêmes joueurs, cette ouverture* : l'un des joueurs de la partie, passant par sa position au douzième
  demi-coup ;
- *La même structure après l'ouverture* : les pions du quinzième coup, à un pion près au plus ;
- *Une courbe d'évaluation semblable* : les évaluations de la partie (celles d'une partie analysée) et celles des
  parties, comparées en dix points.

Chaque base est cherchée en arrière-plan ; les parties trouvées sont listées avec ce qu'elles partagent, un clic en
ouvrant une, *Les ouvrir en liste* les ouvrant toutes comme une liste (Ctrl+← et Ctrl+→ de l'une à la suivante),
chacune à son moment. Quand une ressemblance ne peut pas être demandée (pas d'attaque sur l'échiquier, des joueurs
inconnus, trop peu d'évaluations), le panneau dit quoi faire. Échap ramène les onglets.

La finale et l'attaque sont celles de la position affichée : quand un autre coup reste un instant sur l'échiquier, les
bases sont cherchées de nouveau pour lui. Le panneau dit combien de parties ont été trouvées, et liste les 200
premières.

### Des parties rapides depuis une position
<!-- en: fast-games-from-a-position 6fcc936b -->

Ctrl+K *Juger la position par des parties rapides* (ou le menu d'un moteur dans l'onglet Analyse) montre, à la place
des onglets de l'Échiquier, des parties qu'un moteur de la bibliothèque joue contre lui-même depuis la position
affichée : 20 à 500 parties, de 0,5 s à 10 s par partie plus un incrément, quelques-unes à la fois (un thread chacune,
la moitié des cœurs que laisse un tournoi). Les 8 premiers demi-coups sont tirés au sort parmi les coups à moins de
0,30 du meilleur de quatre lignes, pour que les parties diffèrent ; puis le moteur joue son coup à la pendule.
L'analyse de l'Échiquier s'arrête pendant ce temps.

À mesure que les parties arrivent : la part de gains, de nulles et de pertes, le score des Blancs et sa marge à 95 %,
la fréquence à laquelle une finale est atteinte et de quel type, la longueur des parties, le coup auquel viennent les
gains des Blancs, et le score selon les deux premiers coups. *Arrêter* les termine : les parties finies comptent,
celles en cours sont écartées. *Les ouvrir en liste* les ouvre sur l'Échiquier, *Les garder dans une base* les met dans
*Parties de test*, *Copier le résultat* copie les chiffres. Échap ramène les onglets.

### Mats et problèmes
<!-- en: mates-and-problems d40f5799 -->

Ctrl+K *Résoudre comme un problème* montre, à la place des onglets de l'Échiquier, la position résolue par une
recherche propre à RookStudio, exhaustive, et non par le moteur d'analyse : un moteur trouve un mat, un problème les
demande tous. L'énoncé est tapé (*#2*, *h#3*, *s#4*) ou choisi : un **mat direct** (#N : le camp au trait mate en N
coups quoi que fasse l'autre), un **mat aidé** (h#N : le camp au trait commence, et les deux camps coopèrent pour qu'il
soit maté par le N-ième coup de l'autre) ou un **mat inverse** (s#N : le camp au trait force l'autre à le mater en N
coups).

Un mat direct donne chaque clé (plus d'une : le problème est *démoli*), si elle est tranquille, sa menace si le
défenseur passait son tour (aucune : un zugzwang), chaque défense avec les mats qui y répondent (plus d'un : un
*dual*), les défenses auxquelles la menace répond, regroupées, et les *essais* qu'une ou deux défenses réfutent
(*1.Dxg6+? Rxg6!*). Un mat aidé donne ses solutions, comptées ; beaucoup de solutions disent une position de partie
plutôt qu'un problème. Un mat inverse donne ses clés. La recherche tourne en arrière-plan, avec sa progression et
*Annuler*. Un clic sur la clé la montre sur l'échiquier ; *Écrire la solution dans la partie* ajoute la clé et chaque
défense avec son mat en variantes, la menace dite à côté de la clé (Ctrl+Z les retire) ; *Copier* copie la solution.

### Sacrifices et combinaisons
<!-- en: sacrifices-and-combinations 2045d69b -->

Sur la page Bases, Ctrl+K *Chercher les sacrifices et les combinaisons…* parcourt les parties choisies de la liste,
sinon son filtre : les candidats de chaque partie sont trouvés sur ses coups (un camp en retard de deux pions ou plus
pendant au moins deux réponses, sans reprise immédiate ; des échecs et des prises à la suite qui gagnent du matériel
ou matent), puis le moteur d'analyse examine chacun pendant deux secondes et garde ceux qu'il confirme (un sacrifice
qui ne perd pas, une combinaison qui gagne). La recherche tourne en arrière-plan avec sa progression et *Annuler*, la
page restant libre. Un panneau au-dessus de la liste classe ce qui a été trouvé par éclat (le matériel donné, pendant
combien de temps, à quel point c'était forcé, ce que le moteur a trouvé), les sacrifices, les combinaisons ou les
deux ; un clic ouvre la partie au coup. Ce qui a été trouvé est gardé pour la base (dans le dossier `striking` du
profil).

La liste a deux colonnes de plus à afficher (*Colonnes…*) : *Intérêt*, de 0 à 100 d'après les seuls en-têtes (une
partie décisive, des joueurs forts, une surprise, des commentaires, une longueur raisonnable), pour trier la liste, et
*Éclat*, le coup le plus éclatant trouvé dans la partie. Sur l'Échiquier, Ctrl+K *Marquer les sacrifices de la
partie* fait une passe rapide (une seconde par candidat) et marque chaque coup confirmé d'une pastille *sac.* dans la
notation, et de son symbole quand il n'en a pas (!! pour le plus éclatant) ; Ctrl+Z retire les marques.

### L'arbre d'un filtre, par année et par Elo
<!-- en: the-tree-of-a-filter-by-year-and-rating 97ba1ac1 -->

Quand la liste de la page Bases est filtrée ou cherchée, l'onglet Arbre a une source de plus : *La liste de …*,
l'arbre de ses parties passant par la position de l'Échiquier, fait en arrière-plan (sa progression dite pendant ce
temps) et refait quand la liste ou la position change. Au-dessus du tableau, l'Elo moyen des joueurs choisit une
tranche (*Tous les Elo*, *Moins de 2200*, *2200 à 2400*, *2400 à 2600*, *2600 et plus*) ; la colonne *Par année* a
une barre par année (le dernier tiers en bleu) et la tendance du coup, *en hausse*, *en recul* ou *stable*. Quand la
ligne principale a été dépassée, une phrase dit par quel coup, depuis quand, et ce que chacun marque (« 8…Fe7, la
ligne principale jusqu'en 2015, dépassée depuis par 8…h5 »). Sous le tableau, *Les coups qui mènent ici* liste les
ordres de coups vers la position avec leurs parties ; un clic en montre un sur l'échiquier comme une ligne. Ctrl+K
*L'arbre de cette liste* l'ouvre depuis la page Bases.

### Tournois et fichiers PGN
<!-- en: tournaments-and-pgn-files 688ddcc2 -->

Les tournois du profil, et le fichier PGN ouvert sur la page Échiquier, s'affichent sous *Lus sans copie* après vos
bases : leurs parties listées et cherchées comme celles d'une base, mises à jour en arrière-plan à l'affichage (les
parties qu'un tournoi termine, un fichier qui a grandi ou changé). Ils ne sont ni importés ni supprimés.

### Bases ChessBase
<!-- en: chessbase-databases 969d4ed7 -->

Une base ChessBase déposée sur la page Bases, ou choisie avec *Importer un fichier…*, est copiée dans une base
RookStudio : son .cbh ou son .2cbh (ou n'importe lequel de ses fichiers), ou une archive qui en contient une, .cbv ou
.cbz pour un .cbh, .2cbv ou .2cbz pour un .2cbh. Une carte dit d'abord ce qu'elle contient, lu dans ses en-têtes, ce qui
entre et ce qui reste dehors, où elle va et combien de temps cela prend environ ; *Importer* (Entrée) lance la copie,
*Pas maintenant* (Échap) la laisse. Les fichiers ChessBase sont seulement lus, rien n'est écrit à côté d'eux ; une
archive est décompressée pendant sa lecture. Le mot de passe d'un .cbz ou d'un .2cbz se tape sur la carte (Entrée dans
le champ lance la copie) et n'est pas gardé ; un mauvais mot de passe y est signalé aussitôt, pour être retapé, avant
que rien ne soit copié.

La copie garde les coups et leurs variantes, les commentaires avant et après les coups (un texte en plusieurs langues
garde chacune à part, voir [Un commentaire en plusieurs langues](#un-commentaire-en-plusieurs-langues)), les symboles,
les cases et flèches colorées, les pendules et le temps passé, les évaluations des moteurs, les médailles (une balise
*Medals*), les positions critiques et les cadences. Les questions d'entraînement, les images, sons et vidéos, les liens
web, les parties citées, les structures de pions et trajets de pièces, les couleurs de variantes et les textes
(articles) restent dehors : le rapport de fin les compte par type. Importée de nouveau (après l'ajout de nouvelles
parties à la base), elle n'apporte que ses nouvelles parties. Les noms des joueurs sont écrits comme la base les écrit,
« Nom, Prénom ».

### Bases Scid
<!-- en: scid-databases dabf9889 -->

Une base Scid, au format 4 (.si4, .sn4, .sg4) ou 5 (.si5, .sn5, .sg5), déposée sur la page Bases ou choisie avec
*Importer un fichier…* (n'importe lequel de ses trois fichiers), est copiée de la même façon dans une base RookStudio :
une carte dit d'abord combien de parties compte son index, ce qui entre et ce qui reste dehors, où elle va et combien de
temps cela prend environ ; *Importer* (Entrée) lance la copie, *Pas maintenant* (Échap) la laisse. Les fichiers Scid
sont seulement lus, rien n'est écrit à côté d'eux.

Une base qui arrive dans un .zip ou un .7z est lue dans l'archive telle quelle, sans la décompresser d'abord : déposez
l'archive elle-même. Ses parties sont comptées à mesure qu'elles arrivent. Un .7z est décompressé en mémoire avant la
lecture de ses parties (jusqu'à 4 Go) ; un plus gros se décompresse d'abord à la main, puis on dépose n'importe lequel
de ses fichiers.

La copie garde les coups et leurs variantes, les commentaires avant et après les coups, les symboles, toutes les
balises, et les cases et flèches que Scid dessine d'après ses commentaires, qui deviennent des cases et flèches colorées
(dans la plus proche des couleurs rouge, vert, jaune et bleu) ; les temps de pendule et les évaluations des moteurs que
contiennent les commentaires sont lus comme dans un fichier PGN. Les marqueurs de Scid deviennent une balise
*ScidFlags*, leurs lettres telles que Scid les écrit (W pour les ouvertures des Blancs, T pour la tactique…). Les
parties marquées supprimées restent dehors : le rapport de fin les compte. Importée de nouveau, la base n'apporte que
ses nouvelles parties.

### TWIC
<!-- en: twic 56b70a1d -->

*Depuis une source…* apporte des parties d'un site, téléchargées seulement quand vous le demandez. **TWIC**, The Week in
Chess, publie chaque lundi un numéro des parties de la semaine : sa feuille demande à theweekinchess.com sa liste de
numéros et montre les derniers, avec leur lundi, leurs parties et si chacun est déjà dans la base choisie. Cochez-en
quelques-uns, choisissez la base (*Une nouvelle base, « TWIC »* par défaut), puis *Télécharger et ajouter* : le PGN de
chaque numéro est téléchargé, puis importé, l'un après l'autre, la base restant lisible tout du long ; *Annuler*
s'arrête après ce qui a été ajouté. Une partie que la base a déjà, mêmes balises et mêmes coups, n'est pas ajoutée deux
fois. Ensuite, un rapport donne les tournois les plus forts des parties ajoutées (le classement moyen de leurs joueurs)
et les joueurs les mieux classés ; un nom ouvre ses parties dans la liste. Les parties déjà là, venues d'une autre
source, une diffusion suivie auparavant par exemple, y sont signalées avec *Les fusionner*.

*Chaque lundi, chercher un nouveau numéro* est désactivé tant que vous ne le cochez pas. Coché, RookStudio demande la
liste des numéros pendant qu'il est ouvert, quatre fois par jour au plus ; un nouveau numéro s'affiche sous la liste
des bases, dans *Sources suivies*, et sur la carte *Mes bases* de la page Accueil, avec *Ajouter à « … »* : il n'est
jamais ajouté sans vous. Ce qui quitte la machine : la demande de la liste des numéros, puis des fichiers PGN des
numéros choisis, rien d'autre. TWIC est gratuit pour un usage personnel ; rien de lui n'est livré avec RookStudio.

### Les mois de Lichess
<!-- en: lichess-months 26060e4f -->

*Depuis une source… › Diffusions Lichess* ajoute un mois des diffusions officielles de Lichess (database.lichess.org,
CC BY-SA 4.0) : sa feuille demande la page des fichiers du site et liste les derniers mois avec leur taille et leurs
parties. Choisissez-en un et la base (*Une nouvelle base, « Diffusions Lichess »* par défaut), puis *Télécharger et
ajouter* : le fichier du mois est téléchargé, avec reprise possible, puis importé, et un rapport donne ses tournois les
plus forts et ses joueurs les mieux classés. Une partie que la base a déjà n'est pas ajoutée deux fois. Les parties
gardent leur source, la page de la diffusion dans leur balise Site : ce que vous en partagez est partagé sous la même
licence. Ce qui quitte la machine : la demande de la page, puis du fichier du mois.

*Depuis une source… › Parties Lichess* lit un mois des parties classées de Lichess (CC0, environ 95 millions de
parties et 30 Go compressés) pendant son téléchargement, et ne garde que les parties qui passent ses filtres : par
défaut, les deux joueurs classés 2400 et plus, sans le bullet (un temps de base plus 40 incréments sous trois minutes).
Seules les parties gardées atteignent le disque, ajoutées par lots à la base choisie, la base restant lisible tout du
long. *Lire un fichier déjà téléchargé…* lit à la place un `lichess_db_standard_rated_*.pgn.zst` du disque. *Annuler*,
une coupure du réseau ou la fermeture du programme garde ce qui a été ajouté, et *Continuer* reprend là où la lecture
s'est arrêtée, avec les mêmes filtres ; les parties relues ne sont pas ajoutées deux fois.

### Un joueur de chess.com
<!-- en: a-chesscom-player d48f28fd -->

*Depuis une source… › chess.com* ajoute les parties d'un joueur depuis l'API publique de chess.com, sans compte : tapez
son nom, et *Chercher* demande les mois où il a joué. Cochez *C'est moi* si ce joueur, c'est vous : ses parties comptent
alors comme les vôtres (voir [Vos noms](#vos-noms)). Choisissez les cadences voulues, bullet, blitz, rapide et par
correspondance (plusieurs jours par coup), et si les variantes que RookStudio sait lire viennent aussi. *Télécharger et
ajouter* demande les parties de chaque mois, un mois à la fois, et les ajoute à la base choisie (*Une nouvelle base,
« chess.com · nom »* par défaut) au fur et à mesure : *Annuler*, ou une coupure du réseau, garde celles qui y sont déjà.
Le rapport compte les parties ajoutées et celles laissées dehors ; celles de bughouse le sont toujours, car chess.com
n'en donne pas les coups. La précision que chess.com a calculée pour une partie, quand il y en a une, est gardée dans
ses étiquettes *WhiteAccuracy* et *BlackAccuracy* ; celle de RookStudio se calcule autrement.

Avec *Suivre* coché, le joueur s'affiche sous la liste des bases, dans *Sources suivies* : un clic sur *Chercher de
nouvelles parties* (ou Ctrl+K, *Nouvelles parties chess.com de …*) ajoute les parties jouées depuis. Les mois pas encore
ajoutés sont demandés, ainsi que le plus récent, que chess.com ne renvoie pas si rien n'a changé. Une partie déjà là
n'est pas ajoutée deux fois. Si vous recochez une cadence plus tard, *Télécharger et ajouter* redemande tous les mois.
Ce qui quitte la machine : le nom du joueur et les demandes de ses mois, à api.chess.com, seulement quand vous cliquez.

### Vos classements chess.com
<!-- en: your-chesscom-ratings afb711a1 -->

Une fois votre pseudo chess.com donné (voir [Vos noms](#vos-noms)), la page Accueil a une carte chess.com. *Afficher mes
classements et mes parties* demande à chess.com vos classements publics et vos parties en cours (voir [Vos parties en
cours sur chess.com](#vos-parties-en-cours-sur-chesscom)), sans compte ; les classements sont ensuite demandés à
l'ouverture de l'Accueil, à dix minutes d'écart au moins, et ce qui a été lu est gardé : quand chess.com est
injoignable, il s'affiche avec sa date.

- **Une tuile par cadence** que vous avez jouée : votre classement, votre nombre de parties, sa courbe des six derniers
  mois et ce qu'il a gagné ou perdu cette semaine ou ce mois-ci. chess.com ne donne pas de courbe : RookStudio la lit
  dans vos parties, dont chacune porte votre classement après elle, une fois qu'elles sont dans une base (*Importer mes
  parties…*, voir [Un joueur de chess.com](#un-joueur-de-chesscom)). Un clic sur une tuile montre ses chiffres.
- **Ses chiffres** : votre meilleur classement avec sa date (*La partie* ouvre cette partie sur la page Échiquier quand
  vous l'avez, sinon sur chess.com), vos gains, nulles et pertes, et le jour de votre dernière partie.
- **Les nouvelles parties** : quand chess.com signale une partie jouée depuis la dernière recherche, *Les ajouter*
  ajoute ce qui est nouveau, comme *Chercher de nouvelles parties* sur la page Bases.
- **Plusieurs comptes** : la carte en montre un à la fois, choisi en tête ; les autres ne sont pas demandés.

*Préparer une partie contre*, dans la même carte, est expliqué dans [Préparer une partie](#préparer-une-partie).

### Vos parties en cours sur chess.com
<!-- en: your-games-in-progress-on-chesscom 1c668cf9 -->

La carte chess.com de l'Accueil commence par vos parties par correspondance en cours là-bas (les parties « daily » de
chess.com), celles où c'est à vous d'abord, selon le temps qui reste pour jouer ; les cinq premières, puis *Toutes*. Une
partie dont le joueur est en vacances n'a pas de limite de temps et le dit, comme une nulle qui vous est proposée. Les
parties de tous vos comptes sont listées, quel que soit celui dont la carte montre les classements.

- *Sur l'Échiquier* ouvre la partie à sa position, avec ses coups ; Ctrl+K, *Partie en cours sur chess.com contre …*,
  aussi. Vous pouvez déplacer les pièces, écrire des notes et essayer des variantes : rien n'en part chez chess.com.
- *chess.com* ouvre sa page dans le navigateur : c'est là que le coup se joue, l'API publique de chess.com n'en accepte
  aucun. À votre retour, la liste est relue.

Tant qu'une partie dure, RookStudio s'en tient aux règles de fair-play de chess.com : le moteur, le cloud, les tables et
l'assistant ne regardent aucune de ses positions, ni avant celle qu'elle a atteinte ni après, et le dossier de votre
adversaire est verrouillé. L'arbre de vos bases, leurs parties de référence et vos livres restent ouverts : chess.com
autorise un explorateur d'ouvertures et des livres dans les parties par correspondance. Sur toute autre partie, tout
marche. Le verrou couvre aussi les parties de variantes.

Les parties sont demandées à l'ouverture de l'Accueil et toutes les dix minutes tant qu'il y en a une : une demande par
compte, avec votre pseudo seulement. La dernière liste est gardée, et le verrou avec elle, quand chess.com est
injoignable ou avant qu'il soit interrogé. Une partie finie quitte la liste ; la carte signale alors de nouvelles
parties à ajouter, que chess.com peut mettre un moment à ranger. chess.com ne signale pas vos parties en direct :
RookStudio ne peut pas verrouiller ses aides pendant qu'elles se jouent, cela vous revient.

### Lumbra's Gigabase
<!-- en: lumbras-gigabase 19d9d71f -->

*Depuis une source… › Lumbra's Gigabase* explique comment l'obtenir : son site vous demande d'accepter sa licence (CC
BY-NC 4.0) et de montrer que vous n'êtes pas un robot, ce que RookStudio ne fait pas pour vous. *Ouvrir son site*
l'ouvre dans votre navigateur ; une fois le fichier téléchargé, *Importer le fichier téléchargé…* l'importe tel quel.
Une archive .7z (LZMA ou LZMA2) est lue pendant sa décompression : ses fichiers PGN l'un après l'autre, ses autres
fichiers passés, rien n'étant écrit sur le disque que les parties. N'importe quel .7z de fichiers PGN peut être
importé, ou déposé sur la page, de la même façon.

### Maintenance
<!-- en: maintenance 25e01f30 -->

Le ⋯ d'une base, à côté de ses boutons sur la page Bases, ou un clic droit sur elle dans la liste, ouvre sa maintenance
à la place de la page, en quatre parties : *Parties en double*, *Noms des joueurs*, *Ce que disent les parties*,
*Vérifier et compacter* ; Échap revient. Ctrl+K a *Parties en double*, *Noms des joueurs*, *Liste de classement
FIDE*, *Liste FIDE* (la liste parcourue), *Remplir l'ECO et l'ouverture…*, *Vérifier la base* et *Compacter la base*.
Chaque tâche longue tourne en arrière-plan à basse priorité, avec sa progression et *Annuler*, la base
restant lisible tout du long : un tournoi à côté ne perd pas de temps. Ctrl+Z annule la dernière fusion, les derniers
joueurs réunis, ou les parties endommagées mises de côté. Une base dans laquelle un autre programme écrit est ouverte en
lecture seule : sa maintenance attend que ce programme la libère. La page Accueil ne parle de la maintenance que
lorsqu'elle trouve quelque chose : des doublons après un import, des parties endommagées trouvées par une vérification
ou à l'ouverture d'une base.

### Parties en double
<!-- en: duplicate-games f3c8990b -->

La même partie peut venir deux fois de deux sources, ses en-têtes écrits autrement : une ronde suivie sur Lichess,
puis le numéro de TWIC du lundi. L'import écarte une partie que la base a exactement (mêmes balises et mêmes coups),
pas celles-ci. *Parties en double* les trouve : les mêmes joueurs (lus dans la table des noms ; sinon leurs noms de
famille et l'initiale de leur prénom), la même année, des rondes et des dates qui ne diffèrent pas, et les mêmes coups,
ou les coups de l'une au début de ceux de l'autre, inachevée (une diffusion écourtée). Une partie demande au moins dix
coups pour être reconnue (vingt quand son jour n'est pas connu) ; deux parties avec chacune une adresse à elle (celles
de Lichess) sont deux parties.

Il les compte par genre : les mêmes coups avec d'autres en-têtes ; l'une plus courte, une diffusion écourtée ; des
résultats qui diffèrent, laissés à vous. *Tout fusionner* (Entrée) fusionne les deux premiers genres : chaque groupe
devient une seule partie avec le plus complet de chaque champ (un nom en entier plutôt qu'une initiale, l'événement le
plus long, la ronde qui en dit le plus, « 9.2 » plutôt que « 9 », une date qui en sait plus, les classements, le code
ECO, les identifiants FIDE, les coups les plus longs avec leurs commentaires, les pendules et les évaluations, un
résultat plutôt qu'aucun), les autres parties marquées supprimées. Un clic sur un groupe le compare champ par champ,
chaque source dans une colonne et la partie fusionnée à côté : un clic sur une case prend ce champ de cette source ;
puis *Fusionner* (Entrée), *Garder les deux* (deux parties, plus jamais proposées) ou *Groupe suivant* (↓). La partie
fusionnée garde le numéro de la plus ancienne ; son étiquette *MergedFrom* dit d'où vient chaque champ, et l'adresse
d'une diffusion écartée au profit d'un lieu reste comme son *GameURL*. Ctrl+Z rétablit les autres parties. *Voir dans
la liste* montre les doublons dans la liste des parties, où *Tout afficher* montre de nouveau toutes les parties.

À la fin d'un import, les parties déjà là, venues d'une autre source, sont signalées dans son rapport, avec *Les
fusionner* : elles ne sont jamais fusionnées sans votre clic. Les rapports des sources (*Depuis une source…*) les
signalent aussi.

### Noms des joueurs
<!-- en: players-names 6b9a8fcb -->

Un même joueur s'écrit souvent de plusieurs façons : « Lindqvist, Erik », « Lindqvist,E », « Erik Lindqvist ». *Noms
des joueurs* réunit les graphies d'un joueur dans la table des noms de la base. Les parties ne changent pas, mais la
liste des parties montre le nom du joueur, et son filtre rapide, sa recherche et ses tris, les parties de référence de
l'arbre d'ouvertures, les rapports des sources et les dossiers des joueurs le lisent. Trois nombres disent ce qui peut
être fait :

- réunis d'emblée : les parties donnent l'identifiant FIDE du joueur (les diffusions de Lichess le font), ou la liste
  de classement FIDE a un seul joueur de ce nom, ou de ce nom tel qu'un autre alphabet l'écrit (« Kowalenko » pour
  « Kovalenko ») avec des classements proches de ceux des parties ; *Réunir les …* (Entrée) le fait ;
- à confirmer : plusieurs joueurs de la liste ont ce nom. Celui dont le classement est le plus proche de celui des
  parties est proposé en premier ; ↑ ↓ choisissent parmi eux ou *Aucun d'eux*, et Entrée garde le choix et passe au
  suivant ;
- gardés tels quels : un joueur absent de la liste, un nom d'un seul mot (celui d'un compte), ou aucune liste prise ;
  deux graphies d'un même nom et prénom se réunissent à la main, avec un clic droit et *Réunir*.

Un joueur rapproché de la liste garde dans la table son identifiant FIDE, sa fédération, son titre, son année de
naissance et ses classements, même une fois la liste retirée. Ctrl+Z annule. La table fait partie de la base : elle va
avec son dossier. Les parties d'un import ultérieur rejoignent leurs joueurs d'elles-mêmes quand elles donnent
l'identifiant FIDE d'un joueur ou écrivent son nom en entier ; une autre graphie attend cette page.

### Ce que disent les parties
<!-- en: what-the-games-say d2b9ed3e -->

*Ce que disent les parties* lit chaque partie en arrière-plan et regroupe ce qui ne tient pas ensemble. Un résultat que
la position finale contredit : un mat ou un pat sur l'échiquier avec un autre résultat (une correction sûre, cochée),
ou un camp avec cinq pions de matériel d'avance, ou plus, et le résultat contre lui (une perte au temps ou une faute de
frappe : devinée). Une date que le mois n'a pas (le 31 avril). Un joueur deux fois dans une même ronde d'un événement
(signalé, sans correction). Un classement à plus de 300 points de la médiane des parties du joueur du même mois (quatre
au moins). Une correction devinée n'est jamais cochée d'elle-même ; le numéro de chaque ligne ouvre la partie seule.
*Appliquer les … corrections cochées* les écrit en arrière-plan, Ctrl+Z les annulant ; *Copier le rapport* met les
constats dans le presse-papiers.

### L'ECO et l'ouverture remplis
<!-- en: the-eco-and-the-opening-filled-in 0cf6583d -->

*Ce que disent les parties* a une carte à elle, *L'ECO et le nom de l'ouverture remplis*. *Remplir l'ECO et
l'ouverture…* (aussi dans Ctrl+K) trouve en arrière-plan les parties sans code ECO ou sans nom d'ouverture, et nomme
chacune d'après ses positions avec la table des ouvertures de Lichess (CC0) : la dernière position nommée parmi ses 40
premiers demi-coups, quel que soit l'ordre de coups qui l'a atteinte. Rien n'est écrit avant son aperçu : les parties
qui n'en ont pas, celles trouvées, quelques-unes telles qu'elles se liront (*Partie 12 : B90 · Sicilian Defense: Najdorf
Variation*), et celles laissées de côté, avec moins de quatre coups, depuis une position mise en place, ou n'atteignant
aucune position nommée. *Écrire dans les en-têtes · Entrée* n'écrit que ce qui manque à chaque partie (une partie qui a
son code ECO ne reçoit que son nom), en arrière-plan avec sa progression et *Annuler* ; une version de la base est
gardée avant (voir [Sauvegardes et versions](#sauvegardes-et-versions)), et Ctrl+Z annule tout d'un coup. *Annuler ·
Échap* quitte sans rien écrire.

### La liste de classement FIDE
<!-- en: fides-rating-list deda0ea2 -->

La FIDE publie sa liste de classement chaque mois, environ deux millions de joueurs : leurs identifiants FIDE, noms,
fédérations, titres, classements et années de naissance. RookStudio ne la livre pas, puisque la FIDE ne lui donne
aucune licence. *Télécharger*, dans la partie *Noms des joueurs*, demande à ratings.fide.com sa liste combinée (un zip
d'environ 43 Mo) et la lit dans votre profil (environ 90 Mo), où elle reste, jamais envoyée nulle part ; *Un fichier
déjà téléchargé…* en lit un que vous avez. Un téléchargement interrompu reprend où il s'est arrêté (*Reprendre*). Chaque
mois ensuite, la page Accueil dit qu'une nouvelle liste est parue, avec *La télécharger* : elle n'est jamais prise sans
votre clic. *Chercher une liste plus récente* redemande ; *La retirer* retire la liste de votre profil, les joueurs
réunis restant tels quels. Une liste dont les colonnes ont changé est refusée, la précédente restant en service, avec
*Le signaler*. Quand une nouvelle liste remplace celle gardée, celle remplacée est gardée en abrégé (environ 5 Mo)
pour les variations d'un mois, et les historiques de classement des fiches FIDE prennent le mois de la nouvelle liste
(voir [Parcourir la liste FIDE](#parcourir-la-liste-fide) et [La photo d'un joueur et son historique
FIDE](#la-photo-dun-joueur-et-son-historique-fide)). *Parcourir* montre ses joueurs classés. Ce qui quitte la machine :
la demande du fichier, quand vous le téléchargez.

### Parcourir la liste FIDE
<!-- en: fides-list-browsed 811931a9 -->

*Parcourir*, à côté de la liste de classement FIDE dans la partie *Noms des joueurs* de la maintenance (ou Ctrl+K *Liste
FIDE*), montre la liste à la place de la page, Échap revenant en arrière (voir [La liste de classement
FIDE](#la-liste-de-classement-fide)) : *Liste de classement FIDE (novembre 2026)*, ses joueurs actifs classés à la
cadence choisie, le plus haut d'abord. Les pastilles choisissent qui :

- votre fédération, ou *Toutes les fédérations* : la vôtre est celle choisie avec ▾ (gardée dans votre profil), sinon
  celle de vos noms (*Réglages › Vos noms*) quand la liste a un seul joueur de ce nom ; quand aucune n'est connue, la
  pastille indique *Votre fédération…* et ouvre la liste des fédérations ;
- *Femmes* ;
- *Juniors (20 ans et moins)*, *Seniors (50 ans et plus)*, *Seniors (65 ans et plus)*, selon la règle de la FIDE sur
  l'année de naissance : l'année de la liste moins l'année de naissance ;
- *Les plus fortes hausses* : la variation depuis le mois précédent, ceux qui n'étaient pas classés alors étant écartés.

Le menu de la cadence classe *Standard*, *Rapide* ou *Blitz*. Les colonnes : *Rang*, *Nom*, *Titre*, *Naissance*, les
trois classements (la cadence classée en entier, les autres grisés, *–* aucun) et *Mois*, la variation depuis la liste
précédente à la cadence classée (la mention *nouveau* pour un joueur qui n'était pas classé alors, *–* tant qu'aucun
mois précédent n'est gardé). Le mois précédent est gardé en abrégé (environ 5 Mo, les classements de chaque joueur
classé) quand la prochaine liste que vous téléchargez remplace celle-ci : *Mois* et les hausses viennent alors. Les
lignes de chaque pastille se font en arrière-plan, en quelques centièmes de seconde pour les 800 000 joueurs classés de
la FIDE.

↑ ↓, Page préc., Page suiv., Origine et Fin parcourent les lignes. **Entrée** ouvre la fiche FIDE du joueur d'après la
liste, sans rien demander (sa photo et son historique se demandent ensuite comme sur toute fiche, voir [La photo d'un
joueur et son historique FIDE](#la-photo-dun-joueur-et-son-historique-fide)) ; **D** ouvre son dossier quand vos bases
ont de ses parties : par son identifiant FIDE dans une table des noms, par son nom tel que la liste l'écrit, ou par un
nom pour lequel sa fiche FIDE a été confirmée. **Ctrl+F** cherche un nom, sans tenir compte des majuscules ni des
accents ; Échap le vide, puis quitte. Rien ne quitte la machine.

### Vérifier et compacter
<!-- en: checking-and-compacting d17eb6df -->

*Vérifier* (Entrée, ou Ctrl+K *Vérifier la base*) relit chaque segment de la base depuis le disque et rejoue chaque
partie : sa signature et sa clé (une empreinte de ses en-têtes et de ses coups) sont refaites et comparées à celles
enregistrées, et une partie qui se lit autrement qu'elle a été écrite est endommagée. Il dit *Saine*, ou les parties
endommagées et les fichiers d'où elles ont été importées : *Garder ce qui peut être lu* les met de côté (supprimées ;
Ctrl+Z les rétablit), et *Importer à nouveau leur fichier* les fait revenir depuis leur fichier quand il est encore là.
L'arbre d'ouvertures est comparé aux parties aussi.

Un segment dont les fichiers ne se lisent plus à l'ouverture de la base (tronqués, manquants ou modifiés pendant que
RookStudio était fermé : une erreur de disque, une copie à moitié faite, un outil de synchronisation) n'empêche pas la
base de s'ouvrir. Ses autres segments fonctionnent : la liste, l'arbre d'ouvertures et les recherches lisent leurs
parties, et les parties du segment endommagé gardent leurs numéros. La page Accueil et la page Bases le signalent, avec
*Les voir*, et *Vérifier et compacter* le dit aussitôt : le segment, combien de parties ne peuvent pas être lues, et les
fichiers d'où elles ont été importées. *Garder ce qui peut être lu* réécrit ce segment, ses parties mises de côté
(supprimées, leurs numéros gardés). Les joueurs, événements et lieux importés pour la première fois avec lui sont gardés
quand sa liste de noms se lit encore ; sinon les autres parties qui les utilisent montrent « ? » à leur place. Ses
fichiers endommagés restent jusqu'à la fermeture de RookStudio : d'ici là, *Annuler* (ou Ctrl+Z) les remet en place,
tant que rien d'autre n'est écrit dans la base. *Importer à nouveau leur fichier* fait revenir ses parties depuis leur
fichier quand il est encore là. Le compactage attend qu'un tel segment soit traité, et une base ouverte en lecture seule
n'est jamais modifiée.

Les parties supprimées ou remplacées, fusions comprises, gardent leur place dans les fichiers. *Compacter* réécrit sans
elles les segments qui les contiennent : chaque partie garde son numéro (une partie supprimée ses seuls en-têtes), et
l'arbre d'ouvertures reste valide. Les anciens fichiers sont gardés jusqu'à la fermeture de RookStudio : *Annuler le
compactage* les remet en place d'ici là, et la place est rendue à la fermeture. Les imports et les enregistrements dans
la base attendent pendant le compactage ; la liste, l'arbre et les recherches fonctionnent. Quand le disque n'a pas
assez de place pour la copie, *Compacter segment par segment* ne demande que la place d'un segment, mais ne peut pas
être annulé.

## La page Ouvertures
<!-- en: the-openings-page 2a41e6b8 -->

Vos répertoires : chacun un fichier PGN du profil (une partie et ses variantes, pour les Blancs ou pour les Noirs), que
la page Échiquier ouvre et modifie comme une partie (*Ouvrir son fichier sur l'échiquier*), et qu'*Imprimer…* imprime
(voir [Exporter et imprimer](#exporter-et-imprimer)). L'un d'eux est actif :
l'étoile de l'onglet Arbre y ajoute le coup affiché, ou l'en retire, quel que soit le camp au trait ; la première
étoile crée un répertoire quand il n'y en a aucun. *Nouveau répertoire…* en crée un de quatre façons (voir [Un nouveau
répertoire](#un-nouveau-répertoire)).

La **couverture** du répertoire actif, dans son onglet *Couverture*, se mesure sur vos bases dont l'arbre d'ouvertures
est construit (*Mesurée sur* : un bouton pour chacune, un clic la retire ou la remet), en arrière-plan : la part des
parties le long du répertoire qui trouvent une réponse jusqu'au bout de ses lignes, ou jusqu'au coup 10 ou 15. Ses
**lacunes** suivent, les plus fréquentes d'abord : un coup de l'adversaire joué assez souvent sans votre réponse, ou une
ligne qui se termine sur un coup de l'adversaire. Un clic montre la position, avec l'arbre à côté ; le bouton droit
propose aussi son rapport d'ouverture (voir [Le rapport d'ouverture](#le-rapport-douverture)).

### Un nouveau répertoire
<!-- en: a-new-repertoire 631f2fe0 -->

*Nouveau répertoire…*, en haut à droite de la page Ouvertures (Ctrl+K : *Nouveau répertoire…*), ouvre une feuille à la
place de la page, avec quatre façons d'en créer un : *Proposé d'après vos bases*, *Lu dans vos parties*, *Un répertoire
tout fait* et *Vide, comme avant*. Échap revient à la page. *Le créer* (Entrée) crée le répertoire sous le nom affiché,
que vous pouvez changer : il devient le répertoire actif, et la page le montre aussitôt dans son onglet *Couverture*,
avec sa couverture et ses lacunes. *Annuler* sous le titre de la page, ou Ctrl+Z, le retire et supprime son fichier.
Ctrl+K a aussi *Nouveau répertoire : proposé d'après mes bases*, *… lu dans mes parties* et *… un tout fait*.

**Proposé d'après vos bases.** Choisissez le camp ; ses premiers coups (le choix du style, ou 1.e4, 1.d4, 1.c4, 1.Nf3 ;
avec les Noirs, contre tout ou contre un premier coup) ; le style ; *Jusqu'au coup*, votre dernier coup (8 par défaut) ;
et *Au moins … parties par coup* (200 par défaut). RookStudio suit les arbres d'ouvertures des bases sous *Mesurée sur*,
les mêmes boutons que ceux de la couverture. Partout où votre adversaire joue, chaque réponse jouée dans 5 % des parties
ou plus reçoit une réponse ; partout où vous jouez, un coup est choisi parmi ceux joués dans assez de parties, selon la
règle du style :

- *Solide* : parmi la moitié de ces coups dont les parties sont les moins décisives (le moins gagnées par l'un ou
  l'autre camp), celui qui marque le plus ;
- *Tranchant* : parmi la moitié dont les parties sont les plus décisives, celui qui marque le plus ;
- *Lignes principales* : le plus joué, sauf s'il marque 4 points ou plus de moins que le meilleur d'entre eux : alors
  le plus joué suivant qui ne le fait pas ;
- *Lignes secondaires* : celui qui marque le plus parmi ceux joués dans 2 à 20 % des parties de la position ; s'il n'y
  en a pas, la règle des lignes principales.

Un score est celui de votre camp : une victoire compte 1, une nulle ½. Là où aucun de vos coups n'est joué dans assez de
parties, le plus joué, s'il a 10 parties ou plus, termine la ligne : ainsi chaque ligne se termine sur un coup à vous, la
couverture au bout des lignes est élevée, et *Coup 10* ou *Coup 15* montre ce qu'il y a au-delà. Une réponse après
laquelle aucun de vos coups n'a même 10 parties est une lacune : la ligne se termine sur elle, et la page la liste avec
les autres lacunes. Une position qu'atteint un autre ordre de coups ne reçoit qu'une réponse. L'aperçu donne vos coups
ligne par ligne, chacun avec ses parties, son score et la raison de son choix (*le plus joué ; Nc3 marque 52 %*, ou *le
plus joué, dans 37 parties (moins de 200) : la ligne s'arrête ici*) ; au-dessus, les positions, les lignes qui se
terminent sur un coup de moins de parties, et les lacunes, qui sont en orange. Un clic sur une ligne de l'aperçu la
montre sur l'Échiquier, l'arbre à côté. *Maîtres (Lichess)* ajoute les parties de maîtres de l'explorateur de Lichess
quand votre compte Lichess est associé : une requête par position, avec son FEN et votre jeton, rien de vos bases. Les
réponses sont gardées le temps de la session ; quand Lichess demande une pause, le reste de la proposition se fait sans
elles.

**Lu dans vos parties.** Un bouton pour chaque base qui contient des parties que vous avez jouées sous vos noms
(Réglages › Vos noms), avec leur nombre ; les parties où les deux joueurs sont vous sont laissées de côté, et aucun
arbre d'ouvertures n'est nécessaire. Choisissez le camp, *Jusqu'au coup* et *Au moins … de vos parties à une position*
(5 par défaut). À chaque position, votre coup le plus joué ; un autre que vous jouez dans un quart de vos parties là est
gardé en variante ; les coups de vos adversaires rencontrés dans 5 % de vos parties là sont suivis. Rien n'est
inventé : une position que vos parties n'atteignent pas assez souvent reste une lacune. L'aperçu donne les coups que
vous avez joués, combien de fois et votre score ; les positions où vous hésitez (aucun coup avec les trois quarts de vos
parties) sont en orange, *à trancher*.

**Un répertoire tout fait.** Six répertoires écrits pour RookStudio à partir des ouvertures nommées de Lichess et
gardés dans le programme : Blancs et Noirs, pour un débutant (jusqu'au coup 6 ou 7), un joueur de club (jusqu'au
coup 10) et un joueur de tournoi (jusqu'au coup 14). Chaque carte dit ce qu'il joue et sa taille ; les flèches en
choisissent un. *L'adopter* (Entrée, ou un double clic) en fait une copie à vous, que vous modifiez comme n'importe quel
répertoire. Leurs coups portent les noms des ouvertures en commentaires, que l'entraînement montre après une bonne
réponse.

**Vide, comme avant.** Un nom et un camp ; les coups viennent de l'étoile de l'onglet Arbre, du rapport d'ouverture et
du catalogue (*Au répertoire*).

### L'arbre du répertoire et les coups importants
<!-- en: the-repertoires-tree-and-important-moves 6a946da2 -->

Le répertoire choisi a quatre onglets : *Arbre*, *Couverture* (sa couverture et ses lacunes, ci-dessus),
*Entraînement* (la carte *Entraînement*, voir [S'entraîner sur un répertoire](#sentraîner-sur-un-répertoire)) et *Dans
vos lignes* (voir [Dans vos lignes, et les positions suivies](#dans-vos-lignes-et-les-positions-suivies)). Ctrl+Page
suiv. et Ctrl+Page préc. passent de l'un à l'autre.

L'onglet **Arbre** montre les lignes du répertoire dans un tableau, *Ligne · votre coup en dernier*. Chaque ligne du
tableau va d'une position où votre adversaire a plusieurs réponses prêtes, le long des coups qui se suivent seuls, et se
termine sur votre coup : « 4.e5 c5 5.a3 Bxc3+ 6.bxc3 Ne7 ». Les lignes de ces réponses sont en dessous, en retrait. Là
où vous avez vous-même deux coups prêts, chacun a sa ligne, avec les mêmes coups avant lui. Une ligne qui arrive à une
position que l'arbre montre ailleurs, par un autre ordre de coups, dit où sa branche continue (*→ comme 3.exd5 exd5
4.Nf3*) ; une ligne qui se termine sur le coup de votre adversaire est en orange (*aucun coup à vous*). *Positions*
compte vos positions dans la branche, chacune une fois ; *Entraînement* dit ce qu'elle a à revoir aujourd'hui (*2 à
réviser*), jamais travaillé (*3 nouveaux*), ou *à jour*.

- **↑ ↓** : choisir une ligne ; **← →** replier et déplier sa branche.
- **Entrée**, ou un double clic : la ligne sur la page Échiquier, l'arbre à côté.
- **I**, ou l'étoile de la ligne : votre coup marqué comme important, ou plus. Ctrl+Z reprend la marque.

Un **coup important** revient plus souvent dans l'entraînement : sa position est programmée pour 95 % de chances de s'en
souvenir au lieu de 90 %, et une erreur dessus le redemande le jour même, deux heures après que vous l'avez de nouveau
réussi dans la séance. La marque est écrite dans le PGN du répertoire comme une commande du commentaire du coup,
`[%imp]`, que les autres programmes ignorent et que RookStudio relit. L'étoile d'une ligne marque son dernier coup à
vous ; un coup avant lui marqué comme important a un ★ après lui. Sur la page Échiquier, Ctrl+K *Marquer mon coup comme
important* marque le coup qui mène à la position affichée quand il est à vous dans le répertoire actif (*Mon coup n'est
plus important* retire la marque).

**S'entraîner à partir d'ici**, à côté de l'arbre (en dessous dans une fenêtre étroite, et dans l'onglet
*Entraînement*), entraîne à partir de la ligne choisie :

- *Cette variante, 5 fois* : vos coups le long de la variante qui passe par la ligne, le premier choix de votre
  répertoire là où votre adversaire a plusieurs réponses, cinq fois d'affilée (*Fois* le change) ;
- *Toute la branche, une fois* : chacune de vos positions dans la branche, une fois ;
- *Ses coups importants d'abord* : de même, ceux qui ont une étoile d'abord.

*Commencer · Entrée · 25 questions* le lance sur la page Échiquier comme une séance de l'entraînement du répertoire :
votre coup demandé, les coups de votre adversaire joués le long de l'arbre, Alt+H un indice, Espace « Je ne sais pas ».
Ses réponses comptent dans la répétition espacée comme les autres. Tab donne les touches au panneau (↑ ↓ la façon, ← →
le nombre de fois, Entrée commence), Échap les rend à l'arbre ; un cadre bleu montre quelle partie les a.

Depuis la page Échiquier, Ctrl+K *S'entraîner sur la ligne à partir d'ici* sur une position d'un de vos répertoires
ouvre son arbre là, *Cette variante, 5 fois* prêt : Entrée le lance (*S'entraîner sur toute la branche à partir d'ici*
et *S'entraîner d'abord sur les coups importants, à partir d'ici* choisissent les autres façons). Après que l'étoile de
l'onglet Arbre a ajouté un coup, *S'entraîner à partir d'ici* à côté de son *Annuler* fait de même.

### Une partie dans le répertoire
<!-- en: a-game-into-the-repertoire c3151ba8 -->

**Alt+R** sur la page Échiquier met la partie affichée dans un répertoire, dans un panneau au-dessus des onglets.
*Répertoire* est celui où elle va : l'actif, ou votre premier répertoire du camp que vous avez joué dans la partie
(Réglages › *Vos noms*), ou *Un nouveau répertoire pour les Blancs* ou *pour les Noirs*. *jusqu'à* est son dernier
coup : d'abord le coup où la partie quitte la théorie de vos bases, le premier coup joué dans moins de 10 parties de
leurs arbres d'ouvertures (les bases sous *Mesurée sur*, comme pour la couverture) ; sans arbre, le coup 10. **−** et
**+**, les boutons ou les touches, retirent un coup ou en ajoutent un.

L'*Aperçu* dit ce qu'elle ajoute avant que rien ne change : « 6…cxd4 7.cxd4 Nh6 8.Nc3 : 4 positions de plus, vos coups
6…cxd4 et 7…Nh6, 2 réponses préparées ». Les coups du camp du répertoire deviennent les vôtres ; ceux de votre
adversaire, des réponses que vous préparez, à côté de celles que vous avez. Là où votre répertoire a déjà un autre coup
à vous, le vôtre reste : le coup de la partie et ceux d'après ne sont pas pris, et l'aperçu le dit en orange (« À
7…Nge7, vous jouez 7…Nh6 »). Une ligne qui se termine sur le coup de votre adversaire est une lacune, et l'aperçu le dit
aussi.

*Ajouter · Entrée* l'ajoute au PGN du répertoire, chaque coup là où vos lignes atteignent sa position, quel que soit
l'ordre de coups. **Ctrl+Z**, ou *Annuler*, la reprend tant que le panneau est affiché (un répertoire créé pour elle est
retiré) ; **Échap** ferme le panneau. Le bouton droit sur un coup de la notation, *Au répertoire jusqu'ici*, l'ouvre
jusqu'à ce coup ; Ctrl+K *Ajouter la partie au répertoire* aussi. Seule une partie depuis la position initiale va dans
un répertoire.

### S'entraîner sur un répertoire
<!-- en: training-a-repertoire d0980d59 -->

Chaque position d'un répertoire où c'est à vous de jouer, et où le répertoire a votre coup, est une position à
travailler. RookStudio vous les redemande encore et encore, à intervalles plus longs chaque fois que vous les savez,
avec FSRS, la répétition espacée qu'utilise Anki : une position bien répondue revient dans quelques jours, puis dans
quelques semaines ; une position que vous manquez revient plus tard dans la séance, puis le lendemain (un coup
important, le jour même).

La carte **Entraînement**, dans l'onglet *Entraînement* d'un répertoire sur la page Ouvertures, compte les positions à
revoir aujourd'hui, les nouvelles du jour, et celles que vous savez, à revoir plus tard. *Commencer · N positions*
(Entrée) demande les positions à revoir, puis les nouvelles du jour ; *Seulement les nouvelles* ne demande que les
nouvelles. Les nouvelles positions viennent dans l'ordre où vos bases les rencontrent le plus, les plus jouées d'abord,
20 par jour au plus (le bouton à côté, *20 par jour*, le change). En dessous : ce qui revient demain, d'ici trois jours
et d'ici une semaine. *S'entraîner à partir d'ici*, sous la carte, entraîne une variante ou une branche de l'arbre du
répertoire (voir [L'arbre du répertoire et les coups importants](#larbre-du-répertoire-et-les-coups-importants)).

Une séance prend la page Échiquier, dont la colonne devient celle de l'entraînement ; la partie qui était sur
l'échiquier attend parmi les parties récentes et revient après. RookStudio joue les coups de votre adversaire en suivant
le répertoire jusqu'à chaque position, les coups que vos bases jouent le plus d'abord là où le répertoire en a
plusieurs. Jouez votre coup sur l'échiquier, ou tapez-le (ses lettres, puis Entrée). Pendant la question, l'arbre, les
moteurs et vos notes sont masqués ; ils reviennent avec la réponse.

- **Alt+H** : l'indice suivant (voir [Les indices, échelon par échelon](#les-indices-échelon-par-échelon)) : le
  moment (combien de coups le répertoire a ici), l'idée, la pièce cerclée de bleu, le coup (H seul commence un coup du
  pion h).
- **Espace** : « Je ne sais pas », et le coup est montré.
- **Échap** : arrêter. Ce qui a été répondu est gardé ; la séance suivante continue avec ce qui reste à revoir.

Chaque réponse est notée d'elle-même, sans bouton à presser : juste du premier coup, *correct* ; juste après le moment,
l'idée ou la pièce d'un indice, ou après plus de 20 secondes, *difficile* ; juste après que le coup a été montré,
fausse, ou « Je ne sais pas », *à revoir*. Une bonne réponse montre le commentaire du répertoire sur le coup et quand la
position reviendra ; la suivante vient sur Entrée, ou d'elle-même après une seconde (le *…* à côté le change, et la
souris sur la réponse la retient). Une mauvaise réponse montre le coup de votre répertoire sur ses cases, en vert :
*Réessayer* (Entrée) le redemande ; *Voir l'arbre ici* montre la position avec l'onglet Arbre ; *Ajouter … au
répertoire* fait du coup que vous avez joué une seconde réponse acceptée là (Ctrl+Z la retire).

À la fin : les comptes, les coups que vous avez manqués (un clic montre la position, avec le coup de votre répertoire)
et *Réviser maintenant les … positions manquées*.

Les révisions sont gardées dans le profil à côté du répertoire (`Najdorf.training.json`, et `Najdorf.reviews.jsonl`,
une ligne par réponse) : son PGN ne change pas. Un coup modifié dans le répertoire rend sa position de nouveau
nouvelle. Rien ne quitte la machine. Les positions à revoir comptent dans la révision du jour avec les autres types
(voir [La révision du jour](#la-révision-du-jour)) ; Ctrl+K *S'entraîner sur le répertoire* aussi. Pendant qu'une de
vos parties se joue en direct sur Lichess, l'entraînement attend ; les positions sur la ligne d'une de vos parties par
correspondance sont laissées de côté jusqu'à ce qu'elle se termine.

### Dans vos lignes, et les positions suivies
<!-- en: in-your-lines-and-followed-positions e76e07aa -->

L'onglet *Dans vos lignes* d'un répertoire, à côté d'*Arbre*, *Couverture* et *Entraînement*, liste les parties
arrivées depuis votre dernière visite qui sont passées par vos lignes, c'est-à-dire qui y ont joué un de vos coups : une
base importée, vos parties Lichess, une ronde gardée dans *Diffusions*. Son libellé les compte. Elles sont groupées
selon la ligne de l'arbre où elles quittent vos lignes, avec *Parties* et *Où elles la quittent* :

- *une lacune*, en orange : un coup de votre adversaire auquel vous n'avez pas de réponse, ou après lequel votre ligne
  se termine sans votre coup ;
- *préparé* : le coup de votre adversaire était dans vos lignes, et le joueur de votre camp dans la partie est ensuite
  parti ailleurs ;
- *dans vos lignes jusqu'au bout* : les parties ont suivi la ligne jusqu'à sa fin ; *jusqu'à son dernier coup* : elles
  s'y sont terminées.

Les boutons choisissent la source : *Toutes*, chaque base qui a de nouvelles parties, et *Direct*, les parties des
rondes diffusées que vous suivez, à mesure qu'elles se jouent. Un clic sur une ligne ouvre ses parties dans la liste de
leur base ; un clic sur *Où elles la quittent* montre la position sur l'Échiquier, avec l'Arbre. Les parties sont
mesurées en arrière-plan après chaque import, sans aucun réseau ; *Annuler* arrête une longue mesure. Une visite de deux
secondes ou plus marque les parties comme vues ; *Remontrer les dernières* montre celles depuis la visite d'avant. Une
base qu'aucune visite n'a vue compte comme nouvelle quand elle a été importée dans les deux dernières semaines.

**Les positions suivies.** La cloche de l'onglet Arbre de la page Échiquier, ou Ctrl+K *Suivre cette position*, suit la
position affichée ; son bouton droit, ou *Chaque position de …* sur l'onglet, suit tout un répertoire. Quand une partie
d'une ronde diffusée que vous suivez atteint une position suivie, ou quitte les lignes d'un répertoire que vous suivez,
un avis dans le coin de la fenêtre le dit (« Lindqvist – Rossi vient de jouer 6.Be2, une position que vous suivez
(Ronde 4) ») : *Le voir* ouvre la partie sur l'Échiquier à ce coup, suivie en direct ; avec *Plus tard*, la mosaïque des
diffusions garde la partie marquée d'une cloche. Seuls les coups des rondes que vous suivez sont lus : rien de plus
n'est demandé à Lichess. Pendant une de vos parties en direct sur Lichess, les avis attendent sa fin, et aucun n'est
donné sur la position d'une de vos parties en cours (fair-play).

### Études de théorie
<!-- en: theory-studies 8ba97ca4 -->

La section **Théorie** de la page Ouvertures (à côté de *Répertoires*, sur la ligne de son titre) contient vos études
de théorie : des fichiers PGN annotés, vos analyses ou un livre en PGN, et des études Lichess. Leurs notes s'affichent
dans l'onglet Arbre de la page Échiquier, à chaque position qu'elles commentent, quel que soit l'ordre de coups qui y
mène.

*Ajouter un PGN…*, ou un PGN déposé sur la page, ajoute un fichier : RookStudio le lit là où il est, en arrière-plan,
et le relit de lui-même quand il change sur le disque. La théorie n'y écrit jamais, et rien ne quitte la machine.
*Depuis une étude Lichess…* ajoute une de vos études Lichess lues sur cette machine (voir [Vos études
Lichess](#vos-études-lichess)) : sa copie dans votre profil est lue, et relue avec l'étude.

Ce qui devient une note : chaque position annotée du fichier, variantes comprises, avec les commentaires avant et
après le coup, ses symboles (!, ?!, ±…), une évaluation écrite (`[%eval]`), et ses flèches et ses cases ; le
commentaire d'une partie avant son premier coup est une note sur son début. Les commentaires de l'assistant n'en sont
pas (voir [Les commentaires de l'assistant](#les-commentaires-de-lassistant)) : ils portent sur le coup d'une partie,
et l'assistant commente n'importe quelle position sur demande. Les commentaires de vos répertoires s'affichent de la
même façon, sous leurs noms (*Les commentaires de vos répertoires aussi*, sous la liste).

Chaque étude montre ses chiffres : les positions annotées, les commentaires, les symboles et les évaluations.
*Montrer ses notes dans l'arbre* (activé par défaut) les masque, ou les montre de nouveau. *L'ouvrir sur l'Échiquier*
(Entrée, ou un double clic dans la liste) y ouvre ses parties en copie : Ctrl+S enregistre une partie ailleurs, et le
fichier reste tel que son auteur l'écrit. *La retirer de la théorie* (Suppr) laisse le fichier où il est, et
*Annuler* la remet. Un fichier déplacé le dit, avec *Le retrouver…*.

Dans l'**onglet Arbre**, la colonne *Théorie* marque les coups que commentent vos études : leurs symboles, et combien
de notes en disent plus qu'un symbole. Sous les coups, **Ce que disent vos études** liste les notes de la position
affichée : la source de chacune, où elle est (*après 7.f4*, *sur 7…Db6*, ou *trouvée par transposition* avec ses
propres coups quand ils atteignent la position dans un autre ordre), son texte, et sa ligne, qu'un clic ouvre sur
l'Échiquier à son coup. La souris sur une note portant sur un coup montre ce coup comme la flèche de l'arbre ; sur une
note portant sur la position, ses flèches et ses cases sur l'échiquier. Dans l'onglet **Notation**, *Théorie · 3*
au-dessus des coups dit combien de notes a la position, et mène à l'onglet Arbre (Alt+3). Pendant qu'une de vos
parties se joue en direct sur Lichess, les notes sont masquées avec l'arbre.

### Le catalogue des ouvertures
<!-- en: the-openings-catalogue 72f9fd45 -->

La section **Catalogue** de la page Ouvertures (à côté de *Répertoires* et *Théorie*, sur la ligne de son titre ; Ctrl+K
*Le catalogue des ouvertures*) liste les 3 865 ouvertures que nomme Lichess (sa table, CC0), par famille, sous leurs
noms en anglais tels que les écrivent les en-têtes des parties.

À gauche, les familles, celles qui ont le plus de variantes nommées d'abord, chacune avec son nombre de variantes. Les
boutons *Toutes*, *A* … *E* gardent les familles ayant une ligne de cette lettre ECO. La recherche au-dessus d'elles
(Ctrl+F) prend des mots d'un nom (*french milner*, sans accents ni apostrophes si vous voulez), des coups depuis le
départ (*e4 e6 d4 d5*, numérotés ou non), des coups là où leur numéro les place (*3…c5 4.Nf3*), un code ECO ou son début
(*C02*, *B9*), ou plusieurs de ceux-ci (*Sicilian Bb5* : les lignes de la Sicilienne qui jouent Bb5). La liste des
familles montre alors celles où elle trouve des variantes, celles qui en ont le plus d'abord, chacune avec leur nombre ;
Entrée ou ↓ va aux variantes trouvées, Échap l'efface.

Au milieu, les variantes de la famille choisie en arbre : chacune sous la variante dont viennent ses coups (le
Milner-Barry Gambit sous la Paulsen Attack, sous l'Advance Variation), dans l'ordre de leurs codes ECO, puis de leurs
coups. Une ligne donne son code ECO, son nom sous celui de son parent, ses coups après ceux de son parent, et ses
**parties** : celles de vos bases dont l'arbre d'ouvertures est construit (celles qu'additionne *Mes bases* dans
l'onglet Arbre) qui atteignent la position, par n'importe quel ordre de coups, comptées en arrière-plan. Sans une telle
base, la colonne n'est pas affichée, et la section le dit avec ce qui en construit une. La table nomme certaines
positions d'après la variante où elles se trouvent (l'Advance Variation à 3.e5, 3…c5, 4.c3 et 4…Nc6) : elles forment
une seule variante, une seule ligne. Pendant une recherche, les variantes trouvées s'affichent avec celles sous
lesquelles elles se trouvent, grisées.

À droite, la variante choisie : son nom, ses coups et sa position, et

- *Sur l'Échiquier* (Entrée, ou un double clic sur sa ligne) : la position et ses coups dans la notation, l'onglet
  Arbre ouvert dessus ; *Retour* revient au catalogue ;
- *Ses parties (…) dans la liste* : les parties de vos bases qui l'atteignent, dans la liste de la page Bases (la base
  choisie quand plusieurs en ont) ;
- *Son rapport d'ouverture* (voir [Le rapport d'ouverture](#le-rapport-douverture)) ;
- *Au répertoire* : ses coups ajoutés au répertoire actif, ou, sans répertoire actif, à un nouveau répertoire du camp
  qui joue son dernier coup ; Ctrl+Z les retire.

Les touches : ↑ ↓ choisissent une famille, → (ou Entrée) l'ouvre ; ↑ ↓ choisissent ensuite une variante, ← revient aux
familles, Entrée montre la variante sur l'Échiquier. Dans Ctrl+K, *Ouverture : …* trouve chaque ouverture nommée par
ses mots, les noms les plus courts d'abord (*Milner*, puis Entrée : le gambit de la Française sur l'Échiquier).

Le nom de l'ouverture de la page Échiquier s'affiche sous l'échiquier, à droite, et dans l'onglet Arbre au-dessus des
coups, quelle que soit la source de l'arbre : la dernière position des coups de la partie que nomme la table (une
transposition trouve aussi son nom). Un clic la montre dans le catalogue.

## Projets d'analyse
<!-- en: analysis-projects 38f83982 -->

Un projet d'analyse confie une ou plusieurs positions à vos moteurs pendant des heures ou des jours. Ils font grandir un
arbre d'analyse de coups candidats et de réponses, creusent les lignes qui comptent et gardent tout ce qu'ils trouvent ;
vous parcourez l'arbre et vous le dirigez pendant qu'il grandit. La page **Projets d'analyse** est dans la vue toute
faite *Analyse* (Ctrl+3 quand vous l'ajoutez : l'Accueil la propose une fois, *Pas maintenant* garde vos vues telles
quelles), dans *Tout*, et dans Ctrl+K *Projets d'analyse*. Une file de parties et une recherche de nouveautés en sont
deux types de plus (voir [Une file de parties](#une-file-de-parties) et [Des nouveautés le long d'une
ligne](#des-nouveautés-le-long-dune-ligne)).

- **Un nouveau projet** : *Nouveau projet…*, ou Ctrl+K *Analyser cette position en profondeur* depuis l'Échiquier, ouvre
  sa feuille dans la page. Il part de la position que montre l'Échiquier, ou de positions collées ou lues dans un
  fichier (EPD ou FEN, une par ligne), chacune alors analysée une fois et gardée, sans arbre. *Commencer* (Entrée) le
  lance ; Échap revient.
- **Les réglages tout faits** : *Un coup d'œil* (10 minutes, 8 secondes par position, un arbre étroit), *Une nuit* (8
  heures, 15 secondes, un arbre moyen), *Un coup de correspondance* (jusqu'à ce que vous l'arrêtiez, 20 secondes ou 28
  demi-coups), ou *Sur mesure*. *La forme de l'arbre* contient le reste : la largeur, les alternatives au plus pour
  chaque camp, le temps ou la profondeur par position, la longueur des lignes, les coups thématiques toujours essayés là
  où ils sont légaux (*Nd5, g4*), les bornes au-delà desquelles une ligne est gagnée ou perdue et n'est plus creusée, et
  la vérification d'un coup qui paraît meilleur que tout, suivi aussitôt six demi-coups plus loin.
- **Le côté préféré** : le camp que vous préparez. L'arbre cherche alors son meilleur coup contre toute réponse sensée,
  bien moins de positions pour la même confiance. Choisir un répertoire le règle, et met les coups du répertoire dans
  l'arbre.
- **Ce que l'arbre sait dès le départ** : vos analyses gardées, les évaluations de Lichess hors ligne (où creuser
  d'abord, jamais une valeur ; voir [Les évaluations de Lichess, hors ligne](#les-évaluations-de-lichess-hors-ligne)),
  les coups de vos bases (d'abord ceux des joueurs les plus forts), les tables de finales (une ligne qui atteint leurs
  pièces prend leur résultat exact), et les coups du répertoire. Si vous le cochez, aussi les coups des humains, de
  l'explorateur de Lichess (ses joueurs classés 2000 et plus) : il faut votre compte lié, et il demande une position à
  la fois, d'abord les réponses que vos adversaires joueront vraiment. Chaque réponse est gardée sur le disque ; rien
  n'est demandé pendant que vous jouez une partie en direct, ni pour une position de vos parties en cours.
- **Les moteurs** : un ou plusieurs de votre bibliothèque, ici ou sur une machine (voir [Machines](#machines)), chacun
  en tant de copies de tant de fils. Quand deux moteurs jugent une position à plus de 0,25 d'écart, la position devient
  une tâche.
- **Les cœurs** : un projet partage les cœurs que laissent les tournois et l'Échiquier avec vos autres projets en cours,
  selon sa part. Un tournoi qui commence passe avant, et le projet reprend après.

La page montre les projets à gauche, l'arbre de celui choisi au milieu, sa file à droite.

- **L'arbre** : l'échiquier de la position regardée (le côté préféré en bas), les coups que l'arbre y a avec *Minimax*
  (ce que vaut le coup une fois jouées les meilleures réponses que l'arbre connaît), *Moteur ici* (la recherche de sa
  position seule), les positions de sa branche, l'avis de chaque moteur, *Humains* (la part du coup dans les parties
  jouées là : la réponse de l'explorateur de Lichess quand elle est gardée, sinon vos bases) et vos marques. Les scores
  sont ceux des Blancs. ↑ ↓ choisissent un coup, → ou un double clic entre dedans, ← revient ; les boutons au-dessus de
  l'échiquier ramènent à n'importe quel coup de la ligne.
- **Diriger** : *Suivre* (S) n'analyse plus que ce coup dans sa position, *Exclure* (E) ne l'analyse plus. Les coups
  joués sur l'échiquier rejoignent la ligne ; *Analyser ces positions* (Entrée) les envoie en tête de file. *Une
  alternative ici*, *Jouer 10 coups d'ici*, *Analyse infinie ici* (jusqu'à *Finir* dans la file), *En faire une racine*
  (le temps du projet partagé entre ses racines), et *Marquer…* (critique, intéressante, bonne, douteuse, avec votre
  note).
- **La file** : l'étape (chercher des alternatives, ou prolonger les lignes), les tâches en carrés (faites en gris, en
  cours en bleu, demandées par vous en orange, en attente en clair), la position, le moteur et la ligne d'une tâche sur
  un clic, avec *Finir*, *Retirer* et *Voir la position*, et le temps qu'il faut encore à l'étape. Chaque tâche finie
  est écrite sur le disque à l'instant : un plantage ou une coupure de courant ne fait rien perdre, et le projet reprend
  où il en était.
- **Exporter…** : la meilleure ligne sur l'Échiquier (F4, en variante de la partie de l'Échiquier quand il montre la
  position), dans le répertoire du projet, un livre Polyglot des coups de l'arbre (dans le dossier `books` du profil),
  un fichier EPD de ses positions avec leurs valeurs.

Toute recherche assez profonde est gardée, celle de l'Échiquier aussi (20 demi-coups ou plus) : l'onglet Analyse dit
*Déjà analysée* quand une position revient par n'importe quel ordre de coups, avec *Insérer la ligne*, et l'onglet Arbre
gagne une colonne *Les vôtres* avec ce que vaut chaque coup dans vos analyses gardées. Elles sont gardées dans le
dossier `kept-analyses` du profil.

Fair-play : un projet dont l'arbre atteint la position d'une de vos parties en cours sur Lichess attend la fin de cette
partie, son arbre masqué en attendant ; pendant que vous jouez une partie en direct, tous les projets attendent et aucun
ne montre son arbre.

### Une file de parties
<!-- en: a-queue-of-games 742b360f -->

Une file confie des parties à vos moteurs pour une nuit, comme un type de plus de projet d'analyse. Dans une liste de
parties, Ctrl+K *Analyser ces parties…* prend les parties choisies, sinon la liste telle que filtrée ; sur l'Échiquier,
*Ajouter la partie à la file d'analyse* ajoute la partie affichée. La file s'ouvre dans la page Projets d'analyse, en
pause : choisissez combien de temps chaque position est cherchée, puis *Commencer* (Entrée).

Chaque partie reçoit le bilan que l'Échiquier lui donne à la main (Alt+G) : les mêmes passes en nœuds, sur un thread
chacune, depuis un hash vide, jusqu'aux nœuds choisis pour la dernière passe (320 000, 1,28 M, 5,12 M ou 20,5 M par
position, chacun avec son temps estimé). Quelques parties sont analysées à la fois, selon les cœurs. Le tableau montre
l'état de chaque partie (en attente, sa passe en cours, faite avec la précision de chaque camp, sautée, échouée),
*Sauter* et *Redémarrer* ; un double clic ouvre une partie sur l'Échiquier avec son bilan. Chaque passe faite est
gardée dans le profil, pour qu'une file reprenne où elle en était après un redémarrage. Elle attend pendant que
l'analyse de l'Échiquier tourne, laisse d'abord ses cœurs à un tournoi, et s'arrête pendant une partie en direct ; la
page Accueil la montre dans *En cours*.

Quand elle est cochée, *Dans les parties de la base* écrit les évaluations ([%eval]) et l'annotation, avec les réglages
d'*Annoter la partie*, dans les parties de leur base à mesure qu'elles sont faites, une version de la base étant prise
avant la première (Bases › Versions la rend). *Aperçu* ouvre la première partie faite, annotée, sur l'Échiquier sans
rien écrire.

### Des nouveautés le long d'une ligne
<!-- en: novelties-along-a-line 7332ef18 -->

Une nouveauté est un bon coup que vos bases ont rarement ou jamais vu ; d'autres programmes l'appellent une NT, une
nouveauté théorique. Les chercher est un type de plus de projet d'analyse. Ctrl+K *Chercher des nouveautés le long de
cette ligne* prend la ligne de l'Échiquier jusqu'à la position qu'il montre ; sur la page Ouvertures, le bouton droit
sur une ligne de l'arbre d'un répertoire (*Chercher des nouveautés dans cette branche*, aussi dans Ctrl+K) prend
chacune de vos positions dans sa branche ; la page Projets d'analyse a aussi *Chercher des nouveautés…*. Une feuille
s'ouvre dans la page :

- *La ligne*, ou *La branche* : les positions où votre camp joue le long de celle-ci, à partir du coup 4 par défaut
  (tout bon coup avant a été joué ; − et + déplacent le premier), et *Votre camp* pour une ligne de l'Échiquier.
- *Un bon coup* : à moins de 0,30 du meilleur. Un moteur de votre bibliothèque cherche ensemble les six meilleurs coups
  de chaque position (MultiPV 6).
- *Rare* : joué dans 5 parties au plus dans vos bases avec un arbre d'ouvertures. Coché, *Et l'explorateur de Lichess*
  compte aussi les parties des joueurs de Lichess classés 2000 et plus : il faut votre compte associé, chaque position
  est demandée une fois et la réponse gardée sur le disque.
- *Le temps* : *profondeur 24 · ~1 min par position*, ou *une nuit, la branche* : huit heures partagées entre les
  positions, d'une minute à une demi-heure chacune. À la fin de la nuit, la recherche se met en pause ; *Reprendre*
  continue.

← → choisissent le temps, Entrée commence, Échap revient. Sans moteur, la feuille le dit et *Moteurs populaires…* ouvre
la liste de la page Moteurs ; la feuille reste ouverte en attendant.

La recherche tourne en arrière-plan, sur les cœurs qu'ont les projets d'analyse (une recherche en cours compte comme un
projet de plus) ; la page Accueil la montre dans *En cours* avec sa progression et *Pause*. Chaque position cherchée est
gardée aussitôt, dans le profil, pour qu'une recherche reprenne où elle en était après un redémarrage, et dans vos
analyses gardées : l'onglet Arbre de l'Échiquier montre ce que vaut chaque coup dans sa colonne *Les vôtres*. Rien n'est
cherché pendant que vous jouez une partie en direct, ni pendant qu'une de vos parties en cours est à l'une de ses
positions. Rien ne quitte la machine sauf si *Et l'explorateur de Lichess* est coché.

Chaque position devient une carte quand sa recherche se termine : *Après 3…c5, coup 4 des Blancs*, et le coup des
parties avec sa valeur et ses parties (*le coup des parties : 4.c3, +0.27, 466 parties*). Quand deux positions se
liraient de la même façon, leurs titres donnent leurs derniers coups jusqu'à ce qu'ils diffèrent (*Après 6.Bd3 cxd4
7.cxd4*), et l'infobulle d'un titre donne la ligne entière. En dessous, les candidats : leur valeur (pour les Blancs,
quel que soit le camp au trait), leurs parties (*jamais joué*, ou combien) et leur écart avec le meilleur (*0.22 du
meilleur*). Un coup rare jusqu'à deux fois plus loin est listé aussi, *hors de la fenêtre, gardé pour mémoire*. ↑ ↓
choisissent un candidat, puis :

- *Sur l'Échiquier* (Entrée) : la position avec le coup et la ligne du moteur après lui, dans une partie à part,
  l'Arbre à côté.
- *Au répertoire, en variante* (R) : dans le répertoire de la branche, sinon l'actif de votre camp, sinon le premier de
  votre camp (un nouveau quand il n'y en a aucun), là où ses lignes atteignent la position par n'importe quel ordre de
  coups, sinon avec les coups d'avant. Ctrl+Z le reprend.
- *Approfondir ce candidat* (D) : le coup cherché seul, six demi-coups plus loin, avec sa suite, avant les positions
  restantes ; la carte dit ensuite *cherché plus longtemps : +0.05 à la profondeur 30* et la ligne.

Espace met en pause et reprend la recherche ; *Supprimer…* la retire, et les analyses qu'elle a faites restent gardées.

## La page Entraînement
<!-- en: the-training-page f8ae50c7 -->

La page **Entraînement** rassemble ce qui revient aujourd'hui, puis les exercices par type. Elle est dans la barre entre
Ouvertures et Lichess, dans les vues *Étude* et *Tout*. Une vue que vous avez créée avant elle ne change pas
d'elle-même : la page Accueil propose une fois d'ajouter la page à la vue affichée (*L'ajouter à …*, ou *Pas
maintenant*), et Ctrl+K *Entraînement* y mène en attendant.

Son titre a dix sections : **Aujourd'hui** (la révision du jour, les types d'exercices, les problèmes à lancer),
**Cours** (des parties annotées qui demandent ce que vous joueriez, et les leçons de finales, voir [Les
cours](#les-cours)), **Problèmes** (le même choix de problèmes, la base de Lichess gardée sur votre disque, vos
résultats par thème), **Calcul** (vos coups candidats et vos lignes entières, voir [Calcul](#calcul)), **Collections**
(vos propres exercices, voir [Collections d'exercices](#collections-dexercices), et ceux tirés des parties d'une base,
voir [Des exercices tirés d'une base](#des-exercices-tirés-dune-base)), **Mes erreurs** (voir [Vos erreurs en
exercices](#vos-erreurs-en-exercices)), **Deviner les coups** (voir [Deviner les coups](#deviner-les-coups)),
**Finales** (voir [Les finales contre les tables](#les-finales-contre-les-tables) et [Mats](#mats)), **Vision** (voir
[Vision de l'échiquier](#vision-de-léchiquier)) et **Succès** (des étapes à travers les types, voir
[Succès](#succès)). Une carte pour chaque type d'exercice mène à sa section ; *Jouer une position*, après la carte de
*Deviner les coups*, emmène la position de la page Échiquier sur la page Jouer, pour la jouer contre un moteur avec un
objectif (voir [Jouer une position](#jouer-une-position)). Chaque exercice donne ses indices de la même façon (voir
[Les indices, échelon par échelon](#les-indices-échelon-par-échelon)). Tout fonctionne hors ligne ; ce qui part chez
Lichess est indiqué là où vous le choisissez.

### La révision du jour
<!-- en: the-days-review 7a6b13a2 -->

*À revoir aujourd'hui* compte ce que chaque type d'entraînement a à revoir aujourd'hui, chacun avec sa répétition
espacée (FSRS), en une seule file : les erreurs de vos parties (voir [Vos erreurs en
exercices](#vos-erreurs-en-exercices)), avec les coups manqués dans une visite guidée, les coups de *Deviner les coups*
restés sans point et les tactiques qu'un moteur vous a laissées et que vous avez manquées (voir [Des tactiques à
trouver](#des-tactiques-à-trouver)), les positions de vos répertoires (leur entraînement reste sur la page Ouvertures,
voir [S'entraîner sur un répertoire](#sentraîner-sur-un-répertoire)), les problèmes et les finales que vous avez
manqués, les questions des cours que vous avez manquées (voir [Les cours](#les-cours)), les positions où une partie
jouée avec un objectif a mal tourné (voir [Jouer une position](#jouer-une-position)) et les exercices de calcul que vous
avez manqués (voir [Calcul](#calcul)). *Tout réviser* (Entrée) les prend l'un après l'autre sur la page Échiquier : vos
erreurs à revoir, les positions à revoir de chaque répertoire, les problèmes à revoir, les finales, les questions de
cours, les moments des positions jouées, puis les exercices de calcul. À la fin de chacun, *Ensuite : …* (Entrée)
continue, *Revenir à la page Entraînement* (Échap) s'arrête là ; ce qui a été répondu est gardé. À côté du bouton, le
temps que cela devrait prendre, d'après le rythme de vos réponses ; en dessous, ce qui revient demain et d'ici trois
jours. Quand des erreurs, des problèmes ou des exercices de calcul sont à revoir avec d'autres types, *Seulement mes
erreurs*, *Seulement les problèmes* et *Seulement les exercices de calcul* les révisent seuls.

*En cours*, sur la page Accueil, a le même compte (*35 à revoir aujourd'hui · Tout réviser*), un clic révisant le tout ;
Ctrl+K *Tout réviser* aussi.

### Les indices, échelon par échelon
<!-- en: hints-one-step-at-a-time ee946a99 -->

Un exercice qui offre un indice le donne sous la forme d'une échelle de quatre échelons : **le moment**, à quel point la
position est critique (*Votre adversaire vient de se tromper : un coup gagne de façon décisive.*, *Un seul coup garde
l'avantage.*, *Il y a un mat en 2 coups.*) ; **l'idée** (*Une fourchette, avec échec.*) ; **la pièce**, sa case cerclée
de bleu sur l'échiquier ; **le coup**, ses deux cases en bleu (dans une finale et dans une partie contre un moteur, une
flèche verte). Alt+H, le bouton (*Un indice · Alt+H*) ou Ctrl+K *L'indice suivant* monte d'un échelon ; le bouton dit
ensuite ce que donne le suivant (*Encore · Alt+H (l'idée)*), et affiche *Le coup est montré* en haut. Les échelons
montrés restent dans la colonne, ceux à venir par leur seul titre, grisés ; en dessous, ce que coûtent les échelons
suivants. Un échelon qui n'a rien à dire est sauté. H seul commence un coup du pion h : l'indice est sous Alt.

Les échelons viennent de ce que chaque exercice sait, jamais d'un modèle de langage : les thèmes Lichess d'un problème,
et la prise à ne pas reprendre tout de suite, sinon les faits du commentaire de sa solution ; le bilan d'une erreur (ce
que votre coup a coûté dans la partie, les faits de la meilleure ligne du bilan, sinon son type dans *Ce qu'il faut
travailler*) ; les coups d'un répertoire (combien il en a là, un coup important signalé, les faits du coup, sinon votre
note quand elle ne nomme pas le coup) ; le verdict des tables et combien de coups le gardent, puis l'idée propre à la
finale ; les lignes du moteur d'analyse, une seconde de recherche sur un thread, dans une partie contre un moteur et
pendant Deviner les coups.

Ce que coûtent les échelons dépend de l'exercice :

- **Problèmes et collections** : après le moment ou l'idée, un problème que vous résolvez compte comme résolu mais
  difficile, et votre classement ne monte pas (dans un lot Lichess, sa réponse part non classée) ; après la pièce ou le
  coup, il est manqué. Dans la révision du jour, résolu après le moment ou l'idée, il est noté *difficile*. Les courses
  n'ont pas d'indice.
- **Woodpecker** : le moment et l'idée laissent le problème juste dans le cycle ; la pièce et le coup l'y font compter
  comme manqué.
- **Vos erreurs et l'entraînement d'un répertoire** : le moment, l'idée et la pièce rendent la réponse *difficile* ; le
  coup la rend *à revoir*, et elle revient bientôt.
- **Finales** : pas d'échelon de la pièce, le coup étant celui des tables ; le moment et l'idée sont gratuits, le coup
  signifie que la finale n'est plus faite sans aide.
- **Une partie contre un moteur** : trois indices par partie ; une position où vous ouvrez l'échelle compte pour un,
  quels que soient les échelons que vous y montez, écrit dans la partie.
- **Deviner les coups et les cours** : un point de moins sur les points du coup pour chaque échelon montré, jamais
  sous zéro.
- **Calcul** : le moment et l'idée seulement, jamais la pièce ni le coup ; un point de moins sur le total chacun.

Aucun indice n'est donné pendant qu'une de vos parties se joue en direct sur Lichess.

### Les cours
<!-- en: courses c23a50f8 -->

La section **Cours** fait d'une partie annotée une leçon : la partie avance avec les commentaires et les variantes de
son annotateur, et s'arrête à ses moments pour demander *Que joueriez-vous ?* Aucun moteur ne juge : tout coup légal
est accepté, puis le coup de la partie et ce qu'en dit l'annotateur sont montrés.

**Ce qu'il y a.** *En cours* liste les parties commencées, la plus récente d'abord, chacune avec ses questions
répondues et ses points (*4 questions sur 9 · 6 points sur 18*) et quand elle a été jouée pour la dernière fois :
*Reprendre* (Entrée, pour la plus récente) continue là où elle s'est arrêtée, *Redemander les manquées* repose les
questions manquées d'une partie terminée. *Livrés avec RookStudio* a trois livres du domaine public, leurs coups vérifiés, leurs variantes
passées en notation algébrique, leurs textes en anglais : *Morphy's Games of Chess*, annoté par Löwenthal (1860),
*Chess Fundamentals* de Capablanca (1921) et *Common Sense in Chess* de Lasker (1896) ; un clic continue avec la première
partie non faite. *Les leçons de finales* expliquent une à une les positions des dix-huit finales de la section
Finales, trois parties par leçon, à jouer là contre les tables ; chaque finale de cette section a son lien *leçon ›*.
*Vos parties annotées* : *Un fichier ou une base…* étudie un fichier PGN (toutes ses parties, dans l'ordre), une partie
d'une base (le clic droit dessus dans la liste des parties, *Étudier comme un cours*) ou la partie de la page Échiquier
(Ctrl+K *Étudier comme un cours*). La carte de la section Aujourd'hui reprend le dernier cours en cours.

**Où il s'arrête.** *S'arrête* : *aux moments de l'annotateur* (un coup de la partie avec un commentaire, un symbole !,
?, !!, ??, !? ou ?!, une variante à sa place, ou une question de son auteur, voir [Votre propre question dans la
notation](#votre-propre-question-dans-la-notation)), *à chaque coup des Blancs*, *à chaque coup des Noirs*, ou *aux
questions de l'auteur seulement*, que propose une partie qui a des questions de son auteur. Les commentaires de
l'assistant ne sont ceux d'aucun annotateur. *Pendule* : *aucun*, ou *2 minutes par question* ; une question de
l'auteur qui a sa propre pendule la garde, et une question dont le temps s'écoule compte comme manquée. Changés pendant
un cours, les choix valent pour ses parties ; sur la section, pour les cours suivants.

**Une question** prend la page Échiquier, dont la colonne devient celle du cours, comme pour les problèmes. La colonne
lit les coups depuis la dernière question avec leurs commentaires (← et → les parcourent sur l'échiquier, Fin revient à
la question, un clic sur un coup montre sa position), puis demande *Que joueriez-vous ?*, avec le camp au trait et les
points. Jouez votre coup sur l'échiquier, ou tapez-le. Le coup de la partie vaut tous les points de la question (2,
sauf si son auteur en a dit autrement) ; le premier coup d'une des variantes de l'annotateur à sa place, la moitié
(arrondie à l'inférieur), sauf s'il est marqué ? ou ?? ; tout autre coup, rien. Un indice (Alt+H) donne d'abord
l'indice de l'auteur quand la question en a un, puis l'idée, la pièce et le coup (voir [Les indices, échelon par
échelon](#les-indices-échelon-par-échelon)), chacun un point de moins. Le moteur, l'arbre et vos notes sont masqués
pendant la question.

**La réponse** : votre coup et celui de la partie, les points, et ce que l'annotateur dit du coup de la partie (le texte
de la solution de l'auteur à sa place). Quand votre coup est dans les variantes de l'annotateur, la colonne le dit, et
s'il est marqué comme une erreur ; sinon *L'annotateur ne dit rien de votre coup* : il reste sur l'échiquier en orange
pendant que la partie continue avec le sien, et *Le coup de la partie sur l'échiquier* montre celui-là. Sous *Les
variantes de l'annotateur ici :*, *La jouer* joue chacune sur l'échiquier, ← et → la parcourant. *Suivant* (Entrée)
continue ; *Redemander* pose la question une fois de plus, pour s'exercer, les points de votre première réponse gardés ;
Échap arrête, et ce qui a été répondu est gardé.

À la fin de la partie : ses points, un tableau de ses questions avec vos réponses, leurs points et leurs indices, et
*Réviser les 3 questions manquées* (autant que de manquées) ; *La partie suivante* (Entrée) quand le cours en a d'autres.
Une question restée sans point revient dans la révision du jour (voir [La révision du jour](#la-révision-du-jour)),
notée selon ses points quand elle est reposée : tous, *correct* ; une partie, *difficile* ; aucun, *à revoir*.
L'avancement de chaque partie est gardé dans le dossier `courses` du profil, un fichier par partie avec son PGN, afin
qu'elle reprenne même sans sa source ; rien ne quitte la machine. Ctrl+K a *Cours*, *Étudier comme un cours*,
*Reprendre le cours : …*, *Leçon de finale : Lucena* et les autres leçons, *Cours : …* pour chaque livre, et *Cours :
un fichier PGN…*.

### Votre propre question dans la notation
<!-- en: a-question-of-yours-in-the-notation e9fc7cb1 -->

Sur l'Échiquier d'étude, le clic droit sur un coup de la partie (pas d'une variante) propose *Poser une question ici…*,
ou *Modifier la question…* une fois qu'il en a une ; Ctrl+K aussi. Le coup devient une question quand la partie est
étudiée comme un cours. Un encadré sous les coups donne ses *Points* (2 au départ, 99 au plus) ; un *Indice (coûte un
point)*, montré avant les échelons de l'échelle ; un *Texte de la solution*, montré après la réponse à la place du
commentaire du coup (vide, le commentaire est la solution) ; une *Pendule (secondes)* (vide, la pendule du cours, s'il
en a une). *Garder* (Entrée) l'écrit, *Annuler* (Échap) laisse le coup tel qu'il était, *Retirer la question* (Suppr,
quand aucun champ n'est en cours d'écriture) la retire ; Ctrl+Z annule chacun. Un « ? » bleu avant le coup la signale
dans la notation.

La question est écrite dans le commentaire du coup, sous la forme `[%rs question 2 "The king is weak" time=60]` : les
points, l'indice, puis le texte de la solution (`solution="…"`) et la pendule, dans n'importe quel ordre. Un autre
programme la garde dans le commentaire, ou la laisse de côté ; le PGN reste lisible. Une partie avec des questions à vous
propose *aux questions de l'auteur seulement* quand elle est étudiée comme un cours (Ctrl+K *Étudier comme un cours · les
questions de l'auteur*).

### Problèmes
<!-- en: puzzles 51014db4 -->

Lichess publie ses problèmes chaque mois sous forme de base (database.lichess.org, CC0) : 6 193 530 problèmes en
novembre 2026, chacun avec son classement, ses thèmes et, avant le coup 20, son ouverture. RookStudio la garde sur votre
disque et vous en donne des problèmes sans réseau.

**La base.** *Télécharger* récupère le fichier (environ 295 Mo) et le lit à mesure qu'il arrive dans un magasin
d'environ 293 Mo dans le profil ; le fichier lui-même n'est pas gardé. Un téléchargement interrompu (*Annuler*, le
réseau, le programme fermé) reprend là où il s'était arrêté : *Continuer*, ou *Recommencer*. *Un fichier déjà
téléchargé…* lit à la place `lichess_db_puzzle.csv.zst` sur votre disque. Une fois la base là : *Mettre à jour* demande
à database.lichess.org la date de son fichier et lit un fichier plus récent pendant que les problèmes gardés répondent ;
*Retirer les problèmes* libère le disque (votre classement, vos résultats et vos problèmes à revoir restent, gardés à part). Rien
d'autre que la demande du fichier ne quitte la machine.

**Le choix.** *Hors ligne* (la base) ou *En ligne* (votre compte Lichess, voir [Les problèmes Lichess en
ligne](#les-problèmes-lichess-en-ligne)) ; un thème parmi les premiers proposés, chacun avec la fréquence à laquelle
vous le résolvez du premier coup, ou parmi *Tous les thèmes…*, qui liste chaque thème et chaque ouverture avec ses
problèmes (tape quelques lettres pour en trouver un) ; et une difficulté, l'une des cinq de Lichess : *Très facile* (600
points sous votre classement), *Plus facile* (300 sous), *Votre classement*, *Plus difficile* (300 au-dessus), *Très
difficile* (600 au-dessus). *Commencer · 20 problèmes* (Entrée) lance une série proche du classement choisi, jamais un
problème déjà vu ; Ctrl+K a *Problèmes : Fourchette* et les autres thèmes, qui lancent aussitôt une série. Le choix est
gardé pour la fois suivante. *Comment* donne une série, une course (voir [Courses](#courses)) ou des cycles Woodpecker
(voir [Woodpecker](#woodpecker)) ; *D'où* *Une collection* prend vos propres exercices (voir [Collections
d'exercices](#collections-dexercices)).

**Une tranche de classement.** Hors ligne, *Tranche…* vous laisse choisir vous-même le classement des problèmes, quel
que soit le vôtre : de 1400 à 1600, par exemple. Son curseur va de 400 (et moins) à 3000 (et plus) par pas de 50
points ; derrière lui, les problèmes du thème choisi, par classement, le vôtre en pointillé. Faites glisser une borne,
ou donnez-lui le focus (Tab, ou un clic) et déplacez-la avec ←/→ (50 points) ou Page préc./Page suiv. (200) ; Entrée ou
un double-clic permet de la taper exactement. La ligne en dessous dit combien de problèmes de la tranche vous n'avez
jamais vus. Une série les prend au hasard dans toute la tranche, et jamais en dehors : quand elle en compte moins de 20,
la série est plus courte, et la ligne le dit avant qu'elle commence. Ces problèmes comptent pour votre classement comme
les autres. Dans Ctrl+K, une tranche tapée après le thème lance aussitôt une série : « problèmes fourchette 1400-1600 »,
« problèmes 1800-2000 ». En ligne, Lichess ne connaît que ses cinq niveaux : une tranche choisie hors ligne y demande
*Votre classement*, et reste pour les problèmes hors ligne.

**Une série** prend la page Échiquier, dont la colonne devient celle du problème, comme le fait l'entraînement des
répertoires ; la partie de l'échiquier attend parmi les parties récentes et revient après. L'échiquier montre la
position de votre côté, le coup que l'adversaire vient de jouer en vert pâle. Jouez votre coup sur l'échiquier, ou
tapez-le (ses lettres, puis Entrée) ; RookStudio joue les réponses de l'adversaire, le reste de la solution. Pendant la
question, le moteur, l'arbre et vos notes sont masqués, de même que les thèmes du problème.

- **Alt+H** : l'indice suivant (voir [Les indices, échelon par échelon](#les-indices-échelon-par-échelon)) ; après le
  moment ou l'idée, le problème résolu compte comme difficile et laisse votre classement tel quel ; après la pièce (sa
  case cerclée de bleu) ou le coup, il compte comme manqué.
- **Espace** : « Je ne sais pas » ; la solution est montrée et le problème compte comme manqué.
- **Échap** : arrêter ; ce qui a été répondu est gardé.

Juste : la solution en coups, la variation de votre classement et les thèmes du problème ; *Suivant* vient sur Entrée,
ou
d'elle-même après une seconde (le réglage de l'entraînement des répertoires) ; *Analyser ici* (Alt+A) lance le moteur sur
la position ; *La partie sur lichess.org* ouvre la partie d'où vient le problème. Tout coup qui mate est juste, comme
sur Lichess. Faux : votre coup en orange et le premier coup de la solution en flèche verte ; *Réessayer* (Entrée) le
fait rejouer, sans compter de nouveau ; *La solution coup par coup* (→) la joue un coup à la fois ; *Suivant* continue.

À la fin : les problèmes résolus du premier coup, ceux manqués, la variation de votre classement, et les manqués (un
clic
montre la position avec la solution) ; *Réviser les 3 maintenant* (autant que de manqués) les redemande sans compter, *Revenir à la page
Entraînement* quitte.

**Votre classement** est celui de RookStudio, calculé avec Glicko-2 comme Lichess calcule ses classements de problèmes :
un problème résolu du premier coup, sans indice, est gagné contre le classement du problème ; résolu après le moment
ou l'idée d'un indice, il laisse le classement tel quel. Il part de votre classement de problèmes Lichess quand votre
compte est associé, sinon de 1500, et bouge vite tant qu'il est nouveau ; les résultats des problèmes hors ligne ne
peuvent pas retourner à Lichess. *Vos problèmes*, la dernière carte de la section Problèmes,
dit comment vous vous en sortez sur une période (voir [Vos problèmes](#vos-problèmes)).

Un problème que vous manquez devient une carte de la révision du jour : il revient le lendemain, puis à intervalles plus
longs chaque fois que vous le résolvez ; manqué de nouveau, plus tard dans la même série, puis le lendemain. Tout cela
est gardé dans le dossier `puzzles` du profil (`rating.json`, `results.jsonl` une ligne par problème, `review.json`), la
base dans `lichess-puzzles`.

### Les problèmes Lichess en ligne
<!-- en: lichess-puzzles-online 299a9a40 -->

*En ligne* donne des problèmes de votre compte Lichess : des problèmes que vous n'avez jamais vus, à votre classement
Lichess, dont les résultats retournent à Lichess. Il faut votre compte associé (voir [Associer votre
compte](#associer-votre-compte)) ; la première fois, Lichess demande deux permissions de plus, *puzzle:read* et
*puzzle:write* : *Autoriser sur Lichess…* ouvre sa page, votre compte reste associé pendant ce temps, et le jeton
qu'elle remplace est révoqué.

*Obtenir un lot · 50 problèmes* demande à Lichess cinquante problèmes du thème et de la difficulté choisis. Le lot est
gardé sur votre disque : il se résout aussi hors ligne, en autant de séries que vous voulez (*Reprendre · encore N*).
*Classé* ou *Non classé, pour essayer* est envoyé avec chaque réponse ; un problème résolu après le moment ou l'idée
d'un indice part non classé. À la fin du lot, ses réponses partent chez Lichess en une requête ; votre classement
Lichess bouge alors, et la page dit quand les dernières réponses ont été prises. Lichess demande aux programmes de ne
pas télécharger sa collection par ces requêtes : la base est là pour cela.

**Plusieurs thèmes.** Chaque thème garde son propre lot, dix au plus : choisissez un autre thème et obtenez son lot, les
autres vous attendent. *Vos lots* les donne tous, chacun avec ce qui est fait, *Reprendre*, et *Envoyer N réponses*, qui
n'attend pas la fin du lot : votre classement bouge alors, et le lot continue. Un lot fini n'est pas suivi d'un autre
tout seul : *Obtenir un autre lot* le demande. La croix (ou Suppr) abandonne un lot, après confirmation ; ses réponses
sont d'abord envoyées. Dans Ctrl+K, « Problèmes Lichess : fourchette » reprend le lot de ce thème, et « Envoyer mes
réponses à Lichess » envoie celles de tous les lots.

Quand Lichess ne peut pas prendre les réponses, elles restent sur le disque, avec ce qu'il faut faire : trop de
requêtes (429), renvoyées d'elles-mêmes une minute plus tard, même si RookStudio a été fermé entre-temps ; le réseau
coupé, renvoyées une minute plus tard ; le jeton refusé, envoyées une fois le compte associé de nouveau. *Réessayer
maintenant* n'attend pas. Ce qui quitte la machine : le lot demandé (son thème ou son ouverture, sa difficulté), puis
l'identifiant de chaque problème avec juste ou faux, classé ou non.

### Vos problèmes
<!-- en: your-puzzles ccf626dc -->

La dernière carte de la section Problèmes dit comment vous vous en sortez aux problèmes, à partir de vos réponses
gardées dans le profil, calculé sur votre machine : rien n'en sort.

- **La période** : *Aujourd'hui* (depuis 4 h du matin, quand commence la journée d'entraînement), *7 jours*, *30 jours*,
  *90 jours* ou *Tout* ; 30 jours d'abord, votre choix gardé.
- **Les chiffres** : les problèmes joués ; la part juste du premier coup ; la performance, le classement auquel ces
  réponses étaient attendues contre les classements des problèmes, comme une performance de tournoi, dite par rapport à
  votre classement (aucune sous 5 problèmes ; tout juste ou tout raté, 400 au-dessus du plus difficile ou sous le plus
  facile) ; votre classement, son évolution et sa courbe sur la période ; les problèmes de la révision du jour, qu'un
  clic ouvre.
- **À travailler, points forts** : les thèmes qui ont 5 problèmes ou plus sur la période, classés par leur performance.
  Sous votre classement, le plus bas d'abord, ils sont à travailler ; au-dessus, le plus haut d'abord, ce sont vos
  points forts ; cinq de chaque. Chaque barre va de votre classement, le trait du milieu, à la performance du thème, 300
  points à ses bouts. Les thèmes qui disent la longueur d'un problème, son évaluation ou sa source (*Problème court*,
  *Écrasant*, *Parties de maîtres*…) ne sont pas classés. Un clic sur un thème le choisit dans le bloc au-dessus pour
  votre prochaine série, sa difficulté et sa façon gardées ; Entrée la lance. *Par ouverture* classe de la même façon
  les familles d'ouvertures ; un problème pris après le 20e coup n'en a pas.
- **Tous les thèmes** : chaque thème de la période dans un tableau, trié par un clic sur une colonne ; en gris, ceux qui
  ont moins de 5 problèmes.
- **Les problèmes de la période** : les plus récents d'abord, *Ratés seulement* si vous voulez, 50 à la fois. Un clic
  sur l'un montre sa position, votre coup en orange quand vous l'avez raté, la solution en vert. *Le rejouer, sans
  compter* (Entrée sur la ligne montrée) le pose sur l'Échiquier, votre classement et ces chiffres laissés tels quels ;
  *Analyser ici* l'ouvre sur l'Échiquier avec le moteur ; *La partie sur lichess.org* ouvre la partie d'où il vient.

Ce qui compte : les problèmes d'une série hors ligne et des lots Lichess résolus ici, justes du premier coup sans
indice, comme les compte votre classement. La révision du jour pose des problèmes déjà vus, et les courses, les cycles
Woodpecker et les collections gardent leurs propres chiffres : aucun d'eux n'est dans cette carte.

Chaque réponse garde désormais son problème (sa position, ses coups, son ouverture). Celles gardées avant, qui n'en ont
pas, retrouvent le leur une fois dans la base, en arrière-plan, quand la carte en a besoin (par ouverture, ou dans la
liste des problèmes de la période) : une ligne le dit à mesure, *Annuler* l'arrête. Sans la base sur le disque, elles
restent sans leur ouverture ni leur position. Ce qui a été trouvé est gardé dans le fichier `puzzles/past.json` du
profil.

*Votre tableau sur lichess.org*, quand votre compte est associé, ouvre la propre page de Lichess dans votre navigateur,
pour les problèmes résolus là-bas ; rien n'est envoyé par RookStudio. Dans Ctrl+K, *Problèmes : vos chiffres* montre la
carte, et *Problèmes : votre thème le plus faible* lance une série du thème le plus loin sous votre classement.

### Courses
<!-- en: races 5ed5a248 -->

*Comment*, dans la section Problèmes, donne trois courses en plus d'*Une série*, sur la base hors ligne ou sur une
collection. Votre classement reste tel quel : la vitesse n'est pas la force.

- **Contre la montre** : 3 ou 5 minutes ; cinq justes d'affilée ajoutent 5 secondes, une erreur en retire 10 et le
  problème suivant arrive. Ailleurs, Puzzle Storm ou un Puzzle Rush chronométré.
- **Sans faute** : sans pendule, jusqu'à la première erreur ; un problème peut être passé (Espace). Ailleurs, Puzzle
  Streak.
- **Trois erreurs** : la troisième erreur arrête la course, sans pendule ou avec 3 ou 5 minutes. Ailleurs, le mode
  Survival de Puzzle Rush.

Les problèmes deviennent plus difficiles l'un après l'autre : le premier à 400 points sous votre classement, puis 30 de
plus chacun, jamais deux fois le même dans une course, ceux du mois passé en dernier. Une course se joue sur la page
Échiquier : le problème suivant vient aussitôt, sans indice ni *Je ne sais pas*, le moteur, l'arbre et vos notes muets
jusqu'à la fin ; Échap deux fois l'arrête (la pendule continue après le premier appui). À la fin : votre score face au
record du mode, de la pendule et du thème (ceux du jour et de la semaine à côté), les problèmes manqués, le plus
difficile résolu, le temps par problème, et chaque problème dans l'ordre (un clic montre sa position et sa solution) ;
*Une autre* (Entrée), *Réviser les 4 maintenant*, *Revenir à la page Entraînement*. Un problème manqué va dans la
révision du jour ; celui coupé par la fin du temps, non. Ctrl+K a *Course : contre la montre, 3 min* et les autres. Les
courses sont gardées dans le fichier `puzzles/races.jsonl` du profil.

### Calcul
<!-- en: calculation ca423fcb -->

La section **Calcul** demande des lignes entières là où les problèmes demandent le premier coup : les coups que vous
envisageriez, vos candidats, puis chacun calculé jusqu'au bout, les coups des deux camps tapés sans bouger les pièces,
et ce que vous pensez de la position là ; le moteur d'analyse vérifie le tout à la fin.

**Le choix.** *D'où* : *Problèmes Lichess de 3 coups ou plus* (les problèmes de la base sur votre disque dont la
solution a 3 coups ou plus pour vous, des thèmes Lichess *long* et *veryLong*, près de votre classement aux problèmes,
jamais un déjà essayé), *une collection* (voir [Collections d'exercices](#collections-dexercices)) ou *vos erreurs*
(voir [Vos erreurs en exercices](#vos-erreurs-en-exercices)) ; sans la base, la section dit que son téléchargement est
dans la section Problèmes. *Comment* : *les candidats seulement*, *les candidats puis les lignes* (proposé), ou *une
ligne à l'aveugle*, une seule ligne depuis le début sans les candidats. *Lancer* (Entrée). *Vos exercices* compte ceux
essayés, ceux résolus et les points, et liste les six derniers. Ctrl+K a *Calcul*, *Un exercice de calcul* et *Une
ligne à l'aveugle*.

**Un exercice** prend la page Échiquier, ses étapes nommées en haut de la colonne. L'échiquier montre la position, le
dernier coup de l'adversaire indiqué au-dessus ; il ne prend aucun coup, et le moteur, l'arbre et vos notes sont masqués
jusqu'au verdict.

1. *Quels coups envisageriez-vous ?* Tapez chaque candidat (sa première lettre ouvre le champ du coup, dans les lettres
   de votre notation ou en anglais), Entrée après chacun, cinq au plus ; un clic sur un candidat le retire, Retour
   arrière retire le dernier. *Mes candidats sont prêts* (Ctrl+Entrée).
2. *Calculez chaque candidat jusqu'au bout* : un champ pour chacun, la ligne entière, les coups des deux camps l'un
   après l'autre, leurs numéros facultatifs, le candidat retapé en tête ou non. Tab et Maj+Tab passent d'une ligne à la
   suivante (Entrée aussi) ; ↑ et ↓ dans un champ choisissent le verdict à son bout, *mat*, *gain des Blancs*,
   *égalité* ou *perte des Blancs* (des Noirs quand vous jouez les Noirs), et une ligne qui se termine par `#` dit *mat*
   d'elle-même. Un coup qui ne peut pas être joué est signalé à sa place (*34.Ne2 ne peut pas être joué ici*, ou quelle
   pièce, quand deux le peuvent) et retient la vérification ; Échap quitte un champ, son texte gardé, et arrête
   l'exercice hors d'un champ. L'échiquier ne bouge pas : Maj maintenue seule montre la position au bout de la ligne
   active tant qu'elle est maintenue, un appui bref la montre deux secondes, de même que *Montrer le bout de la ligne ·
   Maj* ; la Maj d'une majuscule ne fait rien. *Vérifier* (Ctrl+Entrée) ; *Revenir aux candidats*.
3. *Le verdict*. Pendant que le moteur vérifie, une barre dit où il en est (*7 positions sur 10 · encore environ 3 s*) ;
   Échap revient aux lignes. Puis : les candidats, combien des bons coups vous avez trouvés et si le meilleur en fait
   partie, les autres avec ce qu'ils perdent ; chaque ligne avec son titre en couleur (*juste jusqu'au bout*, *votre
   ligne s'arrête à …*, *juste, mais pas votre verdict*) et ses points ; là où elle s'est arrêtée, le meilleur coup du
   moteur et sa ligne (*Les Blancs ne prennent pas : …*) ; son bout et le verdict du moteur face au vôtre (*Vous
   pensiez : gain des Noirs.*). *Sur l'échiquier* montre la position où une ligne a été pesée, *La ligne du moteur* joue
   celle du moteur ; ← et → la parcourent, Origine revient à l'exercice. *Un autre exercice* (Entrée), *Revenir à la
   page Entraînement* (Échap).

Avec *les candidats seulement*, les lignes sont laissées de côté ; avec *une ligne à l'aveugle*, l'unique ligne est
tapée depuis le début, son premier coup pesé comme un candidat.

**Le juge** est le moteur d'analyse, sur un thread, dans un processus à lui : deux secondes et cinq lignes sur la
position de l'exercice pendant que vous tapez les candidats, puis environ une seconde par position. Dès que rien n'a été
tapé pendant un moment, il cherche à l'avance les positions dont vos lignes auront besoin, et ne dit rien avant le
verdict. Un bon coup est à 0,3 pion près du meilleur ; quand le meilleur mate, un coup qui mate aussi. Une ligne est
suivie coup par coup, vos coups bons et ceux de l'adversaire la meilleure défense (à 0,3 pion près du meilleur du
moteur ; quand le meilleur garde un gain de 2 pions ou plus, toute réponse qui garde un gain ; quand il est maté, une
défense qui dure autant), jusqu'à son premier coup qui ne l'est pas. Votre verdict est pesé au bout de la ligne, ou là
où elle s'est arrêtée : *mat* demande un mat ; *gain*, un mat ou +1,00 et plus ; *égalité*, à 2 pions près et sans mat ;
*perte*, un mat contre vous ou −1,00 et moins. Les évaluations sont celles du camp que vous jouez.

**Les points** : 1 par bon coup trouvé parmi les candidats, 1 de plus pour le meilleur (le premier coup d'une ligne à
l'aveugle : 2 au plus) ; pour chaque ligne, 1 par coup juste, 3 au plus, les 3 pour une ligne juste jusqu'à un mat ou
un pat, et seulement quand son verdict est juste. Un indice (Alt+H, pendant les candidats ou une ligne à l'aveugle)
donne le moment et l'idée seulement, jamais la pièce ni le coup, et retire un point du total. Un exercice avec moins de
la moitié de ses points est manqué : il revient dans la révision du jour à partir du lendemain, de nouveau comme un
calcul (voir [La révision du jour](#la-révision-du-jour)), noté *à revoir* s'il est de nouveau manqué, *difficile* avec
un indice ou sous les trois quarts de ses points, sinon *correct*. Chaque exercice répondu est une ligne de
`calculation/results.jsonl` du profil, les cartes des manqués sont dans `calculation/cards.json` ; rien ne quitte la
machine.

### Collections d'exercices
<!-- en: collections-of-exercises 810ebe55 -->

La section **Collections** garde vos propres exercices. *Importer des exercices…* (Ctrl+O, un fichier déposé sur la page
Entraînement, ou Ctrl+K *Importer des exercices…*) lit un fichier en arrière-plan, avec *Annuler* :

- EPD : la position, et bm (le coup à trouver, ou plusieurs) ou am (le coup à éviter) ; id et c0 donnent le nom et le
  commentaire ;
- PGN : chaque partie un exercice, son FEN sa position, ses coups la solution (RookStudio joue ceux de l'adversaire),
  une variante un autre coup admis ;
- une liste de FEN (.txt, un par ligne) : pas de solution, le moteur juge.

Avant de rien garder, l'import dit ce qu'il a lu et les lignes qu'il a écartées, avec leur numéro et la raison (un bm
illégal, un roi manquant) : corrigez-les dans le fichier et importez-le de nouveau, et seules les nouvelles positions
entrent. *Ses manqués vont à revoir* envoie les exercices manqués dans la révision du jour ; la case est décochée au
départ, pour une suite de tests (cochée au départ pour les exercices tirés d'une base, voir [Des exercices tirés d'une
base](#des-exercices-tirés-dune-base)). La liste donne pour chaque collection ses exercices, ses résultats et ses
cartes ; son menu ⋯ l'ouvre, la résout, la renomme (F2), l'exporte en EPD ou en PGN, remet ses résultats à zéro ou la
supprime (Suppr) : une barre dit ce qui part, et Ctrl+Z la rétablit.

**La page d'une collection** (Entrée dessus, un double clic, ou *Ouvrir* dans son menu ⋯) liste ses exercices dans un
tableau de six colonnes : *Partie* (son numéro dans sa base ; un clic ouvre la partie sur la page Échiquier au coup de
l'exercice), *Le coup* à trouver, *Il…* (*gagne nettement* ou *sauve la partie*), *Le meilleur · le suivant* (les deux évaluations, et le
coup suivant), *Dans la partie* (*trouvé*, ou *manqué :* et le coup que le joueur a choisi) et *Thèmes*, en pastilles.
Au-dessus : le compte (*931 exercices, la recherche continue* pendant que sa recherche tourne), *Résoudre · Entrée*,
*Seulement les manqués* (ceux que le joueur a manqués dans la partie : le tableau et *Résoudre* les prennent seuls) et
*Exporter…* : EPD écrit chaque coup à trouver en bm et les clés des thèmes en c0 (en c1 après un commentaire) ; PGN
écrit chaque partie jusqu'à la position depuis sa base, le coup joué là et la solution en variante (la position seule
quand la base n'est plus là). Échap, ou *‹ Collections*, revient à la liste.

Une collection se résout depuis la section Problèmes : *D'où* *Une collection*, puis *Comment* : une série de 20 dans
son ordre, depuis là où elle s'est arrêtée, ou une course, ses exercices mélangés. Une solution écrite décide ; sans
elle, et pour am, le moteur d'analyse juge : 2 secondes sur la position, 2 après votre coup, juste à 0,3 pion au plus du
meilleur (0,5 pour am), comme pour vos erreurs. Une course avec pendule laisse de côté les exercices que le moteur juge.
Un indice coûte comme dans les problèmes (voir [Les indices, échelon par échelon](#les-indices-échelon-par-échelon)) :
après le moment ou l'idée, un exercice résolu n'est plus juste du premier coup dans les résultats de la collection ;
après la pièce ou le coup, il est manqué. Les collections ne touchent pas à votre classement. Elles sont gardées dans le
dossier `puzzles/collections` du profil.

### Des exercices tirés d'une base
<!-- en: exercises-from-a-database a8514eca -->

Chacune de vos bases contient des exercices : des positions de ses parties où un seul coup gagne, ou sauve la partie,
trouvées par le moteur en arrière-plan et réunies en une collection (voir [Collections
d'exercices](#collections-dexercices)). *Tirer des exercices…*, dans la barre de la liste des parties à côté de
*Rapport*, sur la page propre de la base, ou dans Ctrl+K sur la page Bases, ouvre un panneau sous la liste, qui reste à
vous pendant ce temps. Il prend les parties choisies dans la liste, sinon celles du filtre, sinon toutes les parties de
la base (*Tirer des exercices · les 1 240 parties du filtre*). Une base lue sans copie n'en a pas : importez d'abord ses
parties dans une base. Échap ferme le panneau.

- **Lesquels** : *Un seul coup gagne nettement* : le meilleur coup à +2 ou plus, le suivant à +0,5 au plus, juste après
  une erreur de l'adversaire qui a donné 2 pions ou plus (le meilleur du camp au trait maintenant, par rapport à sa vue
  de la position avant le coup de l'adversaire). *Un seul coup sauve la partie* : le meilleur à −0,5 ou plus, le
  suivant à −2 au plus, sans erreur nécessaire. Un coup qui gagne sans erreur juste avant lui n'est ni l'un ni l'autre,
  même quand tous les autres coups perdent : il prolonge ce qui était gagné avant. Laissées de côté : une recapture sur
  la case que le coup de l'adversaire vient de prendre, et une sortie d'échec à trois coups légaux ou moins.
- **Dans les parties** : à partir du coup 10, *les deux camps* ou *le camp de vos noms* (voir [Vos noms](#vos-noms)).
- **Moteur** : le moteur d'analyse avec les options de sa bibliothèque, dans des processus d'un thread chacun, une table
  de hachage de 64 Mo, le mode analyse activé, une nouvelle partie pour chaque partie. Chaque position passe un tri à
  100 000 nœuds avec deux lignes ; celles que le tri garde sont confirmées à 1 000 000 de nœuds, de nouveau deux lignes.
  Ses threads se choisissent dans la part de l'ordinateur : les tournois, la page Échiquier, un bot Lichess, les projets
  d'analyse et les recherches de nouveautés gardent d'abord leurs cœurs, la recherche prend ce qu'ils laissent, et un
  processus attend tant qu'il n'y en a aucun.
- **Ce que cela prend** : une estimation d'après la mesure propre de RookStudio, 2,8 s par partie sur un thread et
  environ 90 exercices pour 100 parties (54 gains et 36 sauvetages sur les 100 premières parties de la base Lichess de
  janvier 2013) ; le temps vaut pour les threads choisis. Avec le seul camp de vos noms, seules vos parties comptent, et
  deux fois moins d'exercices.
- **Le résultat** : une collection nommée d'après la base et les parties (*Exercices · Lichess, janvier 2013 · Elo
  1800* : les mots du filtre, ou combien de parties ont été choisies), remplie au fil de la recherche. Ses exercices se
  résolvent comme ceux des autres collections, le coup du moteur étant celui à trouver ; leurs manqués vont à la
  révision du jour (*Ses manqués vont à revoir*, cochée au départ).

*Lancer, en arrière-plan* (Entrée) la commence. Sa carte prend alors la place du panneau : *La recherche d'exercices
tourne* (ou *est en pause*, *attend pendant que l'Échiquier analyse*, *attend : une partie se joue en direct*, *attend
un cœur libre*), une barre, les parties faites, les exercices trouvés et le temps restant (*1 240 parties sur 17 018 ·
931 exercices · encore environ 1 h 55 min*, d'après son propre rythme une fois quelques parties faites), *Pause* (puis
*Reprendre*), *Annuler (ce qui est trouvé reste)*, *Résoudre ceux déjà trouvés* et *La collection*. *En cours*, sur la
page Accueil, a sa ligne, un clic ramenant à la carte, avec *Annuler* ; Ctrl+K a *La recherche d'exercices : mettre en
pause* (ou *reprendre*), *La recherche d'exercices : annuler* et *La recherche d'exercices : résoudre ceux déjà
trouvés*.

La recherche attend pendant que la page Échiquier analyse (l'analyse, ou celle d'une partie), et pendant qu'une de vos
parties sur Lichess verrouille les aides (voir [Fair-play](#fair-play)) ; en pause, elle libère ses moteurs. Une seule
recherche tourne à la fois : le panneau d'une autre base dit laquelle tourne, avec *Sa collection* et *L'annuler (ce qui
est trouvé reste)*. Fermer RookStudio l'arrête, et elle reprend là où elle en était au démarrage suivant, une partie en
cours reparcourue, rien de trouvé deux fois ; son état est gardé dans `exercise-hunt.json` du profil. Un moteur qui
échoue la met en pause, avec la raison ; supprimer sa collection l'arrête. À la fin, un avis dit combien d'exercices ont
été trouvés et où, et le journal garde les comptes après chaque filtre : les parties et les positions cherchées, celles
où un seul coup décide, celles qui restent sans les recaptures et les sorties d'échec forcées, celles gardées pour la
confirmation, les exercices (gains et sauvetages) et ceux manqués dans la partie, et le temps du moteur.

Chaque exercice garde sa partie (sa base, son numéro, le coup, les joueurs, l'événement, la date et le résultat), ce
que fait son coup, l'évaluation du meilleur coup et celle du suivant avec ce coup, le coup joué dans la partie, la ligne
du moteur, et quatre thèmes au plus, d'après les faits du commentaire sur le meilleur coup et sa ligne : les thèmes de
problèmes de Lichess là où l'un convient (*Fourchette*, *Clouage*, *Pièce en prise*, *Mat en 2*…) et quelques-uns
propres à RookStudio (*Échec*, *Dame gagnée*, *Menace de mat*…), un échec d'abord. Rien ne quitte la machine.

### Woodpecker
<!-- en: woodpecker b20c5e45 -->

*Comment* *Woodpecker* résout un jeu fixe en cycles, chacun visant la moitié du temps du précédent (la méthode d'Axel
Smith et Hans Tikkanen, *The Woodpecker Method*). *Un nouveau jeu…* le tire une fois pour toutes : des problèmes de la
base par thèmes, classements (proposés : de votre classement moins 200 à plus 100) et taille (de 50 à 500, 100 proposé),
ceux jamais vus d'abord ; ou une collection, entière ou ses premiers exercices. Un seul jeu est en cours à la fois.

Le premier cycle n'a pas d'objectif : il mesure. Chaque cycle mélange l'ordre ; sa pendule compte le temps passé sur les
problèmes, pas les pauses : Échap le met en pause, et la ligne de la page Accueil ou la section Problèmes le reprend là
où il s'est arrêté. Un problème manqué montre sa solution et revient au cycle suivant ; il ne va pas dans la révision du
jour. Alt+H donne les indices (voir [Les indices, échelon par échelon](#les-indices-échelon-par-échelon)) : leur moment
et leur idée laissent un problème juste dans le cycle, leur pièce et leur coup le font compter comme manqué. À la fin
d'un cycle : les temps et les justes des cycles, et l'objectif suivant (la moitié du dernier, jamais
moins de 10 secondes par problème) après un repos de deux jours, proposé et jamais imposé ; la page Accueil dit quand le
cycle suivant est prêt. Un cycle qui tient son objectif avec 95 % de justes termine le jeu. Les jeux attendent dans la
section Collections avec leurs cycles : *Reprendre*, *Redémarrer* (un nouveau cycle 1), *Supprimer…* (Ctrl+Z le
rétablit). Votre classement reste tel quel. Les jeux sont gardés dans le dossier `puzzles/woodpecker` du profil.

### Vos erreurs en exercices
<!-- en: your-mistakes-as-exercises 9d3a8305 -->

Les erreurs de vos propres parties reviennent en exercices : la position avant votre coup, pour trouver mieux. Vos
parties sont celles où vous jouez sous un de vos noms (voir [Vos noms](#vos-noms)), dans vos bases. Chacune qui a un
bilan (voir [Le bilan d'une partie](#le-bilan-dune-partie)) donne les coups que le bilan a marqués **?** et **??** de
votre côté, là où un meilleur coup est net : le bilan a cherché la position assez profondément pour nommer son meilleur
coup (sa troisième passe au moins), et la partie n'était pas décidée de toute façon (le meilleur coup du bilan vous
garde dans la partie ; votre coup n'a pas gardé un gain). Les imprécisions (?!) sont laissées de côté : elles ont
rarement une seule bonne réponse.

La section **Mes erreurs** compte les exercices et les parties d'où ils viennent, ceux à revoir aujourd'hui, les
nouveaux et ceux que vous savez, à revoir plus tard. Leurs types viennent de *Ce qu'il faut travailler* de chaque
bilan : fourchettes, pièces laissées en prise, finales de tours… ; une pastille pour chacun limite la liste et la séance
à ce type, *Tous les types* les prend tous. La liste donne pour chaque exercice sa partie, où et quand elle a été jouée,
votre coup et celui du bilan, et quand il revient. *Commencer · N exercices* (Entrée) demande ceux à revoir, puis les
nouveaux du jour (autant par jour que les nouvelles positions des répertoires).

Vos dernières parties sans bilan sont indiquées sous la liste : *En faire le bilan · en arrière-plan* en fait le bilan
l'une après l'autre, comme la page Échiquier fait le bilan d'une partie (son moteur, ses réglages, les processus laissés
à côté d'un tournoi), chaque bilan gardé avec sa partie ; leurs exercices viennent partie par partie. La progression, le
temps restant et *Annuler* s'affichent pendant ce temps ; les bilans attendent pendant que la page Échiquier analyse.

**Un exercice** prend la page Échiquier, dont la colonne devient celle de l'exercice, comme le fait l'entraînement des
répertoires : la partie jusqu'à la position, de votre côté, le dernier coup de l'adversaire en vert pâle ; sous
l'échiquier, quand elle a été jouée et ce que vous avez joué alors. Jouez votre coup sur l'échiquier, ou tapez-le. Le
meilleur coup du bilan est juste aussitôt ; tout autre coup est cherché par le moteur du bilan aux réglages du bilan (un
thread, son nombre de nœuds, depuis une table vide), et il est juste quand il perd 0,3 pion au plus par rapport au
meilleur coup du bilan, ou garde un gain que le bilan ne marquerait pas. Le moteur, l'arbre et vos notes sont masqués
pendant la question.

- **Alt+H** : l'indice suivant (voir [Les indices, échelon par échelon](#les-indices-échelon-par-échelon)) : le
  moment (ce que votre coup a coûté dans la partie), l'idée, la pièce cerclée de bleu, le coup.
- **Espace** : « Je ne sais pas » ; le coup du bilan est montré.
- **Échap** : arrêter ; ce qui a été répondu est gardé.

Chaque réponse est notée d'elle-même, comme une position d'un répertoire : juste du premier coup, *correct* ; juste après
le moment, l'idée ou la pièce d'un indice, ou après plus de 20 secondes, *difficile* ; juste après que le coup a été
montré, ou fausse, *à revoir*. Juste : la ligne du bilan et celle de votre
partie, ce que le bilan disait de votre coup, et quand l'exercice revient ; *Ouvrir la partie à ce coup* l'ouvre sur la
page Échiquier. Faux : votre coup en orange, le coup du bilan en flèche verte, et ce que le moteur a trouvé après le vôtre ;
*Réessayer* (Entrée) le fait rejouer sans compter de nouveau ; un exercice manqué revient quelques exercices plus tard,
puis le lendemain.

Les exercices à revoir comptent dans la révision du jour (voir [La révision du jour](#la-révision-du-jour)), *Seulement
mes erreurs* les révise seuls ; Ctrl+K a *Réviser mes erreurs* et *Exercices tirés de mes erreurs*. Une position que
votre
répertoire entraîne n'est pas prise ici : elle se travaille sur la page Ouvertures. Une partie retirée de sa base emporte
ses exercices avec elle. Les exercices et leurs cartes sont gardés dans le dossier `mistakes` du profil
(`exercises.json`, et `answers.jsonl`, une ligne par réponse) ; vos parties ne changent pas, et rien ne quitte la
machine. Ce que disent vos parties ordonne aussi les thèmes des problèmes : les types de vos erreurs du dernier mois
viennent en premier parmi eux, indiqués sous les pastilles.

### Vos noms
<!-- en: your-names 439f57d6 -->

*Réglages › Vos noms* (ou la section *Mes erreurs*, avant tout nom) liste les noms sous lesquels vous jouez, comme vos
bases les écrivent : une partie où l'un d'eux joue est la vôtre. Un nom correspond par ses mots entiers, sans tenir
compte de la casse ni des accents : *Tester* est *Tester, Sam* et *TESTER, S.*, *Sam Tester* est *Tester, Sam*, mais
*Test* n'est personne. Cliquez sur un nom pour le retirer : les exercices de ses parties s'en vont, mais leurs cartes
sont gardées, et reviennent avec eux si vous ajoutez de nouveau le nom.

Les noms de vos comptes comptent aussi, en entier : *erik* est le joueur *Erik*, pas *Erikson, Erik*. Celui de votre
compte Lichess associé compte de lui-même. Votre pseudo sur chess.com se tape dans le second champ, ou se dit par *C'est
moi* sur la fiche d'[un joueur de chess.com](#un-joueur-de-chesscom) ; vous pouvez en avoir plusieurs. À côté, *Importer
ses parties…* ouvre cette fiche, et *Ses parties ›* leur base une fois qu'elles y sont. Taper le pseudo ne demande rien
à chess.com.

### Deviner les coups
<!-- en: guessing-the-moves 2f61c9e2 -->

**Deviner les coups** rejoue une partie de vos bases d'un côté : à chacun de ses coups, vous devinez celui qui a été
joué. Le moteur note chaque réponse par rapport au coup de la partie : *comme la partie* 3 points ; *aussi bon* selon
le moteur (0,2 pion de moins au plus, ou mieux) 2 ; *jouable* (0,5 pion de moins au plus) 1 ; sinon aucun. C'est le
moteur d'analyse, sur un thread, une seconde par recherche : la position de la question (ses deux meilleurs coups) et le
coup de la partie pendant que vous réfléchissez, puis votre réponse.

*Une partie au hasard* en tire une de la base choisie, à travers un filtre : le filtre rapide de la liste des parties
(joueurs, événement, un code ECO, une année) et l'Elo des joueurs. Choisissez votre camp, puis *Commencer · une partie
au hasard* (Entrée). Les coups qu'ont joués beaucoup de parties de vos bases (leur arbre d'ouvertures) sont la théorie :
avec *Les coups de la théorie passent d'eux-mêmes* (gardé pour la prochaine fois), l'exercice commence là où la partie
les quitte ; décochée, ils sont demandés quand même, mais pas comptés (*théorie (dans vos bases) : non comptée*). *La
partie de la page Échiquier* fait deviner la partie affichée depuis sa position, pour le camp au trait : Ctrl+K *Deviner
les coups* sur la page Échiquier.

La partie prend la page Échiquier, dont la colonne devient celle de l'exercice ; la partie n'est pas modifiée, et ses
coups suivants ne sont pas montrés. Après chaque réponse : votre coup en flèche bleue, celui de la partie en flèche
verte, les points et les deux évaluations ; la partie continue d'elle-même après un instant (Entrée aussitôt), la
réponse de l'adversaire jouée, et le coup suivant est à vous. En dessous : chaque réponse et ses points ; en haut, le
score jusqu'ici et son pourcentage.

**Une réponse qui vaut 0 ou 1** et qui n'est pas le coup de la partie montre pourquoi : la réponse jouée, ses cases en
orange, la réplique du moteur en rouge, et *Pourquoi :* cette réplique et la ligne qui suit, quatre coups au plus, avec
l'évaluation, et ce que la réponse perd quand c'est un mat ou du matériel (*Pourquoi : 20…Qxf6 21.Kh1 Kf8 22.Rxd7
(−5,99)*). *Un second essai* (Entrée) joue un autre coup à sa place, qui vaut ses points moins un, 2 au plus ; le même
coup est refusé. *Montrer le coup* (Espace) montre le coup de la partie, la première réponse gardant ses points. Un coup
qui ne vaut finalement rien, montré ou après un second essai manqué, revient dans la révision du jour comme un coup
manqué dans la visite guidée (voir [La révision du jour](#la-révision-du-jour)) : la position avant le coup de la
partie, le coup de la partie ou un coup aussi bon à trouver ; une position qui a déjà sa carte la garde.

**Un indice** (Alt+H) monte l'échelle (voir [Les indices, échelon par échelon](#les-indices-échelon-par-échelon)),
d'après la recherche de la question : un point de moins sur le coup pour chaque échelon montré. Quand le coup de la
partie n'est pas le meilleur du moteur, l'échelle mène au coup de la partie, sans le moment. **Une pause** (P, ou *Pause
· analyser · P*) ouvre l'onglet Analyse et le moteur sur la position de la question, les coups suivants de la partie
toujours masqués ; les coups joués pendant ce temps sont ceux de l'analyse, pas de la partie, et ← et → les parcourent.
P de nouveau, ou Échap, revient à la question (*Revenir à l'exercice · P*) ; le temps de la pause n'est pas compté, et
une de vos parties en direct sur Lichess y met fin.

À la fin : le pourcentage des points et son mot, *Maître* à partir de 90 %, *Expert* à partir de 80, *Bon joueur de
club* à partir de 70, *Joueur de club* à partir de 55, sinon *Débutant* (pas d'estimation Elo : les points ne sont pas
étalonnés pour cela) ; vos points, combien de réponses étaient le coup de la partie, les pions perdus par coup en
moyenne, le temps, pauses exclues ; les coups tactiques trouvés parmi ceux rencontrés, les erreurs perdantes, les
seconds essais et combien ont réussi (un coup aussi bon que celui de la partie, ou celui de la partie), les indices, et
les coups de la théorie non comptés ; puis les coups qui vous ont coûté le plus, une première réponse réparée par un
second essai parmi eux (un clic montre leur position). Un coup tactique est un coup de la partie qui est le meilleur du
moteur, le suivant moins bon de 1,5 pion ou plus, et ni une recapture sur la case qui vient d'être prise ni une sortie
d'échec à trois coups ou moins : trouvé quand votre réponse a marqué 2 ou 3. Une erreur perdante est une réponse qui
perd 2 pions ou plus par rapport au coup de la partie, ou qui change un gain en nulle ou une nulle en perte. Toute la
partie est sur l'échiquier, ← et → la parcourent ; Entrée ou Échap revient à la page Entraînement. Chaque partie
devinée est gardée dans le dossier `guess` du profil avec ces comptes ; la page Entraînement montre le pourcentage et le
mot de la dernière.

### Deviner le prochain coup d'une partie en direct
<!-- en: guessing-a-live-games-next-move 484b6e8a -->

Pendant que la page Échiquier suit une partie en direct (*Suivre sur l'échiquier*, depuis la mosaïque d'une diffusion,
Lichess TV ou les parties d'un joueur suivi), *Deviner le prochain coup · Maj+Alt+G* dans sa colonne, Maj+Alt+G ou
Ctrl+K *Deviner le prochain coup* active le pronostic. Un coup joué sur l'échiquier à la dernière position de la partie
est alors votre pronostic du suivant : montré en bleu, jamais entré dans la partie, et modifiable jusqu'à l'arrivée du
coup ; un coup à une autre position est refusé (d'abord *Retour au direct*). Quand le coup arrive, le moteur d'analyse
note le pronostic en arrière-plan avec le barème de Deviner les coups (comme joué 3, aussi bon 2, jouable 1), environ
une seconde sur chaque position, sur un thread (*Joué : 12.Ng3 · vous : 12.Bc2 · aussi bon selon le moteur (12.Bc2
+0,11, 12.Ng3 +0,12) · 2 points*) ; un pronostic qui était le coup joué a ses 3 points sans le moteur. Les coups qui
arrivent plus vite que le moteur ne les pèse attendent, quatre au plus, les plus anciens laissés de côté au-delà, et le
bandeau le dit.

Le bandeau compte les pronostics de cette partie, ceux comme joué et leurs points, et les pronostics de la ronde, gardés
avec la diffusion dans `guess/live.json` du profil. Un clic sur *activé*, Maj+Alt+G de nouveau ou Ctrl+K *Arrêter de
deviner le prochain coup* le désactive ; de même la fin du suivi, ou une de vos parties qui passe en direct sur Lichess.
Il demande un moteur d'analyse ; rien de plus n'est demandé à Lichess. Maj+Alt+G est une touche de *Réglages* >
*Touches*.

### Les finales contre les tables
<!-- en: endgames-against-the-tables 0d0bad40 -->

La section **Finales** est un catalogue de finales à gagner ou à tenir, jouées contre les tables de finales : dix-huit,
en quatre groupes. *Mats élémentaires* : la dame, la tour, les deux fous, fou et cavalier. *Pions* : l'opposition, la
règle du carré, le pion passé éloigné, la manœuvre de Réti. *Tours* : Lucena, Philidor, Vancura, tour contre pion, tour
et deux pions contre tour. *Pièces et dame* : dame contre tour, dame contre pion, le mauvais fou, tour contre fou, fou
contre cavalier. Chacune dit ce qu'elle demande (*mat*, *gain* ou *tenir la nulle*) et où vous en êtes : *à faire*,
*fait*, *fait en 9 (les tables : 7)* pour un mat, *à refaire* après une faute. Une finale à laquelle les tables
disponibles ne
peuvent pas répondre est grisée, ses pièces indiquées (voir [Des tables pour les finales](#des-tables-pour-les-finales)) ;
survolez-en une pour l'idée qui la gagne ou la tient. Un clic la joue ; ensuite ↑ et ↓ en choisissent une autre et
Entrée la joue. *leçon ›*, au bout de chaque ligne, ouvre sa leçon dans la section Cours, ses positions expliquées une à
une (voir [Les cours](#les-cours)) ; la carte de la section sur Aujourd'hui les compte (*18 leçons dans Cours*). Ctrl+K
a *Finale : Lucena* et les autres.

**Une finale** prend la page Échiquier, dont la colonne devient celle de la finale, comme le font les problèmes ; la
partie de l'échiquier attend parmi les parties récentes. Vous jouez de votre côté ; les tables répondent à chaque coup
par celui qui résiste le plus longtemps (avec les tables Syzygy, le plus long jusqu'à la prochaine prise ou le prochain
coup de pion, et parmi les coups aussi longs celui qui vous laisse le moins de bonnes réponses). Au-dessus de la
question : le verdict des tables maintenant (*Les tables : les Blancs gagnent*), et à quelle distance, les coups
jusqu'au mat quand Lichess les connaît, sinon les coups au plus avant une prise ou un coup de pion.

La colonne propose aussi l'adversaire, gardé pour les finales suivantes. Pour défendre une finale que vous gagnez, *Le
défenseur* : *les tables, la plus longue résistance* ; *comme un humain, Maia-3 à 1500*, les coups des joueurs du
classement de la page Jouer, tirés aussi souvent qu'ils les jouent, erreurs comprises, pour que le gain se joue comme
contre une personne (Maia-3 dans votre profil, voir [Un adversaire qui joue comme un
humain](#un-adversaire-qui-joue-comme-un-humain) ; sinon les tables défendent, et la carte le dit) ; ou *chances
pratiques*, parmi les coups qui gardent le résultat des tables, celui qui vous laisse le plus de réponses qui laissent
échapper le gain. Pour attaquer une finale que vous tenez, *L'attaquant* : *les tables, le moins de façons de tenir*, ou
*chances pratiques*, le coup qui vous laisse le plus de réponses qui perdent (voir [Les chances
pratiques](#les-chances-pratiques)). Les chances pratiques pèsent chaque réponse dans les tables sur votre disque ; avec
les tables en ligne de Lichess, ce sont les tables qui jouent.

- **Ctrl+Z** : reprendre votre dernier coup et la réponse des tables.
- **Alt+H** : l'indice suivant (voir [Les indices, échelon par échelon](#les-indices-échelon-par-échelon)) : le
  moment (le verdict des tables et combien de coups le gardent : *Gain : 3 coups le gardent.*), l'idée de la finale,
  puis le bon coup en flèche verte. Le moment et l'idée sont gratuits ; après le coup, la finale compte comme faite avec
  aide.
- **Recommencer** : retour au départ. **Échap** : arrêter.

Chaque coup est jugé aussitôt. Un coup qui change un gain en nulle, ou une nulle en perte, est une faute : les tables
répondent, puis la colonne le dit (*1.Rd5? Re7 : c'est nulle, maintenant*) avec les coups qui gardaient le résultat
(*Coups qui gardaient le gain : 1.Rd6!, 1.Rf6!*, leurs cases en vert, votre coup en orange) et l'idée de la finale.
*Reprendre* (Entrée, ou Ctrl+Z) le fait rejouer ; *Voir le gain* le reprend et écrit la ligne des tables à partir de là ;
*Continuer quand même* continue dans le nouveau verdict. En dessous, le verdict au départ et chaque coup qui l'a changé.

Un gain compte au mat, ou dès qu'un de vos pions devient dame ou que l'autre roi est seul, le gain gardé ; dans les mats
élémentaires, le mat lui-même est le but, vos coups comparés au mat des tables depuis le départ. Une nulle compte quand
une règle annule la partie (pat, matériel insuffisant, la triple répétition, les cinquante coups), ou après 15 coups
tenus. À la fin : *Recommencer* (Entrée), *Suivant :* la finale suivante pas encore faite, *Revenir à la page
Entraînement*.

La position d'avant une faute devient une carte de la révision du jour (voir [La révision du
jour](#la-révision-du-jour)) : elle revient le lendemain, la finale rejouée à partir d'elle, puis à intervalles plus
longs chaque fois que vous la gagnez ou la tenez sans faute (avec de l'aide, elle compte comme difficile ; une faute,
comme manquée). Ctrl+K *Réviser les finales manquées*.

**Tirées de vos parties** prend les positions de 7 pièces ou moins parmi vos erreurs (voir [Vos erreurs en
exercices](#vos-erreurs-en-exercices)), là où le bilan de votre partie a vu le gain, ou la nulle, s'échapper. *Commencer* les
joue l'une après l'autre contre les tables, chacune depuis la position avant votre coup ; une position que les tables
disent perdue de toute façon est laissée de côté. Les résultats et les cartes sont gardés dans le dossier `endgames` du
profil (`record.json`).

### Des tables pour les finales
<!-- en: tables-for-the-endgames 0e49bbca -->

Les tables sont celles de votre disque, les dossiers Syzygy des tournois (*Adjudication* > tables de finales, voir [Les
tables de finales sur la page Échiquier](#les-tables-de-finales-sur-la-page-échiquier)), avec celles du profil une fois
téléchargées ; pour plus de pièces qu'elles n'en contiennent, celles de Lichess en ligne, jusqu'à 7 pièces, avec votre
accord pour les tables en ligne (celui de la page Échiquier, voir [En ligne pour l'analyse](#en-ligne-pour-lanalyse)).
Pendant qu'un tournoi joue dans le processus du programme, les tables du disque sont à lui : celles de Lichess
répondent en attendant, ou la finale attend.

Quand une finale demande des tables que vous n'avez pas, la section le dit (*Pas de tables pour « Lucena »*) et propose
trois solutions :

- **Télécharger les tables de 3 à 5 pièces** (290 fichiers, 938 Mo) depuis le miroir de Lichess, un fichier à la fois,
  les plus petits d'abord : les finales de 3 et 4 pièces sont prêtes en quelques secondes, les autres à mesure que leurs
  fichiers arrivent. Un téléchargement interrompu reprend là où il s'était arrêté (*Continuer*) ; chaque fichier est
  vérifié (sa taille et la marque de Syzygy). Les tables vont dans le dossier `syzygy` du profil et, une fois toutes là,
  dans les dossiers des tournois.
- **Un dossier de tables déjà sur le disque…** : choisi aussi pour les tournois.
- **Celles de Lichess, en ligne** : jusqu'à 7 pièces, une requête par position jouée ; les choisir donne l'accord.

Sans tables, les finales qui en ont besoin sont grisées, chacune avec ce qu'il lui faut ; les autres exercices
fonctionnent. En ligne, une coupure fait attendre la finale : votre coup est gardé, et jugé quand le réseau revient
(*Réessayer maintenant* n'attend pas) ; un 429 attend la minute que demande Lichess. Ce qui quitte la machine : avec les
tables du disque, rien ; avec celles de Lichess, chaque position jouée, sous forme de FEN ; pour le téléchargement, la
demande de chaque fichier.

### Mats
<!-- en: mates 803d99bd -->

La carte **Mats** (dans la section Finales, à laquelle mène la carte de la section Aujourd'hui) lance 20 problèmes de mat
de Lichess (voir [Problèmes](#problèmes)) : en 1 à 5 coups, ou par motif (du couloir, de l'étouffé, d'Anastasia, arabe,
de Boden, des deux fous, du crochet), chaque pastille avec la fréquence à laquelle vous le résolvez du premier coup. Ils
viennent de la base sur votre disque, sinon d'un lot de votre compte Lichess ; sans l'un ni l'autre, le clic mène à la
section Problèmes. Les mats élémentaires contre les tables sont dans le catalogue ci-dessus, vos coups comptés par
rapport au mat des tables.

### Vision de l'échiquier
<!-- en: board-vision dd34b350 -->

La section **Vision** entraîne à voir l'échiquier dans votre tête. Rien ne quitte la machine ; les records sont gardés
dans le `vision.json` du profil.

**Coordonnées** : trente secondes de cases. *Trouver la case* : une case est nommée, cliquez dessus sur un échiquier
sans ses lettres ni ses chiffres ; *Nommer la case* : une case est marquée en bleu, tapez son nom (une lettre, puis un
chiffre). Vu des Blancs, des Noirs, ou *Au hasard*, l'échiquier tournant case après case. Une faute montre la case
demandée en vert et la vôtre en orange. À la fin, votre compte et votre record pour cette façon et ce côté. Entrée commence,
Échap arrête.

**À l'aveugle** : une partie contre le moteur de la page Jouer, à la force et avec les ouvertures choisies là-bas
(*Changer sur la page Jouer*, voir [Contre un moteur](#contre-un-moteur)). Vous jouez les Blancs, les Noirs ou l'un ou
l'autre au hasard ; l'échiquier masque toutes les pièces, toutes les pièces après le 10e coup, ou toutes sauf les pions,
le dernier coup marqué. Tapez vos coups, ou jouez-les sur l'échiquier ; les coups joués jusqu'ici sont écrits dans la
colonne. Gardez Maj enfoncée un instant pour voir les pièces pendant 2 secondes, trois fois par partie ; F2 demande *Où
est… ?* d'une pièce que ses mots seuls désignent (*le fou noir de cases noires*) : cliquez sur sa case, ou tapez-la.
Votre pendule est longue, celle du moteur courte ; chaque partie est ajoutée au `games/blindfold.pgn` du profil.

**Une ligne lue de tête** : une position d'une ouverture connue, les six coups qui suivent écrits à côté sans que les
pièces bougent, puis une question : quelle pièce est sur une case qu'ils ont changée ? Cliquez sur la réponse, ou tapez
la pièce comme l'écrit le FEN (*N* un cavalier blanc, *n* un noir, *-* une case vide) ; l'échiquier montre alors la
position après les coups. Dix lignes par série.

### Succès
<!-- en: achievements ddf969e5 -->

La section **Succès**, la dernière de la page Entraînement, fait des étapes de votre entraînement à travers ses types :
onze succès de trois niveaux chacun, *bronze*, *argent* et *or*, chacun un chiffre à viser (d'autres programmes les
appellent des badges). Son titre compte les niveaux obtenus (*12 succès sur 33*, puis ceux de chaque médaille). Une
ligne pour chacun donne ce qu'il compte, ses trois seuils en médailles, remplies une fois obtenues (sous la souris,
quand elle a été obtenue, ou ce qui manque encore), et où vous en êtes : une barre jusqu'au niveau suivant et quelques
mots (*meilleure série 19 · encore 6 pour le niveau argent*, *12 sur 18*, *pas encore*), ce qui reste étant dit une
fois que vous êtes aux trois quarts du chemin.

- **Séries de problèmes du premier coup** (10, 25, 50) : votre plus longue suite de problèmes d'une série, hors ligne,
  chacun juste du premier coup sans indice. Les problèmes Lichess en ligne et la révision du jour sont ignorés, et toute
  autre réponse met fin à la suite ; les courses, les collections et Woodpecker gardent leurs propres chiffres.
- **Classement aux problèmes** (1600, 1900, 2200) : le classement RookStudio de vos problèmes hors ligne tel qu'il est
  maintenant (voir [Problèmes](#problèmes)), pas votre classement Lichess.
- **Woodpecker** (1, 3, 7) : les cycles terminés, tous les jeux comptés (voir [Woodpecker](#woodpecker)).
- **Finales maîtrisées** (6, 12, 18) : les finales de la section Finales gagnées ou tenues une fois contre les tables
  sans faute et sans aide (un coup repris, le coup d'un indice, *Voir le gain*), sur leurs dix-huit.
- **Mes erreurs comprises** (25, 100, 250) : les exercices de vos erreurs que vous connaissez.
- **Répertoire appris** (50, 200, 500) : les positions de vos répertoires que vous connaissez, tous les répertoires
  comptés.
- **Parties avec bilan** (10, 50, 200) : vos propres parties, sous vos noms (voir [Vos noms](#vos-noms)), qui ont un
  bilan, fait sur la page Échiquier ou en arrière-plan, comme *Mes erreurs* les trouve.
- **Bon devin** (1, 5, 20) : les parties de *Deviner les coups* avec 70 % de leurs points ou plus : *Bon joueur de
  club*, *Expert* ou *Maître*.
- **Cours terminés** (1, 5, 20) : les parties d'un cours dont chaque question a sa réponse, celles des leçons de finales
  aussi.
- **Calcul** (10, 50, 200) : les exercices de calcul résolus, avec la moitié de leurs points ou plus ; un exercice
  résolu de nouveau compte une fois.
- **Régularité** (7, 30, 100) : votre plus longue suite de jours d'entraînement d'affilée. Un jour d'entraînement est
  celui de la révision du jour, de 4 h à 4 h, avec au moins une réponse de n'importe quel type : problèmes et courses,
  collections, Woodpecker, finales, vos erreurs, vos répertoires, parties devinées, cours, calcul, positions jouées avec
  un objectif, vision de l'échiquier. Votre suite actuelle, indiquée à côté, continue tant qu'aujourd'hui n'a pas encore
  d'entraînement.

Un exercice ou une position que vous connaissez est un que vous avez bien répondu depuis qu'il était nouveau, ou depuis
votre dernier échec : passé ses premières étapes d'apprentissage dans la répétition espacée. Manqué de nouveau, il n'est
plus connu jusqu'à ce que vous y répondiez juste. Un niveau atteint est obtenu pour de bon : il n'est jamais repris, même
quand son chiffre redescend (un classement qui baisse). Au premier décompte, les niveaux déjà atteints sont donnés d'un
coup, sans un mot.

**Sur la section Aujourd'hui**, un bandeau sous les cartes donne le dernier niveau obtenu et quand (*Finales maîtrisées ·
argent (12 sans faute) · hier*), *le plus proche*, le niveau dont vous êtes le plus près, selon la part du chemin de
votre niveau au suivant (*le plus proche : Parties avec bilan, argent · 48/50*), et *12 sur 33 · tous les succès* ; un
clic mène à la section. **Sur la page Accueil**, un niveau obtenu aujourd'hui s'annonce une fois dans *En cours*
(*Nouveau succès : Finales maîtrisées, argent (12 sans faute)*, avec *· et 2 de plus* quand plusieurs sont venus le même
jour) : un clic ouvre la section et la ligne disparaît, sinon elle disparaît au jour d'entraînement suivant. Pas de son,
pas de fenêtre ; elle attend pendant qu'une de vos parties se joue en direct sur Lichess.

*Masquer les succès* les retire de la page Accueil et de la section Aujourd'hui : ils sont toujours comptés, et la
section reste, avec *Afficher les succès* pour les faire revenir. Ctrl+K a *Succès* et *Masquer les succès*, ou
*Afficher les succès*.

Tout est compté sur votre ordinateur, en arrière-plan, à partir des relevés que votre entraînement garde déjà, chaque
fois que la page Entraînement ou la page Accueil apparaît ; rien ne quitte la machine, et aucun compte n'est nécessaire.
`achievements.json` du profil garde les niveaux obtenus et quand, s'ils sont masqués, ce que la page Accueil a dit, et
les jours d'entraînement vus : un jour une fois compté reste, car certains relevés ne gardent que leur dernier jour.

## La page Jouer
<!-- en: the-play-page 2d5c7900 -->

La page **Jouer** a trois sections : *Contre un moteur*, une partie contre un moteur de votre bibliothèque ou un
adversaire qui joue comme un humain, jouée sur la page Échiquier ; *Un tournoi*, votre propre tournoi entre moteurs
(voir [Votre propre tournoi](#votre-propre-tournoi)) ; et *Sur Lichess*, vos parties Lichess jouées depuis RookStudio
(voir [Sur Lichess](#sur-lichess)) et les arènes et tournois suisses de Lichess (voir [Arènes et tournois
suisses](#arènes-et-tournois-suisses)) ; la section affichée en dernier revient. Elle est dans la barre après la page
Entraînement, dans les vues *Étude* et *Tout*. Une vue que vous avez créée avant elle ne change pas d'elle-même : la
page Accueil propose une fois de l'ajouter à la vue affichée (*L'ajouter à …*, ou *Pas maintenant*), et Ctrl+K *Jouer
contre un moteur* (ou *Jouer sur Lichess*) y mène en attendant, comme *Jouer contre un moteur* sur la page Accueil et
*La page Jouer* dans la carte *Jouer une partie…* de la page Échiquier. Contre un moteur, rien ne quitte la machine :
le moteur y tourne. Pendant qu'une de vos parties se joue en direct sur Lichess, la page le dit et ne lance aucune
partie contre un moteur (voir [Fair-play](#fair-play)).

### Contre un moteur
<!-- en: against-an-engine 540fdca6 -->

Le choix est gardé pour la partie suivante : une fois fait, *Jouer* (Entrée) suffit. L'adversaire, sa force et ses
ouvertures sont à gauche ; vous, l'objectif, le handicap, les aides et votre classement à droite, *Jouer* en dessous.

- **L'adversaire** : un moteur de votre bibliothèque, avec les forces qu'il peut prendre ; celui qui ne joue pas les
  règles choisies est grisé, avec la raison (*Gaia 4.5.1 ne joue qu'aux échecs et au Chess960*).
- **Sa façon de jouer**, des pastilles en dessous : *Un moteur*, le meilleur coup à sa force ; *Comme un humain*,
  Maia-3 à la place du moteur (voir [Un adversaire qui joue comme un
  humain](#un-adversaire-qui-joue-comme-un-humain)) ; *Pour les chances pratiques*, à pleine force, le plus difficile de
  ses bons coups (voir [Les chances pratiques](#les-chances-pratiques)) ; *En vous laissant des tactiques*, à sa force,
  de temps en temps un coup qui vous laisse une tactique (voir [Des tactiques à trouver](#des-tactiques-à-trouver)).
  Une façon de jouer que les règles désactivent est grisée, avec la raison. Sans moteur dans la bibliothèque, les
  pastilles restent affichées : *Comme un humain* n'en a besoin d'aucun.
- **Sa force**. Choisissez comment régler la force du moteur. Avec `UCI_Elo`, *À votre niveau* suit votre classement
  (voir [Votre classement contre les moteurs](#votre-classement-contre-les-moteurs)). *Niveau* utilise l’échelle du
  moteur. Par exemple, 60 % dans `Strength (sop)` n’a pas d’équivalent Elo connu. Pour associer une autre option
  numérique, ouvrez *Option de force…* et choisissez-la sous *Force* sur la fiche du moteur. La valeur choisie dans
  Jouer s’applique uniquement à la partie.
  *Profondeur* limite la recherche en demi-coups. *Nœuds par coup* limite le travail par coup. La pendule reste
  active dans les deux cas. Pour WinBoard, relisez les options du moteur afin de détecter `nps`. Avec un adaptateur
  WB2UCI externe, ces deux limites sont masquées. *Temps par coup* remplace uniquement la pendule du moteur.
  *Réglages des moteurs* conserve les valeurs de la fiche. *Pleine force* retire les limites choisies ici et
  désactive `UCI_LimitStrength`. Maia-3 utilise son propre classement et son temps de réflexion. Pour les chances
  pratiques, le moteur joue à pleine force.
- **Son style : ses ouvertures**, ce qu'il joue avant ses propres coups : *Les siennes* (pas de livre) ; *Vos bases*
  (les coups les plus joués là, dans toutes vos bases ayant un arbre d'ouvertures ou dans l'une d'elles) ; *Votre
  répertoire* (les coups contre lesquels vous vous êtes préparé, puis le moteur ; vous jouez la couleur du répertoire,
  que ce choix règle) ; *Les parties d'un joueur* (les coups qu'un joueur a joués avec la couleur du moteur, d'une base
  nommée *Lichess · nom*, comme en crée la préparation d'une partie contre lui, voir [Préparer une
  partie](#préparer-une-partie)) ; *Un livre de la bibliothèque* (un livre Polyglot ou CTG de la page Livres, ses coups
  à éviter écartés). *Varier* choisit au hasard parmi les coups joués au moins 5 fois, aussi souvent qu'ils ont été
  joués (les coups d'un livre aussi souvent que le disent ses poids, ceux d'un répertoire aussi souvent les uns que les autres) ; décoché, le coup le plus joué, le coup
  principal d'un livre d'abord. Une fois que ses ouvertures n'ont plus de coup pour la position, le moteur joue jusqu'à
  la fin. Son style, ce sont ses ouvertures : les réglages propres du moteur restent sur sa fiche. Avec un
  handicap, les ouvertures rencontrent des positions qu'elles n'ont pas, et le moteur joue dès le premier coup. En
  Chess960 et dans les variantes, les siennes seulement : aucune base ni aucun livre n'a leurs départs.
- **Vous** : les Blancs, les Noirs ou au hasard ; la cadence, une pastille (*15 + 10*, *40 coups en 90 min, puis 30
  min + 30 s*, *10 s par coup*…) ou *Autre…*, *La même pour les deux* ou, décoché, celle du moteur à part (temps
  inégal), voir [Les cadences](#les-cadences) ; *Il réfléchit sur votre temps (ponder)*, pour *Un moteur*, désactivé au
  départ. **Depuis** : *la position initiale*, *la position de l'Échiquier*, ou *une partie de pions*, les rois et les
  pions sur leurs cases habituelles pour la technique des finales de pions : *Huit pions contre huit*, *Six contre six,
  le centre ouvert*, *Trois contre trois sur une aile*, *Quatre contre trois sur une aile*, *Quatre contre trois, un
  pion sur l'autre aile*. **Les règles** : *Échecs*, *Chess960* (au hasard à chaque partie, ou par son numéro), ou l'une
  des sept variantes de Lichess (voir [Les variantes des échecs](#les-variantes-des-échecs)).
- **Le handicap** : ce que le moteur donne au départ : rien, son pion f, son cavalier b, sa tour a (le roque de ce côté
  disparaissant avec elle) ou sa dame ; une pièce qu'il n'a pas à son départ est grisée, et le Chess960 et les
  variantes n'en ont aucun. *Reprendre un coup* (autorisé sauf si décoché) et *Indices* (3 par partie) sont aussi des
  handicaps, comptés.
- **L'avertissement** : *M'avertir avant un coup perdant*, désactivé au départ, retient un coup qui perd 2 pions ou
  plus par rapport au meilleur, ou qui change le résultat à attendre, avant que le moteur le voie (voir [La partie
  contre un moteur](#la-partie-contre-un-moteur)). Il est grisé pendant qu'une de vos parties se joue sur Lichess, et une
  partie sur Lichess, classée ou amicale, ne l'a jamais (fair-play). Ctrl+K *M'avertir avant un coup perdant*, ou *Ne
  plus m'avertir avant un coup perdant*.
- **Ses remarques** : *Ses remarques pendant la partie*, désactivé au départ, laisse le moteur parler pendant la partie
  (voir [Les remarques de l'adversaire](#les-remarques-de-ladversaire)).
- **L'objectif** : *Aucun : une partie*, ou une position à jouer jusqu'au bout avec un objectif, chacun de vos coups
  noté (voir [Jouer une position](#jouer-une-position)).
- **Votre classement contre les moteurs**, au-dessus de *Jouer*, et *Compter cette partie* : une partie qui peut
  compter est cochée au départ, ses reprises, ses indices, son avertissement et ses remarques alors verrouillés, grisés
  sur la carte du handicap (voir [Votre classement contre les moteurs](#votre-classement-contre-les-moteurs)).

La partie compte dans le budget de cœurs (les threads du moteur, comme pour une partie jouée depuis l'échiquier ; un
thread pour Maia-3) ; la ligne à côté de *Jouer* le dit (*occupés sur votre temps aussi (ponder)* quand il réfléchit sur
votre temps), et la page dit quand la machine est pleine.

### Les cadences
<!-- en: time-controls 017daaaa -->

La ligne *Cadence* de la carte **Vous** de la page Jouer a ses pastilles : *3 + 2*, *5 + 3*, *15 + 10*, *90 + 30* (des
minutes, puis des secondes ajoutées par coup), la classique *40 coups en 90 min, puis 30 min + 30 s*, et *10 s par
coup*. **Autre…** ouvre un éditeur en dessous :

- **Les périodes**, trois au plus : *Période 1*, tant de *coups en* tant de minutes, plus des secondes par coup ; 0
  coup, *(le reste) en* : le reste de la partie. *+ Une période* en ajoute une (celle d'avant compte alors 40 coups, si
  elle durait jusqu'à la fin), *Retirer* en enlève une. Ce qui reste d'une période passe à la suivante ; une dernière
  période qui compte des coups revient.
- **Après chaque coup** : *un incrément*, les secondes ajoutées après le coup, ou *un délai* : la pendule attend ce
  nombre de secondes à chaque coup avant de décompter, et le temps non utilisé n'est pas gagné.
- **Ou** *un temps fixe par coup · 10 s*, les secondes dans le champ à côté : le moteur prend ce temps à chaque coup,
  ni plus ni moins.

Ce qui est réglé là devient la première pastille, gardée pour la prochaine fois. *La même pour les deux*, décoché, donne
au moteur une cadence à lui : deux lignes, *Votre cadence* et *Celle du moteur*, chacune avec ses pastilles ; un temps
inégal est aussi un handicap. Avec un temps fixe par coup pour les deux, *Vous aussi : 10 s par coup (sinon sans
pendule)* : coché, chacun de vos coups a ce temps, et un coup qui le dépasse perd au temps ; décoché, vous jouez sans
pendule.

Pendant la partie, la pendule de chaque camp est dans son bandeau ; un camp sans pendule n'en a pas, et une pendule
arrêtée est grise. Avec des périodes ou un délai, une ligne sous l'échiquier dit où vous en êtes : *Période 1 : 40 coups
en 1 h 30 · coup 12, encore 29 coups · puis 30 min + 30 s par coup*, et le délai quand il y en a un. Une pendule DGT
suit la partie, arrêtée pendant un délai et pendant la pause (voir [Échiquiers
électroniques](#échiquiers-électroniques)).

Le moteur reçoit ce que l'UCI prévoit : les coups restants jusqu'au prochain contrôle (`movestogo`) ; avec un délai,
son temps restant plus le délai de ce coup et pas d'incrément, ce qu'il peut dépenser avant que sa pendule tombe ; avec
un temps fixe, `movetime`. Un moteur à temps fixe par coup ne perd jamais au temps : en retard, il reçoit l'ordre de
s'arrêter, et son coup est pris.

*Il réfléchit sur votre temps (ponder)*, sur la carte **Vous** pour *Un moteur*, le fait chercher sur la réponse qu'il
attend pendant que vous réfléchissez : plus fort à la même cadence, ses threads occupés pendant ce temps. Son bandeau
dit *réfléchit sur votre temps*, la carte de la partie *À vous de jouer · Gaia 4.5.1 réfléchit sur votre temps* ; ce
qu'il attend et ce qu'il trouve ne sont jamais montrés. Un moteur sans réglage `Ponder` ne réfléchit pas sur votre
temps, ni celui qui ne dit pas quelle réponse il attend (certains ne le font pas à force limitée). Maia-3 ne cherche
pas : la cadence ne le rend ni plus fort ni plus faible. Les chances pratiques et les tactiques laissées prennent leur
temps sur celui du moteur, et aucune ne réfléchit sur votre temps.

La partie écrit sa cadence comme le fait le standard PGN : `TimeControl` `180+2`, `40/5400:1800+30` (des périodes, en
secondes), `1/10` (un temps fixe par coup), `-` pour un camp sans pendule, `WhiteTimeControl` et `BlackTimeControl`
quand les camps diffèrent ; `TimeDelay` `5` pour un délai (`0:30` quand les délais des périodes diffèrent). Avec des
périodes ou un délai, chaque coup porte sa pendule (`[%clk]`), pour que la partie terminée montre encore les pendules.
Votre propre tournoi prend les mêmes pastilles pour vos parties (voir [Votre propre tournoi](#votre-propre-tournoi)).

### Un adversaire qui joue comme un humain
<!-- en: a-human-like-opponent 4a00eaba -->

*Comme un humain*, parmi les façons de jouer de la carte de l'adversaire de la page Jouer, met Maia-3 à la place du
moteur : un réseau auquel ses auteurs (CSSLab, Université de Toronto) ont appris les coups des joueurs de Lichess, à
tous les classements de 600 à 2600. Il joue comme les joueurs du classement choisi, erreurs comprises : il tire son coup
au sort selon la fréquence de leurs coups, pas toujours le plus fréquent, si bien que la même position n'amène pas
toujours le même coup. Il ne cherche pas : ni moteur ni carte graphique nécessaires, un coup en 13 ms environ sur un
thread avec le modèle 5M, lu et calculé par RookStudio lui-même. Il lit les huit dernières positions de la partie, pas
seulement la position actuelle, comme le font les joueurs. Mesuré sur des parties Lichess, il prédit le coup choisi par
le joueur de deux à quatre points et demi de pourcentage plus souvent que Maia 1, que RookStudio utilisait auparavant.

- **Son classement** : un curseur de *600* à *2600*, de 50 en 50, à la place de la force du moteur ; ← et → le déplacent
  aussi de 50, le nombre affiché en grand à côté de *Son classement*. Ce sont des classements blitz Lichess : ceux des
  joueurs dont il a appris les parties. *À votre niveau*, la pastille sous le curseur, le règle sur votre classement
  contre les moteurs arrondi à 50 près (sinon votre classement rapide Lichess, sinon 1500) et le suit après chaque
  partie comptée ; déplacer le curseur la quitte (voir [Votre classement contre les
  moteurs](#votre-classement-contre-les-moteurs)). Comme il ne cherche pas, la cadence ne le rend ni plus fort ni plus
  faible. Une partie contre Maia-3 compte pour votre classement contre les moteurs à sa force mesurée contre les
  moteurs, pas au classement qu'on lui donne : réglé à 1900, le 5M compte pour 1440 (voir [Votre classement contre les
  moteurs](#votre-classement-contre-les-moteurs)).
- **Le classement de son adversaire** : Maia-3 prend aussi le classement du joueur qu'il affronte, et joue autrement
  contre un plus fort. On lui donne le vôtre : votre classement contre les moteurs, sinon votre classement rapide
  Lichess, sinon le même que le sien ; la carte dit lequel.
- **Son temps de réflexion** : un joueur prend son temps quand le coup est difficile à trouver, et joue aussitôt un coup
  qui va de soi. Maia-3 aussi : sa part de sa pendule (le temps restant divisé par les coups à jouer dans sa période, 30
  quand ils ne sont pas comptés, plus 0,8 fois son incrément), multipliée par la difficulté du coup (de 0,1 quand il est
  sûr de son coup, une recapture, à 1,7 quand plusieurs coups sont aussi probables), par 0,4 pendant les six premiers
  coups, et variée de 0,5 à 1,5 d'un coup à l'autre ; jamais plus du quart de sa pendule, pour qu'il ne perde jamais au
  temps. À temps fixe par coup, 0,6 de ce temps ; sans pendule, 3 s environ. La carte donne ce que cela fait à la
  cadence choisie (*À 15 + 10 : environ 3,8 s pour un coup dont il est sûr, jusqu'à 1 min 04 s quand il hésite*). Sa
  pendule tourne pendant ce temps, et *Jouer maintenant* (Alt+M) le fait jouer aussitôt. Dans votre propre tournoi, ses
  parties que vous ne jouez pas se jouent aussitôt, sans temps de réflexion.
- **Ses modèles** : aucun n'est livré avec le programme. Tant que votre profil n'en a aucun, la page Jouer propose le 5M
  à la place, *Maia-3 ne demande qu'un seul téléchargement* : 21 Mo, *Télécharger · Entrée*, puis Entrée de nouveau
  lance la partie ; *Jouer* l'attend et dit pourquoi. Il vient de la page de ses auteurs sur Hugging Face
  (huggingface.co/UofTCSSLab), à la révision que nomme RookStudio, vérifié par son SHA-256 et gardé dans le dossier
  `networks/maia3` du profil ; rien d'autre n'est envoyé. Sa licence est l'AGPL-3.0, c'est pourquoi il est téléchargé
  plutôt que livré : RookStudio le calcule avec son propre code. Le 23M (92 Mo, qui prédit le coup des joueurs de 0,5 à
  2 points de pourcentage plus souvent que le 5M, environ 50 ms par coup) est proposé sur sa carte dans les moteurs
  populaires (voir [Moteurs populaires](#moteurs-populaires)) ; c'est le plus grand modèle de votre profil qui joue.
- **Les réseaux de Maia 1** : les neuf réseaux de 1100 à 1900 qu'une version précédente a téléchargés ne servent plus.
  Sa carte dans les moteurs populaires le dit ; *Les retirer…* montre leurs fichiers et leur taille, et *Les mettre à la
  corbeille* les y envoie, d'où ils peuvent être restaurés. Vos parties contre *Maia 1500* restent telles quelles,
  celles comptées dans votre classement aussi, à leur réglage. Une partie gardée contre Maia 1 continue avec Maia-3 au
  même classement, de même qu'un tournoi commencé avec Maia 1, dont la carte le dit une fois ; une partie qui comptait
  quand elle a commencé compte toujours, à la force mesurée de Maia-3.
- **Dans la partie** : ses ouvertures telles que choisies (*Les siennes* : les coups des joueurs de son classement dès
  le premier coup). Quand on lui propose la nulle, il l'accepte s'il attend moins d'environ un tiers du point, ou pas
  mieux que l'égalité une fois 20 coups joués. Il ne réfléchit jamais sur votre temps. La carte de la partie dit *Contre
  Maia-3 1500 · comme un joueur à 1500* ; la balise `Strength` de la partie dit aussi le modèle, `Maia-3 5M 1500` ;
  celles des parties de Maia 1 disaient `Maia 1500`.
- **Ailleurs** : dans les finales de l'entraînement, le défenseur d'une finale gagnée peut être *comme un humain, Maia-3
  à 1500* (voir [Les finales contre les tables](#les-finales-contre-les-tables)) ; les coups pratiques de l'Échiquier
  gagnent une colonne *Joué à 1500*, la part des joueurs du classement de la page Jouer qui joueraient chaque candidat
  (*46 %* : 46 % des joueurs à 1500 le joueraient), une fois Maia-3 dans votre profil (voir [Coups
  pratiques](#coups-pratiques)). Les chances pratiques pèsent vos réponses avec lui (voir [Les chances
  pratiques](#les-chances-pratiques)), et votre propre tournoi accepte Maia-3 à n'importe quel classement parmi ses
  joueurs (voir [Votre propre tournoi](#votre-propre-tournoi)). *Joue comme*, pour un joueur, lit ses coups avec le 5M
  (voir [Joue comme](#joue-comme)). Le Chess960 et les variantes le désactivent : il a appris de parties standard.

Ctrl+K *Jouer contre un adversaire qui joue comme un humain* ouvre la page Jouer avec lui. Ce qui quitte la machine :
le fichier téléchargé, à votre clic ; rien pendant une partie.

### Les chances pratiques
<!-- en: practical-chances eb04c9e6 -->

*Pour les chances pratiques*, parmi les façons de jouer de la carte de l'adversaire, fait jouer le moteur à pleine
force, mais choisir parmi ses coups qui se valent celui qui vous est le plus difficile à affronter : dans une finale
égale, des dizaines de coups gardent 0,00, et il joue celui qui vous laisse le plus de réponses qui perdent.

- **Ses coups** : ceux à 0,10 pion au plus de son meilleur, ou, avec 5 pièces ou moins et des tables sur votre disque,
  ceux qui gardent le résultat des tables. Pour chacun, vos réponses sont cherchées : une réponse à un pion ou plus de
  votre meilleure réponse, ou qui change le résultat des tables, perd.
- **Vos réponses pesées** : avec Maia-3 dans votre profil (voir [Un adversaire qui joue comme un
  humain](#un-adversaire-qui-joue-comme-un-humain)), chaque réponse compte selon la part des joueurs de votre classement
  (celui de la page Jouer, *À votre niveau* ou choisi) qui la joueraient ; sans lui, chacune compte pour une, et une
  menace directe pèse trop (un pion qui attaque un cavalier : toute réponse sauf le coup du cavalier perd). La carte de
  la force propose alors Maia-3 à la place, *Télécharger · Entrée* ; rien n'est téléchargé pour lui sinon.
- **Tant qu'il n'est pas moins bien** (−0,30 ou mieux) : pas de répétition d'une position de la partie, pas de nulle
  morte (par les règles, ou par les tables après une prise), pas de matériel rendu, tant qu'un autre de ses coups
  l'évite. Moins bien, il joue son meilleur coup ; gagnant (un mat, ou un gain par les tables), il joue aussi son
  meilleur coup, pour qu'un gain soit concrétisé, pas étiré.
- **Son temps** : ce qu'il prendrait de toute façon pour le coup, un tiers pour trouver ses coups aussi bons que son
  meilleur (10 lignes au plus), le reste pour peser vos réponses à 8 d'entre eux au plus ; avec les tables, un instant.
  Il ne réfléchit pas sur votre temps ; *Jouer maintenant* joue le meilleur choix pesé jusque-là.

Il demande un moteur avec un réglage `MultiPV` : sans lui, la carte le dit, et le moteur joue son meilleur coup. Sa
force est sa pleine force : pas de curseur, pas de niveau à choisir à la fin, et la partie ne compte pas pour votre
classement ; sa balise `Strength` est `full, practical chances`. *Jouer cette position contre le moteur* garde cette
façon de jouer. Dans les finales de l'entraînement, les chances pratiques peuvent être l'adversaire, avec des tables sur
votre disque : le défenseur d'une finale gagnée (parmi les coups qui gardent le résultat des tables, celui qui vous
laisse le plus de façons de laisser échapper le gain) ou l'attaquant d'une finale nulle (le coup qui vous laisse le
plus de réponses qui perdent), voir [Les finales contre les tables](#les-finales-contre-les-tables). Ctrl+K *Jouer
contre un moteur qui joue pour les chances pratiques*.

### Des tactiques à trouver
<!-- en: tactics-left-to-find 207aed52 -->

*En vous laissant des tactiques*, parmi les façons de jouer de la carte de l'adversaire, fait jouer le moteur à sa force
(le curseur s'applique) et, de temps en temps, un coup qui paraît sain mais vous laisse une tactique : un seul de vos
coups gagne. Rien ne dit quand pendant la partie ; la carte de la partie dit seulement qu'il le fait (*en vous laissant
des tactiques : moyenne, une par partie au plus*).

- **La tactique** : *facile*, le coup gagnant prend une pièce laissée sans défense, ou mate ; *moyenne*, un échec ou une
  prise qui commence une combinaison ; *difficile*, un coup tranquille. Seul le genre choisi est laissé.
- **Combien** : *une par partie au plus*, ou *dès qu'il le peut (une tous les 8 coups au plus)*.
- **Quand** : seulement dans une partie disputée (son évaluation à 2 pions près), du coup 10 au coup 40. Un de ses coups
  convient quand il paraît sain au premier regard (à un pion près du meilleur, à un coup de profondeur) et qu'après lui
  votre meilleur coup gagne 2 pions ou plus alors que le suivant gagne 0,5 au plus. Pas une reprise sur la case qui
  vient d'être prise, ni la sortie d'un échec avec trois coups ou moins : tout le monde les trouve.
- **Son temps** : le moteur d'analyse vérifie ses coups, sur un thread (sans lui, le programme de l'adversaire lui-même
  à pleine force), sur le temps du moteur : la moitié du temps que prendrait le coup au plus, décomptée de sa pendule.
  Il ne réfléchit pas sur votre temps. Un moteur pour les vérifications sans réglage `MultiPV` ne peut pas les peser :
  la partie continue sans tactiques, et la carte dit pourquoi.

Mesuré sur 30 parties Lichess : 0,7 occasion par camp et par partie, surtout difficiles ou moyennes ; une facile est
rare. À une cadence rapide, les vérifications ont moins de temps, et il en vient moins.

À la fin, sous le résultat : *Il vous a laissé 2 tactiques : 1 trouvée, 1 manquée*, une ligne pour chacune (*Coup*, *Il
a joué*, *Le coup gagnant* et ce qu'il gagne, *Vous* : *trouvé*, ou votre coup et son évaluation, *manqué*) ; un clic,
ou ↓ puis Entrée, ouvre sa position sur l'Échiquier, le coup gagnant en variante avec sa ligne. Aucune du genre choisi
n'est venue : *Aucune occasion de ce genre ne s'est présentée dans cette partie.* Chacune de celles manquées devient une
carte de la révision du jour, comme vos erreurs : sa position, où un seul coup gagne (voir [La révision du
jour](#la-révision-du-jour)). La partie enregistrée a un commentaire après chacune (*Tactique laissée exprès : 30.Txg6
gagnait une pièce (+3,10).*), les lignes gagnantes de celles manquées en variantes, et les balises `Chances` et
`ChancesFound`, leurs nombres.

La partie n'est pas comptée pour votre classement (il se trompe exprès) ; ses résultats sont comptés à part sous la fin
(*1 partie où il vous laissait des tactiques, comptée à part : 1 trouvée sur 2*). Aucune tactique n'est laissée dans
une position jouée avec un objectif, ni dans une variante. Ctrl+K *Jouer contre un moteur qui vous laisse des
tactiques*.

### Les remarques de l'adversaire
<!-- en: the-opponents-remarks c6f1a7e6 -->

*Ses remarques pendant la partie*, sur la carte du handicap de la page Jouer (désactivé au départ), fait parler
l'adversaire pendant la partie : de courtes phrases à lui, sous son nom au-dessus de l'échiquier.

- **L'ouverture**, une fois, dans les quinze premiers coups, quand le catalogue la nomme, et depuis le départ habituel
  seulement : *Modern Defense : un choix combatif. J'aime ça.*
- **Un bon coup de votre part salué** : le seul qui tient (le suivant à un pion ou plus, dans une partie pas encore
  décidée), un sacrifice qui fonctionne (1,5 pion donné ou plus, l'évaluation à 0,3 près du meilleur), ou une tactique
  qu'il vous a laissée, trouvée (voir [Des tactiques à trouver](#des-tactiques-à-trouver)) : *Bien vu, Cc7+ : une
  fourchette.* Jamais une reprise, ni la sortie d'un échec avec trois coups ou moins.
- **Son humeur**, après son coup, quand sa propre évaluation franchit un pion ou trois, dans un sens ou dans l'autre,
  parfois avec un fait de la position : *Mon pion passé en d3 pourrait aller loin. Les choses tournent en ma faveur.*
- **Un avertissement**, après son coup, quand les indices sont autorisés dans la partie : une pièce à vous qu'il
  pourrait gagner, ou un mat qu'il menace ; la pièce nommée, jamais le coup : *Attention, rien ne défend votre cavalier
  en c3.*

Une tous les trois de vos coups au plus, aucune tant que votre pendule a moins de 30 secondes ; après un coup qui vous
laisse une tactique, rien tant que vous n'avez pas répondu. Une remarque reste sous son nom pendant deux de vos coups,
ou jusqu'à la suivante ; la carte de la partie garde les trois dernières, chacune avec son coup et son genre (*12. son
humeur*). Rien d'elles n'est écrit dans la partie enregistrée, dit à voix haute ou sonorisé. Ctrl+K *Désactiver ses
remarques* (ou *Activer*) agit pendant une partie à partir de son prochain coup, et règle aussi la case de la page
Jouer.

Elles sont une aide : *Compter cette partie* coché les verrouille, et une partie qui pourrait compter ne compte pas
avec elles (*Pas comptée : ses remarques pendant la partie sont une aide.* ; la carte de la partie : *pas comptée : ses
remarques sont une aide*). Jamais pendant qu'une de vos parties se joue sur Lichess, ni dans une variante (leurs phrases
sont faites des faits des échecs). Pas de modèle de langage : les faits viennent des détecteurs du commentaire, l'humeur
de la propre recherche du moteur (de ce que Maia-3 attend de la partie), les félicitations du moteur d'analyse, qui pèse
vos coups pendant que vous réfléchissez, sur un thread, 3 secondes au plus ; sans moteur d'analyse, seule une tactique
trouvée est saluée.

### La partie contre un moteur
<!-- en: the-game-against-an-engine 5507f658 -->

*Jouer* emmène la partie sur la page Échiquier, dans une vue pour l'étude : l'échiquier tourné de votre côté, les
pendules tournant dans les bandeaux des joueurs (celui du moteur avec sa force), et au-dessus de la colonne la carte de
la partie : l'adversaire et sa force (*Contre Gaia 4.5.1 · Elo 1600*), la cadence et ses ouvertures, à qui c'est de
jouer, puis *Jouer maintenant · Alt+M* pendant que le moteur cherche, *Pause · P*, *Proposer la nulle*,
*Abandonner…*, *Reprendre · Ctrl+Z*, *Indice · Alt+H (encore 3)*, *Arrêter*. Une partie de tournoi nomme le tournoi
et sa ronde (*Tournoi de décembre · ronde 3*) ; une partie comptée le dit (*Comptée pour votre classement contre les
moteurs : ni reprise, ni indice, ni avertissement, ni remarques ; les aides reviennent avec le résultat.*).

- Jouez vos coups sur l'échiquier, ou tapez-les : la première lettre d'un coup ouvre le champ, Entrée le joue.
- **Les aides sont masquées jusqu'à la fin** : les onglets Analyse, Arbre, Références et Questions, l'analyse (Alt+A), la
  menace, l'analyse de la partie (Alt+G), les tables de finales et l'assistant. Le moteur ne montre rien de sa recherche
  non plus : ses évaluations arrivent avec la partie terminée. *Les montrer*, dans la carte ou à la place d'un onglet,
  les rend pendant la partie, qui est alors marquée *avec aides* ; une partie comptée n'a pas de *Les montrer*.
- *Reprendre* (Ctrl+Z) reprend votre dernier coup et la réponse du moteur, ou votre coup pendant que le moteur
  réfléchit, les pendules comme elles étaient avant : compté, et écrit dans la partie.
- *Indice* (Alt+H) : à votre tour, l'échelle des indices d'après une seconde de recherche du moteur d'analyse (voir [Les
  indices, échelon par échelon](#les-indices-échelon-par-échelon)) : le moment, l'idée, la pièce cerclée de bleu, puis
  le coup en flèche verte, Alt+H de nouveau pour chaque échelon. Trois positions par partie : les échelons montés dans
  une position comptent pour un indice, écrit dans la partie.
- **L'avertissement avant un coup perdant**, quand il est choisi sur la page Jouer : pendant que vous réfléchissez, le
  moteur d'analyse pèse chaque coup légal, sur un thread, et s'arrête pendant que le moteur joue. Un coup que vous jouez
  va au moteur sauf s'il perd 2 pions ou plus par rapport au meilleur, ou s'il change un gain en nulle ou en perte, ou
  une nulle en perte (un gain au-dessus de 90 % des chances, une nulle entre 30 et 70 %, une perte sous 10 %, pour qu'un
  petit changement ne franchisse pas une limite) ; un coup qui garde un gain n'est jamais retenu. Un coup retenu reste
  en flèche orange, et un bandeau au-dessus de l'échiquier dit ce qu'il perd et la réponse du moteur (*12.Bg5 perd une
  pièce : 12…hxg5.*) : *Réfléchir encore · Échap* le reprend, l'avertissement compté ; *Le jouer quand même · Entrée* le
  joue, et la partie dit *Joué malgré l'avertissement.* après lui. Un coup joué avant que la recherche soit assez
  profonde l'attend 1,5 seconde au plus (*Votre coup est pesé avant que le moteur le voie…*), votre pendule tournant. La
  carte compte les avertissements jusqu'ici.
- *Jouer maintenant* (Alt+M, ou Ctrl+K *Faire jouer le moteur maintenant*), pendant que le moteur cherche : il arrête sa
  recherche et joue aussitôt le meilleur coup trouvé ; le temps qu'il a pris reste pris.
- *Pause* (P, ou Ctrl+K *Mettre la partie en pause*) : les deux pendules s'arrêtent, et un bandeau au-dessus de
  l'échiquier dit depuis quand (*En pause · les deux pendules arrêtées depuis 4 s · P ou Reprendre continue*). La
  recherche du moteur s'arrête, et reprend sur la même position quand vous reprenez, sa pendule telle qu'elle était : le
  temps qu'il avait utilisé, comme le vôtre, reste utilisé. Rien ne se joue pendant ce temps, ni reprise, ni indice, ni
  proposition de nulle. P de nouveau, *Reprendre · P* ou Ctrl+K *Reprendre la partie* continue. Une partie comptée
  masque l'échiquier pendant la pause, comme une partie ajournée sous pli scellé (*Masqué pendant la pause*). La partie
  écrit combien de pauses elle a eues (`Pauses`).
- *Proposer la nulle* : le moteur répond avec son prochain coup. Il accepte la nulle quand il se fait mater ou est
  nettement moins bien, ou quand il n'est pas mieux une fois 20 coups joués ; un coup de ses ouvertures la refuse.
  Maia-3 a sa propre règle (voir [Un adversaire qui joue comme un humain](#un-adversaire-qui-joue-comme-un-humain)).
- *Abandonner…* demande Entrée, ou un second clic, dans les quelques secondes ; *Arrêter* termine la partie sans
  résultat, enregistrée telle quelle.
- Là où les ouvertures du moteur se sont terminées, la notation le dit (*fin de votre répertoire · puis le moteur*).
- Avec des périodes ou un délai, la ligne sous l'échiquier dit où en est votre pendule (voir [Les
  cadences](#les-cadences)) ; les remarques de l'adversaire s'affichent sous son nom (voir [Les remarques de
  l'adversaire](#les-remarques-de-ladversaire)).

Fermer RookStudio pendant la partie la garde : au prochain lancement, elle revient sur la page Échiquier, ses pendules
attendant que vous la repreniez (*Reprendre*, Entrée) ou que vous l'arrêtiez (*L'arrêter*) ; une partie en pause
revient alors en pause, P ou Entrée continuant. Une autre partie ouverte sur l'échiquier entre-temps laisse la vôtre
continuer, votre pendule tournant quand c'est à vous de jouer : *Revenir à la partie* la ramène.

### Après la partie
<!-- en: after-the-game a9e13ea6 -->

À la fin, les aides reviennent, et la carte dit comment la partie s'est terminée (*Nulle : triple répétition au coup
34*, le coup compté depuis le numéro propre du départ), contre quoi et comment : la force, votre couleur, la cadence,
les reprises, les indices, les avertissements, avec ou sans aides ; le nouveau classement d'une partie comptée sous le
résultat (*1529 (−16)*, voir [Votre classement contre les moteurs](#votre-classement-contre-les-moteurs)). La partie
est enregistrée dans la base **Mes parties contre les moteurs**, créée à la première partie, avec ses réglages dans ses
balises : `Strength` (`UCI_Elo 1800`, `nodes 1000`, `full`, `Maia-3 5M 1500`, `full, practical chances`), `Openings`
(`repertoire Najdorf`, `database Mine`, `databases`, `player Somebody`, `book Human`, `engine`), `Handicap`
(`knight b8`, avec la position de départ), `Takebacks`, `Hints`, `Warnings` (quand l'avertissement était activé),
`Aids`, `Pauses` ; `WhiteElo` et `BlackElo` pour une partie comptée, `Variant` pour celle d'une variante. Ctrl+S l'y
remet après une modification.

- *Faire son bilan* (Entrée) : l'analyse de la partie, comme le fait Alt+G (voir [Le bilan d'une
  partie](#le-bilan-dune-partie)) ; une fois le bilan fait, vos erreurs y deviennent des exercices (voir [Vos erreurs en
  exercices](#vos-erreurs-en-exercices)) quand vos noms disent que la partie est la vôtre (voir [Vos noms](#vos-noms)).
  Une partie d'une variante n'en a pas : le bilan ne connaît que les échecs.
- *Revanche, couleurs inversées* : le même choix, l'autre couleur.
- *Changer les réglages* : la page Jouer.
- *Fermer* : la partie reste sur l'échiquier comme n'importe quelle partie.

Une partie de tournoi a, à la place de la revanche, où vous en êtes dans le tournoi et *Partie suivante · Entrée* (voir
[Votre propre tournoi](#votre-propre-tournoi)). Contre un moteur qui vous laisse des tactiques, les tactiques qu'il a
laissées viennent sous la carte (voir [Des tactiques à trouver](#des-tactiques-à-trouver)).

En dessous, **vos parties contre ce moteur à ce niveau** : gagnées, nulles et perdues, celles avec aides à part et non
comptées, celles où un coup a été retenu par l'avertissement, les positions jouées avec un objectif et les parties où il
vous laissait des tactiques comptées à part, les parties d'une variante à part de celles des échecs, et où vous avez
perdu la dernière (*une finale de tours*), avec si elle est parmi vos exercices. Le niveau suivant se choisit là ou sur
la page Jouer : rien ne monte de lui-même. Après une partie comptée, votre classement contre les moteurs à sa place,
avec *À votre niveau* pour la partie suivante ; pour les chances pratiques, pas de niveau à choisir. Chaque partie est
aussi une ligne du `play/games.jsonl` du profil.

### Votre classement contre les moteurs
<!-- en: your-rating-against-engines 53ff01fd -->

Vos parties contre les moteurs peuvent vous donner un classement à vous, à part de ceux de Lichess et des problèmes, sur
cet ordinateur seulement. Au-dessus de *Jouer*, la carte **Votre classement contre les moteurs** le montre (*1540*, puis
*± 72 · 30 parties · −38 en 30 jours* et sa courbe), ou *aucun pour l'instant : depuis 1500* (*depuis votre classement
rapide Lichess (1620)* avec un compte associé), avec *L'historique ›*.

**Compter cette partie**, la case en dessous, cochée au départ, est proposée quand la partie peut compter, avec ce
pour quoi compte l'adversaire (*Gaia 4.5.1 compte pour 1500, l'Elo sur lequel il est réglé (UCI_Elo).*) ; quand la
partie ne le peut pas, la case est grisée et dit pourquoi (*Pas comptée : une partie avec handicap.*). Une partie
compte quand :

- son adversaire a une force déclarée : un moteur réglé par son Elo (`UCI_Elo`), ou Maia-3 à un classement, qui compte
  pour sa force mesurée contre les moteurs (ci-dessous) ;
- elle est jouée depuis la position initiale, telle quelle : pas d'objectif, pas de handicap (ses ouvertures d'un livre
  ou d'une base conviennent) ;
- les deux camps ont la même cadence, 3 minutes par joueur au moins, mesurée comme le temps pour 40 coups : la base plus
  40 fois l'incrément (les périodes telles qu'elles viennent dans ces 40 coups, un délai comme un incrément, un temps
  fixe par coup 40 fois) : 3 + 0 compte, 2 + 1 non ;
- elle se termine par un résultat : mat ou nulle réglementaire, votre abandon, une nulle convenue, une perte au temps
  d'un côté ou de l'autre.

Pas comptées : un moteur à pleine force ou à nœuds par coup (sa force n'est pas connue sur votre échelle), un modèle de
Maia-3 que RookStudio ne nomme pas (un fichier autre que son 5M et son 23M : pas mesuré), les chances pratiques, les
tactiques laissées, un objectif, un handicap, des cadences inégales, un camp sans pendule, le Chess960, un autre départ
(la position de l'Échiquier, une partie de pions), une variante, une partie arrêtée, un moteur qui s'arrête ou joue un
coup illégal, une partie où vous n'avez pas joué ; ni jamais une partie sur Lichess.

**Maia-3 compte pour sa force mesurée contre les moteurs**, pas pour son classement, qui est un classement Lichess
(*Maia-3 à 1900 joue comme les joueurs classés 1900 ; votre partie compte pour 1440 contre les moteurs (sa force
mesurée contre un moteur réglé par son Elo).*). Chaque réglage de chaque modèle a joué 100 parties contre Gaia 4.5.1
réglé par son Elo, en 15 + 10 ; la table compte linéairement entre les réglages mesurés, arrondi à 10, et de nouveau
entre deux de ses colonnes pour un réglage par pas de 50 :

| Maia-3 réglé à | 600 | 1100 | 1500 | 1900 | 2200 | 2600 |
|---|---|---|---|---|---|---|
| Le 5M compte pour | 600 | 1230 | 1330 | 1440 | 1530 | 1570 |
| Le 23M compte pour | 600 | 1260 | 1360 | 1510 | 1610 | 1610 |

Chaque valeur est connue à 40 à 50 points près, 100 sous 1100. Au-dessus de 2200, un réglage plus haut ajoute peu :
Maia-3 ne cherche pas, et plafonne vers 1600 contre les moteurs. Stockfish réglé par son Elo le classe de 80 à 180
points plus bas : ce sont des forces sur l'échelle de Gaia, comme les Elo des moteurs sont sur celle de leurs auteurs.
Le modèle compté est celui qui joue (le 5M tant qu'aucun n'est téléchargé). La valeur comptée est gardée avec la partie
quand elle se termine, pour qu'une table ultérieure ne réécrive pas votre classement. Les parties jouées contre Maia-3
quand une version précédente ne le comptait pas restent non comptées, y compris une partie gardée de cette époque ; vos
parties comptées contre Maia 1 par une version précédente restent dans votre classement à leur réglage, et une partie
gardée contre Maia 1, comptée quand elle a commencé, est poursuivie par Maia-3, comptée selon la table du modèle qui
joue sa fin.

**Coché, les aides sont verrouillées** pour la partie : ni reprise, ni indice, ni avertissement avant un coup perdant,
ni remarques, ni *Les montrer*. La carte du handicap les grise (elles reviennent quand la case est décochée) ; Ctrl+Z,
Alt+H et Ctrl+K le disent (*verrouillé : une partie comptée*). L'analyse, l'arbre, les tables et l'assistant reviennent
avec le résultat, comme dans toute partie, et la pause masque l'échiquier (voir [La partie contre un
moteur](#la-partie-contre-un-moteur)). Fermer RookStudio garde la partie pour le prochain lancement, toujours comptée ;
*Arrêter* la termine sans résultat, pas comptée.

**L'échelle** est Glicko-2, comme votre classement aux problèmes : elle part de votre classement rapide Lichess quand un
compte est associé, sinon de 1500, ± 350, et le *±* dit sa certitude, large pendant les premières parties. Chaque partie
compte contre ce pour quoi compte l'adversaire, ± 50. Un moteur réglé à 1500 n'est pas un joueur à 1500 (son échelle
est celle de ses auteurs, mesurée contre d'autres moteurs) : ce classement se lit donc *contre les moteurs*, à part de
vos autres classements. Il est recalculé à partir des parties du
`play/games.jsonl` du profil ; rien n'est envoyé, et aucun compte n'est nécessaire. Une partie comptée est enregistrée
avec `WhiteElo` et `BlackElo` : votre classement avant elle, et ce pour quoi l'adversaire a compté.

**À votre niveau**, une pastille de la carte de la force (*À votre niveau · 1540*), règle l'`UCI_Elo` du moteur sur
votre classement, dans la plage que joue le moteur (la carte le dit quand votre classement est au-delà), et suit votre
classement après chaque partie comptée ; le curseur, *Pleine force* ou un niveau choisi à la fin la quitte. Comme un
humain, c'est Maia-3 à votre classement, arrondi à 50 près. Sans classement encore, elle prend votre classement rapide
Lichess, sinon 1500.

**L'historique**, depuis *L'historique ›*, la tuile de la page Accueil, la fin d'une partie comptée ou Ctrl+K *Votre
classement contre les moteurs*, prend la place de la page : le classement, son ±, les parties comptées, gagnées, nulles
et perdues, l'évolution sur 30 jours ; un graphique sur *30 jours* ou *depuis le début*, une marque pour chaque partie
(gagnée en bleu, nulle en gris, perdue en orange), ses détails au curseur ; un clic sur une marque, ou les flèches puis
Entrée, ouvre sa partie sur l'Échiquier ; les dernières parties comptées (*Gaia 4.5.1 à 1550*, *Maia-3 1900, compté pour
1440*), un clic sur une ligne ouvrant sa partie ; *Ce qui compte*, *L'échelle* et *À votre niveau* (*Le choisir ·
1540*). Échap, ou *‹ La page Jouer*, revient en arrière.

À la fin d'une partie comptée, *1529 (−16)* sous le résultat, avec le ± et ce pour quoi l'adversaire a compté ; sous les
parties du niveau, le classement après elle et *À votre niveau · 1529* pour la partie suivante. À partir de 5 parties
comptées, la page Accueil a une tuile **Contre les moteurs**, à côté des classements Lichess (sinon seule) : le
classement, les parties, la courbe des vingt dernières et l'évolution sur 30 jours, un clic ouvrant l'historique. Ctrl+K
*Jouer une partie comptée à votre niveau* règle un moteur par son Elo à votre niveau (à la place des chances pratiques
ou des tactiques laissées, qui ne comptent pas, et de Maia-3, qui compte mais plafonne vers 1600 contre les moteurs) et
lance la partie, sauf si autre chose dans le choix
l'empêche de compter : la page Jouer dit alors quoi.

### Jouer une position
<!-- en: playing-a-position 635fbacb -->

Une position de vos parties, d'une étude ou d'un livre peut se jouer jusqu'au bout contre le moteur avec un objectif,
chacun de vos coups noté aussitôt par rapport au meilleur du moteur. Ctrl+K *Jouer cette position contre le moteur* sur
la page Échiquier, ou la carte *Jouer une position* de la section Aujourd'hui, ouvre la page Jouer avec la position de la
page Échiquier, vous jouant le camp au trait. Sa carte **L'objectif** en propose un une fois que le moteur d'analyse a
regardé le départ pendant une seconde, sur un thread : à partir de +3 pour vous, *Gagner* ; à partir de +1, *Garder
l'avantage* ; sinon *Tenir la nulle*. Un clic le change, ou sa durée (*Sur*), et *Aucun : une partie* joue une partie
ordinaire ; *Jouer* (Entrée) commence. Un objectif demande un moteur pour l'analyse, et le Chess960 et les variantes
n'en ont aucun : depuis une partie d'une variante, la page Jouer s'ouvre avec sa variante et la position, sans
objectif (voir [Les variantes des échecs](#les-variantes-des-échecs)).

- **Gagner** : jusqu'au mat, ou un gain que confirment les tables sur votre disque ; joué jusqu'à la fin. Manqué par une
  nulle ou une perte, ou quand l'évaluation reste sous +1 pendant 3 de vos coups d'affilée.
- **Garder l'avantage**, sur 4, 8, 12 (proposé) ou 20 de vos coups, ou jusqu'à la fin : atteint une fois qu'ils sont
  joués avec l'évaluation encore à +1 ou plus après le dernier, ou par un gain avant ; manqué sous +1 pendant 3 coups
  d'affilée, sous +1 à la fin, ou par une nulle ou une perte.
- **Tenir la nulle**, sur les mêmes durées : atteint par une nulle, réglementaire ou convenue, par un gain, ou une fois
  les coups joués avec l'évaluation encore à −1 ou plus après le dernier ; manqué par une perte, sous −1 pendant 3 coups
  d'affilée, ou sous −1 à la fin.

L'évaluation est celle du moteur d'analyse après chacun de vos coups. Jusqu'à la fin, *Garder l'avantage* est atteint
par un gain et *Tenir la nulle* par une nulle ou un gain.

Elle se joue comme toute partie contre un moteur (voir [La partie contre un moteur](#la-partie-contre-un-moteur)),
toujours avec ses trois indices, l'adversaire dans la façon de jouer choisie (*Comme un humain*, *Pour les chances
pratiques*), sauf les tactiques laissées, qu'un objectif désactive. Pendant que vous réfléchissez, le moteur d'analyse
pèse chaque coup, sur un thread, jamais pendant que le moteur joue ; un coup joué avant qu'il ait pu le juger l'attend
1,5 seconde au plus. La colonne montre l'objectif, où il en est (*4 coups sur 12*), l'évaluation au départ, un
avertissement tant que vous êtes sous la limite (*sous +1 pendant 2 coups sur 3*), et une ligne pour chacun de vos
coups : sa note, *le meilleur*, *excellent*, *bon*, *imprécision*, *erreur* ou *gaffe*, et les pions qu'il a perdus,
avec *Le meilleur : 11.O-O-O (+2,80)* à partir d'une imprécision ; puis ce qu'il a changé, et ce qu'a changé la réponse
du moteur, seulement quand un fait change : une menace de mat, le matériel, une fourchette, une menace de gagner une
pièce, un clouage créé ou levé, le roque et l'abri du roi, les pions passés, isolés, doublés et arriérés, une avance de
développement, une tour sur une colonne ouverte ou la septième rangée, un cavalier sur un avant-poste (*Cloue le
cavalier en f6 sur la dame en e7.*). La note est le jugement du bilan (voir [Le bilan d'une
partie](#le-bilan-dune-partie)) : les chances qu'un coup coûte par rapport au meilleur, 5 points une imprécision, 10 une
erreur, 15 une gaffe, ou ce qu'il coûte à la position ; le coup du moteur lui-même est le meilleur, un coup qui perd
moins de 2 points excellent, les autres bons. Ce qui a changé vient des faits du commentaire, sans modèle de langage. Un
coup joué avant que le moteur ait pu le peser est *non noté*. Ctrl+Z reprend un coup, compté, sa note disparue ; Échap
(*Abandonner l'objectif · Échap*, à la place d'*Arrêter*) termine la partie là, enregistrée telle quelle, ses coups
notés. Une fois l'objectif décidé, la partie s'arrête.

À la fin : l'objectif atteint ou non, et pourquoi (*sous +1 pendant 3 de vos coups d'affilée (coups 9 à 11 de
l'objectif)*) ; l'évaluation au départ et après votre dernier coup ; votre précision, telle que la mesure le bilan d'une
partie ; le compte de chaque note, les indices et les reprises ; *Ce qui a changé, en bref* ; et *À revoir*, vos erreurs
et vos gaffes. *Rejouer d'ici* (Entrée) joue le même départ avec le même objectif et la même durée contre le même
moteur, *Ouvrir la partie sur l'Échiquier* ferme la fin, *Faire son bilan* analyse la partie. La partie est gardée
avec vos autres parties contre des moteurs, avec les balises `Goal` (`keep the advantage, 12 moves`, `win, to the end`)
et `GoalResult` (`reached`, `not reached`), et comptée à part dans les résultats du niveau (*2 positions jouées avec un
objectif, comptées à part : objectif atteint 1 fois.*) ; fermer RookStudio pendant qu'elle se joue garde son objectif
et ses notes pour le prochain lancement.

La position avant chaque erreur ou gaffe devient une carte de la révision du jour (voir [La révision du
jour](#la-révision-du-jour)), une par position, gardée dans `play/positions.json` du profil : elle revient à son jour,
jouée de là contre le moteur avec le même objectif sur 4 coups (un *Gagner* est atteint quand l'évaluation est encore à
+3 ou plus après eux), notée *correct* quand l'objectif est atteint sans erreur ni indice, *difficile* avec l'un
d'eux, *à revoir* quand il n'est pas atteint.

### Les variantes des échecs
<!-- en: chess-variants c2b3103a -->

La ligne *Les règles* de la page Jouer, sur la carte **Vous**, joue aux échecs, au Chess960 ou à l'une des sept
variantes de Lichess contre un moteur ; l'Échiquier et les bases lisent, rejouent et gardent les parties de ces
variantes.

- *Échecs* ; *Chess960*, son départ *au hasard* à chaque partie ou *par son numéro*, de 0 à 959 dans la numérotation de
  Scharnagl (518 le départ habituel), nommé à côté (*Chess960 · position 518*) ;
- *Trois-échecs* : le troisième échec donné gagne ;
- *Roi de la colline* : un roi qui atteint d4, e4, d5 ou e5 gagne ;
- *Sprint des rois* : aucun échec n'est permis ; le premier roi sur la huitième rangée gagne ;
- *Horde* : les 36 pions des Blancs, sans roi, contre l'armée des Noirs ;
- *Antiéchecs* : les prises sont obligatoires ; celui à qui il ne reste rien gagne ;
- *Atomique* : une prise fait exploser les pièces autour d'elle, pas les pions ;
- *Crazyhouse* : une pièce prise va dans la réserve de celui qui l'a prise, puis est parachutée sur l'échiquier à la
  place d'un coup.

Au curseur, chaque pastille donne le nom de Lichess et la règle. Ctrl+K a *Jouer en trois-échecs contre un moteur*, et
de même pour le Chess960 et chacune des autres.

**Le moteur** : une variante se joue contre un moteur qui la connaît, celui dont le réglage `UCI_Variant` la propose
(pour le Chess960, celui qui a `UCI_Chess960`) ; les autres sont grisés sur la carte de l'adversaire, avec la raison.
Quand aucun moteur de votre bibliothèque ne joue la variante, la carte propose Fairy-Stockfish à la place
(*Fairy-Stockfish joue en trois-échecs : le télécharger (2,3 Mo, GPL-3.0) ?*) : *Le télécharger* (Entrée) le prend
dans la publication de son auteur sur GitHub, vérifie son SHA-256, l'essaie avec `uci`, puis en fait l'adversaire des
variantes ; sa force va de 500 à 2850 Elo. Son auteur le publie pour Linux et Windows ; sur macOS, il n'y en a pas à
télécharger : un que vous avez compilé, ou installé avec un gestionnaire de paquets, s'ajoute avec *Un moteur de votre
disque…*. L'adversaire choisi pour les variantes est gardé à part de celui des échecs, et une façon de jouer qu'une
variante désactive revient avec les échecs : de retour aux *Échecs*, vos choix sont tels que vous les avez laissés.

**Ce qu'une variante désactive**, grisé avec la raison : les façons de jouer sauf *Un moteur* (Maia-3 a appris de
parties d'échecs ; les chances pratiques et les tactiques laissées pèsent des positions d'échecs) ; les ouvertures (vos
bases, répertoires et livres contiennent des échecs : le moteur joue dès le premier coup) ; l'objectif et le handicap ;
les indices et l'avertissement avant un coup perdant (ils viennent des échecs du moteur d'analyse) ; les remarques
(faites des faits des échecs) ; et *Compter cette partie*, puisque votre classement contre les moteurs est un classement
d'échecs. Ce qui reste : la force, les cadences, la reprise d'un coup, la pause, *Jouer maintenant* et la réflexion sur
votre temps. Le Chess960 ne désactive que Maia-3, les ouvertures, l'objectif et le handicap ; ses parties ne comptent
jamais pour le classement non plus.

**Depuis** : le départ de la variante, ou *la position de l'Échiquier* quand l'Échiquier a une partie de cette
variante ; une partie de pions est aux règles des échecs. Ctrl+K *Jouer cette position contre le moteur* sur une partie
d'une variante ouvre la page Jouer avec sa variante et cette position, vous jouant le camp au trait.

**La partie** se joue sur l'Échiquier comme toute partie contre un moteur (voir [La partie contre un
moteur](#la-partie-contre-un-moteur)), la carte nommant la variante (*Contre Fairy-Stockfish · Elo 1600 ·
Trois-échecs*). Elle se termine selon la règle propre à la variante (*Vous avez gagné : le troisième échec au coup 8*),
et une chute du drapeau est nulle quand l'autre camp ne peut pas gagner. Ses aides reviennent à la fin, l'analyse par un
moteur qui connaît la variante ; *Faire son bilan* est grisé (*le bilan ne connaît que les échecs*), et ses erreurs ne
font pas d'exercices. Elle est enregistrée dans *Mes parties contre les moteurs* avec sa balise `Variant`, son bilan
chiffré à part de celui des échecs (*Vos parties en trois-échecs contre …*), et gardée à la fermeture de RookStudio.

**Sur l'Échiquier**, une partie dont la balise `Variant` nomme l'une des sept de Lichess (les graphies de Lichess, et
quelques autres) s'ouvre selon ses règles, depuis un fichier PGN, un collage, une base ou les parties récentes. Un FEN
collé que seule une variante écrit s'ouvre comme position de cette variante, et le dit : une réserve de crazyhouse
entre crochets (`[Pn]` après les pièces), les échecs donnés du trois-échecs à sa fin (`+1+0`).

- **Les coups** : un clic ou un glisser, comme aux échecs ; aux antiéchecs, un pion peut devenir un roi, ce que la
  promotion propose. Les réserves du crazyhouse sont des rangées au-dessus et au-dessous de l'échiquier, chaque pièce
  avec son nombre : un clic sur l'une puis sur une case la parachute, ou faites-la glisser là ; au clavier, `@d6`
  parachute un pion et `N@d4` un cavalier, dans les lettres de l'interface aussi (`C@d4` en français). Une pièce promue
  a un point : prise, elle va dans la réserve comme un pion.
- **Ce qui est dessiné** : les échecs donnés du trois-échecs dans les bandeaux des joueurs (*échecs donnés ●○○*) ; les
  quatre cases centrales du roi de la colline encadrées, et la distance de chaque roi (*roi à 2 cases du centre*) ; la
  huitième rangée du sprint des rois teintée. Sous l'échiquier, la variante, son résultat et pourquoi elle s'est
  terminée (*Trois-échecs · 1-0 · le troisième échec*), puis la règle. L'échiquier est plat : pas de 3D, pas de barre
  d'évaluation.
- **La notation** : variantes, commentaires, symboles et marques comme aux échecs ; *Copier le FEN* et *Copier le PGN*
  écrivent la position et la partie comme le fait Lichess (la balise `Variant`, la réserve entre crochets, les échecs
  donnés à la fin du FEN), et Ctrl+S enregistre la partie avec sa variante.
- **L'analyse** : l'onglet Analyse d'une partie d'une variante fonctionne dès qu'un moteur de votre bibliothèque la joue
  (A, ou *Analyser*) : ses lignes dans la notation de la variante, les scores du point de vue des Blancs, le meilleur
  coup en flèche, un parachutage dessiné en transparence sur sa case. Sinon l'onglet dit comment en obtenir un, et
  propose Fairy-Stockfish comme le fait la page Jouer.
- **Ce qui reste désactivé**, sa raison au curseur : les onglets Arbre, Références, Questions et Finales (l'arbre, les
  noms d'ouvertures, l'assistant et les tables ne connaissent que les échecs), l'éditeur de position, l'échiquier libre,
  les parties entre moteurs de l'Échiquier (*Jouer une partie…*), le bilan de la partie, la menace, les exports, les
  leçons et les vidéos, le partage, les études et le cloud de Lichess, l'entraînement, et un échiquier électronique (il
  ne montre ni réserve ni les règles).

**Dans les bases**, un import lit les parties de variantes de Lichess selon leurs règles, et elles gardent leur
variante. La colonne *Variante* de la liste (*Colonnes…*) la nomme, le Chess960 aussi, et l'onglet *En-têtes* du
panneau de recherche a un filtre *Variante* : échecs standard, Chess960 ou l'une des sept. Les recherches qui rejouent
les coups (une position, le matériel, un motif, une manœuvre, une structure), l'arbre d'ouvertures, les rapports, les
répertoires et les nouveautés sont ceux des échecs, et laissent de côté les parties de variantes ; les doublons sont
cherchés parmi les parties d'une même variante. Un RookStudio d'une version antérieure montre les parties de variantes
d'une telle base sans leurs coups, et sa *Vérifier* les signale comme lues autrement : là, n'utilisez jamais *Garder ce
qui peut être lu* sur une telle base, ni ne modifiez les en-têtes de ces parties, car cela viderait leurs coups.

### Votre propre tournoi
<!-- en: a-tournament-of-your-own 0a444703 -->

La section **Un tournoi** de la page Jouer, entre *Contre un moteur* et *Sur Lichess*, joue votre propre tournoi : vous
contre un plateau de moteurs et de Maia-3 à des classements autour de votre niveau, vos parties sur l'Échiquier une à la
fois et à votre rythme, les leurs entre eux jouées en arrière-plan. Ctrl+K *Lancer votre propre tournoi* ouvre sa carte
de nouveau tournoi.

**La carte de nouveau tournoi** propose tout ; *Lancer* (Entrée) lance le tournoi, et votre première partie aussitôt :

- **Nom** : *Tournoi de décembre*, l'`Event` des parties.
- **Système** : *toutes rondes* (chaque joueur rencontre chaque autre une fois, appariés par les tables de Berger de la
  FIDE ; avec un nombre impair, chacun est au repos une fois, sans point), *toutes rondes aller-retour* (les parties
  retour avec les couleurs inversées), ou *Suisse, 5 rondes* (chaque ronde appariée d'après les résultats, ceux qui ont
  autant de points l'un contre l'autre, jamais deux fois la même paire tant qu'on peut l'éviter ; un joueur sans
  adversaire est exempt, un point), ses rondes dans le champ à côté.
- **Les joueurs** : vous, à votre classement contre les moteurs (sinon votre classement rapide Lichess, sinon 1500), et
  5 adversaires proposés autour de lui, de −150 à +150 : des moteurs réglés par leur Elo et Maia-3 à un classement
  (une fois dans votre profil), mélangés, le plus faible d'abord ; un moteur peut venir deux fois, à deux forces. Le
  moteur ou Maia-3 de chaque ligne et sa force peuvent être changés (le classement de Maia-3 de 50 en 50, de 600 à
  2600), *×* en retire un, *+ Un adversaire* en ajoute un : 3
  joueurs au moins, 12 au plus (un toutes rondes à 12 vous demande déjà 11 parties). *Proposer de nouveau* propose le
  plateau à nouveau. Un moteur sans `UCI_Elo` joue à pleine force, et vos parties contre lui ne comptent pas.
- **Cadence** : les pastilles de la page Jouer, *Autre…* compris (voir [Les cadences](#les-cadences)), pour vos
  parties ; les leurs entre eux se jouent en 1 + 1.
- **Les règles** : les échecs, le Chess960 (un départ par ronde, au hasard ou par son numéro, le même pour toutes les
  parties de la ronde), ou une variante, que chaque adversaire doit jouer (Maia-3 ne connaît que les échecs), voir [Les
  variantes des échecs](#les-variantes-des-échecs).
- **Le compte** : *Compter vos parties pour votre classement (sans aides, comme sur la page Jouer)*, coché, chaque
  partie compte comme une partie comptée de la page Jouer, contre la force déclarée de son adversaire, Maia-3 à sa
  force mesurée contre les moteurs (voir [Votre classement contre les moteurs](#votre-classement-contre-les-moteurs)) ;
  décoché, vos parties ont les aides de la page
  Jouer. Vos parties se jouent avec les ouvertures propres des moteurs, sans handicap ni objectif.

**Le tournoi** a ensuite sa carte dans la section, avec une pastille pour chaque tournoi (*Tournoi de décembre · ronde
3 sur 5*, et *+ Un nouveau tournoi*) :

- son système, ses joueurs, sa cadence, ses règles, sa ronde et son début ; un tournoi commencé avec Maia 1 dit une
  fois que ses joueurs Maia sont désormais joués par Maia-3, aux mêmes classements ;
- **la prochaine partie** : *Ronde 3 : à vous, contre Maia-3 1600, avec les Blancs* et *Jouer · Entrée* (*Y revenir*, ou
  *Reprendre* pour une partie gardée) ; ce que la ronde attend (*les 2 autres parties de la ronde sont terminées (0-1,
  ½-½) ; la ronde 4 commence après la vôtre*) ; si elle compte (*Comptée pour votre classement.*, ou contre Maia-3
  *Comptée pour votre classement : Maia-3 à 1600 compte pour 1360 contre les moteurs.*) ; les parties des moteurs en
  cours ;
- **le classement** : place, joueur, force, points, parties, gains, nulles et défaites, *SB*, et *BH* dans un suisse :
  classés par points, puis Sonneborn-Berger, puis les parties entre les ex æquo ; dans un suisse, par points, puis
  Buchholz, puis Sonneborn-Berger ;
- **le tableau croisé** : un clic sur un résultat ouvre cette partie sur l'Échiquier ; un clic sur votre partie à jouer
  la joue ;
- **les rondes** : chaque partie avec son résultat, ou *à jouer*, *en cours*, *en attente* ; les repos et les
  exemptions, les parties perdues par forfait.

**Vos parties** se jouent comme toute partie contre un moteur (voir [La partie contre un
moteur](#la-partie-contre-un-moteur)), la carte nommant le tournoi et la ronde. À sa fin, la carte dit où vous en êtes
(*Tournoi de décembre · après la ronde 3 : vous êtes 3e sur 6, 2½ points.*) ; *Partie suivante · Entrée* joue la
suivante quand la ronde le permet, *Le tournoi ›* montre sa carte ; il n'y a pas de revanche. Une partie que vous
arrêtez sans résultat attend d'être rejouée depuis son départ.

**Leurs parties entre eux** se jouent en arrière-plan pendant que vous jouez les vôtres, en 1 + 1, par la boucle de jeu
propre à RookStudio : un thread chacune, 4 à la fois au plus, dans le budget de cœurs (elles attendent leur tour quand
il manque), avec les ouvertures propres des moteurs ; Maia-3 joue comme le fait l'adversaire qui joue comme un humain,
mais aussitôt plutôt qu'en prenant son temps de réflexion. Elles peuvent jouer la ronde suivante en avance, ses
résultats montrés une fois cette ronde commencée, pour qu'une ronde soit prête quand vous finissez la vôtre. Elles
attendent pendant qu'une de vos parties se joue sur Lichess ; une partie coupée par cela, ou par la fermeture de
RookStudio, est rejouée depuis son départ. Un moteur qui ne démarre pas, s'arrête, ou joue un coup illégal perd sa
partie, comme celui qui n'est plus dans votre bibliothèque ; la ligne de la ronde le dit.

**À votre rythme** : le tournoi attend entre vos parties aussi longtemps qu'il le faut, et fermer RookStudio pendant
votre partie la garde, comme pour toute partie. *En cours* de la page Accueil dit où chacun en est (*Tournoi de
décembre · ronde 3 : à vous, contre Maia-3 1600*), Entrée y menant. Plusieurs tournois peuvent attendre ; une partie se
joue à la fois. Ctrl+K a *Jouer votre partie de « Tournoi de décembre » : ronde 3*.

**L'abandonner** : *Abandonner le tournoi…* (Ctrl+K *Abandonner « … »…*) montre d'abord ce que cela fait : vos parties
restantes perdues, écrites *forfait* dans le tournoi et dans aucune de vos bases, pas comptées pour votre classement ;
les parties des moteurs pas encore jouées, et les rondes pas encore appariées, jamais jouées ; le classement qui en
résulte. *L'abandonner · Entrée* termine le tournoi là, *Continuer à jouer · Échap* revient en arrière. Votre partie
sur l'Échiquier est d'abord terminée ou abandonnée.

**Ce qui est gardé** : chaque partie dans *Mes parties contre les moteurs*, avec `Event` (le nom du tournoi), `Round`,
`WhiteElo` et `BlackElo` (votre classement avant la partie quand vous en avez un, la force déclarée de l'adversaire,
aucune à pleine force), sa `Variant` et sa cadence ; le tournoi dans le dossier `play/tournaments` du profil, relu au
prochain lancement. Un fichier qui ne peut pas être lu est mis de côté (`.unreadable`), et la section le dit.

### Sur Lichess
<!-- en: on-lichess 37d530b3 -->

La section **Sur Lichess** de la page Jouer joue vos parties Lichess depuis RookStudio, par la Board API de Lichess, qui
est faite pour des personnes. Elle a deux moitiés, *Parties*, décrite ici, et *Tournois* (voir [Arènes et tournois
suisses](#arènes-et-tournois-suisses)) ; celle affichée en dernier revient. Il faut votre compte associé (voir [Associer
votre compte](#associer-votre-compte)) ; la première fois, Lichess demande une permission de plus, *Jouer vos parties* (`board:play`) : *Autoriser sur Lichess…* (Entrée)
ouvre la page de Lichess, votre compte reste associé pendant ce temps, et le jeton qu'elle remplace est révoqué. RookStudio
ne joue jamais un coup que vous n'avez pas joué. Ce qui quitte la machine : vos recherches d'adversaire et vos défis,
vos coups, vos messages de discussion, nulles et abandons, avec le jeton de votre compte ; les choix sont gardés dans le
`play/lichess.json` du profil.

- **Chercher une partie** : rapide (10+0, 10+5, 15+10), classique (30+0, 30+20) ou par correspondance (1 à 14 jours par
  coup), classée ou non, contre des adversaires de tout classement ou d'un classement proche du vôtre à cette cadence
  (±). Lichess garde le blitz et le bullet pour son site : un programme ne les cherche pas, et le blitz reste possible en
  défi direct. *Chercher un adversaire* (Entrée) met la recherche dans le salon de Lichess une fois le flux d'événements
  de Lichess ouvert, comme Lichess le demande, pour que le début de la partie ne soit pas manqué. Une recherche en direct
  vit tant que RookStudio la tient ouverte : Échap la retire, de même que fermer RookStudio ; la partie trouvée s'ouvre
  sur la page Échiquier. Une recherche par correspondance reste dans le salon jusqu'à ce que quelqu'un l'accepte (l'API
  ne peut pas la retirer ; le salon de lichess.org le peut), et sa partie arrive parmi vos parties en cours.
- **Défier un joueur** : son nom, la cadence (3+2, 5+3, 10+5, 15+10, 3 jours, ou *autre…* : minutes et secondes ajoutées
  par coup, ou jours par coup ; trois minutes au moins, l'incrément compté quarante fois, puisque la Board API ne joue
  pas de bullet), classée ou non, votre couleur. Un défi en direct attend la réponse tant que vous restez (Échap, ou *Le
  retirer*). Refusé, la raison de Lichess est indiquée (*trop rapide pour lui*) avec d'autres cadences à un clic (plus
  lentes après « trop rapide ») ; accepté, la partie s'ouvre sur la page Échiquier.
- **Un défi reçu** arrive en haut de la section (*Accepter* · Entrée, *Refuser ▾* avec les raisons de Lichess : *Pas
  maintenant*, *Plus tard*, *Trop rapide pour moi*, *Trop lent pour moi*, *Amicales seulement*, *Classées seulement*),
  sur la page Accueil sous *En cours*, et dans un avis au coin de la fenêtre où que vous soyez, avec un son quand les
  sons sont activés ; *Plus tard* met l'avis de côté. Pendant une partie en direct, il attend la fin de la partie. Une
  partie que la Board API ne peut pas jouer (bullet, une variante autre que le Chess960) se joue sur lichess.org.
- **Vos parties en cours** : celles où c'est à vous de jouer d'abord, avec le temps qui reste pour jouer ; un clic en
  ouvre une sur la page Échiquier, où votre coup se joue.

Le flux d'événements est celui du [Fair-play](#fair-play) : Lichess en ouvre un par jeton, et il dit les débuts et les
fins des parties, les défis reçus et le sort de ceux que vous avez envoyés.

### Une partie sur Lichess
<!-- en: a-game-on-lichess 15ac0e49 -->

La partie se joue sur la page Échiquier, dans une vue pour l'étude : l'échiquier tourné de votre côté, les classements
et les pendules des joueurs dans leurs bandeaux, et au-dessus de la colonne la carte de la partie : ce qu'elle est
(*Classée · Rapide 10+5 contre …*), à qui c'est de jouer, *Proposer la nulle*, *Abandonner…* (Entrée, ou un second clic,
dans les quelques secondes), *Proposer de reprendre le coup*, *Annuler la partie* (avant que les deux camps aient joué),
*Discussion* (la discussion des joueurs), *Ouvrir sur lichess.org*.

- En direct, vos coups partent dès qu'ils sont joués, sur l'échiquier ou tapés (la première lettre d'un coup ouvre le
  champ, Entrée le joue). Un coup joué pendant le tour de votre adversaire attend le vôtre (une flèche en pointillés), et il
  est alors joué s'il est légal ; Échap le retire. Avant votre premier coup, la carte décompte le temps que donne
  Lichess avant d'annuler la partie.
- Par correspondance, un coup attend votre confirmation (*Votre coup : 10.g4 · pas encore envoyé*, une flèche sur
  l'échiquier) : *Envoyer* (Entrée), ou *Le reprendre* (Échap). La carte liste vos autres parties par correspondance, à
  un clic.
- La proposition de nulle ou la demande de reprise de votre adversaire arrive dans la carte avec *Accepter* et
  *Refuser* ; la vôtre attend sa réponse. Si votre adversaire quitte la partie, la carte décompte jusqu'à ce que Lichess
  vous laisse revendiquer la victoire (*Revendiquer la victoire*, *Réclamer la nulle*).
- **Les aides** : le verrouillage du [Fair-play](#fair-play) tient, comme pour toute partie à vous. En direct, toutes
  les aides sont verrouillées sur chaque position : les onglets Analyse, Arbre, Références et Questions, l'analyse, la
  menace, les tables, le cloud et l'assistant. Par correspondance, le moteur, le cloud, les tables et l'assistant sont
  verrouillés sur la partie ; l'arbre de vos bases et vos livres restent ouverts, puisque Lichess y autorise un livre.
- **Une coupure** : la carte le dit (*votre pendule tourne sur Lichess*) et réessaie d'elle-même, après 1, 2, 3, puis
  toutes les 5 secondes ; toute la partie revient avec la connexion, la discussion aussi. Un coup joué entre-temps ne
  part pas : rejouez-le une fois la connexion revenue. *Ouvrir la partie sur lichess.org* reste à portée de main.
- **Fermer RookStudio** pendant une partie en direct demande d'abord (*Rester* · Échap, *Fermer quand même*) : la partie
  continue sur Lichess, votre pendule tournant. Au prochain lancement, une partie encore en cours revient sur la page
  Échiquier, et la page Accueil la montre en premier. Une autre partie ouverte sur l'échiquier entre-temps laisse la
  vôtre continuer : *Revenir à la partie* la ramène.
- À la fin, la carte dit comment la partie s'est terminée et ce qu'elle a fait à votre classement ; la partie arrive
  dans votre base Lichess, avec l'analyse de Lichess quand il y en a une, son bilan à un clic, comme vos autres parties
  terminées (voir [Vos parties terminées](#vos-parties-terminées)). *Une autre partie* cherche de nouveau avec la même
  cadence.

### Arènes et tournois suisses
<!-- en: arenas-and-swiss-tournaments 042061fe -->

La moitié *Tournois* de la section **Sur Lichess** de la page Jouer rejoint une arène de Lichess, ou un tournoi suisse
d'une de vos équipes, et joue ses parties depuis RookStudio. La carte *Tournois Lichess* de la page Lichess y mène
aussi, *Rejoindre* sur la ligne d'une arène (voir [Les tournois Lichess](#les-tournois-lichess)).

- **Ce que Lichess permet.** Sa Board API ne joue que des parties rapides, classiques et par correspondance, jamais de
  blitz ni de bullet en tournoi : ces arènes-là se suivent dans la mosaïque et se jouent sur lichess.org, et leur
  ligne le dit, avec le lien. La section liste les arènes rapides et classiques que vous pouvez jouer.
- **La première fois**, Lichess demande une permission de plus, `tournament:write` (pour rejoindre un tournoi, s'y
  mettre en pause et le quitter) ; `board:play`, pour jouer, est déjà donnée. *Autoriser sur Lichess…* (Entrée) ouvre
  la page de Lichess ; votre compte reste associé en attendant, et le jeton qu'elle remplace est révoqué.
- **Rejoindre une arène** : ses conditions telles que Lichess les juge, chacune avec vos chiffres (*Au moins 20 parties
  classées en Rapide (vous : 312)*), une condition manquante dite avant que vous rejoigniez ; ses règles en une ligne
  chacune, et *Les règles complètes sur lichess.org* ; *Rejoindre* (Entrée). Un refus est dit avec les mots de
  Lichess : pour une arène réservée aux membres d'une équipe, *Ouvrir l'équipe sur lichess.org*, car RookStudio ne gère
  pas les équipes.
- **En attendant une partie** : Lichess n'apparie un joueur absent de la page de l'arène que pendant une minute, aussi
  RookStudio vous réinscrit-il chaque minute pendant que vous attendez ; fermé, il ne le fait plus, et vous n'êtes plus
  apparié, vos points restant. La partie suivante s'ouvre d'elle-même sur la page Échiquier.
- **La ligne de l'arène**, au-dessus de la section et de la carte de la partie : votre rang sur tant de joueurs, vos
  points, la série (*le prochain gain compte double*), le temps restant, et *Pause* (Alt+P), qui vous retire après la
  partie en cours, vos points restant ; *Retour dans l'arène* (Alt+P) vous réinscrit. La page de l'arène est demandée
  toutes les 15 secondes ; après un 429 (trop de requêtes), son classement attend une minute et le dit, vos parties
  continuant.
- **Jouer** : comme toute partie sur Lichess (voir [Une partie sur Lichess](#une-partie-sur-lichess)), avec *Berserk*
  là où l'arène le permet, avant votre premier coup seulement (la moitié de votre pendule, un point de plus si vous
  gagnez) ; Lichess ne permet ni de reprendre un coup ni d'annuler la partie dans un tournoi. Une partie de tournoi dont
  vous ne jouez pas le premier coup à temps est perdue, pas annulée, et la carte le dit. Sous la carte, la partie
  précédente à sa fin : *Gagnée en 34 coups · +2 points · la série commence*.
- **Les aides** restent verrouillées tant que vous êtes dans l'arène une fois qu'elle a commencé, entre deux parties
  aussi, puisque la suivante arrive en quelques secondes : le moteur, l'arbre, le cloud, les tables, l'assistant et les
  rapports (le dossier d'un joueur, un rapport d'ouverture, un tableau croisé). *Pause* vous les rend (voir
  [Fair-play](#fair-play)).
- **Sa fin** : votre rang et vos points ; chaque partie est dans *Lichess · votre nom*, comme vos parties terminées
  (voir [Vos parties terminées](#vos-parties-terminées)), leur bilan proposé alors : *Faire le bilan de la dernière
  partie*, *Ses parties dans la liste*. Fermer RookStudio pendant une arène demande d'abord : *Mettre en pause et
  fermer*, ou *Rester* (Échap).
- **Un tournoi suisse**, pour les membres de son équipe : sa ronde sur tant, le classement après sa dernière ronde
  (points, départage, performance), vos parties ronde par ronde, et l'heure de la ronde suivante. Deux minutes avant,
  un avis dans le coin de la fenêtre le dit où que vous soyez ; votre partie s'ouvre d'elle-même sur la page Échiquier,
  et une partie dont vous ne jouez pas le premier coup à temps est perdue. *Ses parties dans la mosaïque* montre les
  parties de la ronde de ses huit premiers. Une fois qu'il est terminé, *Le garder dans une base…* prend ses parties,
  chacune avec sa ronde, et son classement (son fichier TRF) dans *Tournois Lichess* ou une autre de vos bases : le
  tableau croisé de la base le lit alors, exemptions et arrivées tardives comprises (voir [Tournois et tableaux
  croisés](#tournois-et-tableaux-croisés)), à un clic avec *Ouvrir son tableau croisé*.

Ce qui quitte la machine : pour suivre, le tournoi demandé et ses parties, sans compte ; pour rejoindre, avec votre
jeton, l'inscription, la pause et vos coups. Une requête à la fois, une minute après un 429. Ctrl+K a *Jouer une arène
ou un tournoi suisse sur Lichess*, *Rejoindre l'arène : …*, *Pause dans l'arène*, *Revenir à l'arène*, *Berserk* et
*Garder le suisse dans une base…*.

## La page Lichess
<!-- en: the-lichess-page 0c6f9833 -->

Tout ici est facultatif : RookStudio fonctionne sans compte et sans Internet, et ce qui part chez Lichess est indiqué
là où vous le décidez. Sa colonne de droite contient les services : les diffusions, les tournois de Lichess, Lichess TV,
les joueurs suivis, les évaluations gardées hors ligne, *Vos moteurs sur lichess.org* dès qu'un de vos moteurs est
proposé à l'échiquier d'analyse de lichess.org (voir [Votre moteur sur lichess.org](#votre-moteur-sur-lichessorg)), et
ce que l'analyse peut demander en ligne.

### Associer votre compte
<!-- en: linking-your-account 8b1bc649 -->

*Associer le compte…* ouvre lichess.org dans le navigateur, où vous autorisez RookStudio sans lui donner de mot de
passe. Lichess renvoie le navigateur vers 127.0.0.1, sur un port que seul RookStudio écoute pendant l'association ;
sans réponse en 5 minutes, l'association s'arrête d'elle-même. Quand aucun navigateur ne s'ouvre, l'adresse s'affiche,
à coller dans un navigateur de cette machine.

Une fois le compte associé, la carte donne son nom et la date d'expiration de son jeton (un an après ; *Renouveler…* un
mois avant). RookStudio ne lit que votre nom et vos données publiques, et en demande plus quand une fonction en a
besoin : lire les diffusions, par exemple. Le jeton est gardé dans votre profil, lisible par vous seul ; *Dissocier* le
révoque chez Lichess et le supprime ici, et vos bases restent. Un compte associé apporte l'explorateur d'ouvertures de
Lichess dans l'onglet Arbre (les maîtres, tous les joueurs, un joueur), et vos parties synchronisées plus vite, vos
parties privées aussi.

### Les parties d'un joueur
<!-- en: a-players-games 3d841cf1 -->

*Les parties d'un joueur* importe les parties publiques d'un joueur Lichess, vous ou un autre, dans une base
(*Lichess · nom*), sans compte aussi : *Importer*, puis *Synchroniser* pour les parties jouées depuis. Les parties
arrivent par lots, les plus anciennes d'abord, et ce qui est reçu reste si vous annulez. *Ce qui est demandé* : les
cadences (toutes ; blitz, rapide et classique ; classique et correspondance), depuis quand (la première partie, il y a un an,
une date), les échecs standard et le Chess960 seulement. Les parties gardent leur lien vers lichess.org, leurs pendules
et les évaluations de Lichess. *Compter les nouvelles parties à l'ouverture de la page Accueil* interroge Lichess au
plus une fois par heure, avec le nom du joueur.

### Vos études Lichess
<!-- en: your-lichess-studies 11bcbad8 -->

*Vos études*, sur la page Lichess, liste les études de votre compte associé, les plus récemment modifiées d'abord. La
première fois que la carte est ouverte, RookStudio demande à Lichess la permission de lire vos études (*Autoriser sur
Lichess…*) : avec elle, vos études privées et non listées sont listées aussi ; *Sans elle*, seulement les publiques.
La liste de Lichess donne le nom de chaque étude et la date de sa dernière modification ; ses chapitres s'affichent une
fois qu'elle a été lue, et sa visibilité pour les études créées depuis RookStudio. L'étude d'un autre vient par son
lien (voir [Liens Lichess](#liens-lichess)).

Un clic sur une étude la lit la première fois : ses chapitres s'affichent, et restent dans votre profil, hors ligne
aussi. *Ouvrir un chapitre sur l'Échiquier* (ou un double clic dessus) l'ouvre, vu du côté d'où Lichess le montre.
*Importer dans une base* met chaque chapitre dans une base, comme une partie : *Études Lichess*, créée si elle manque,
ou une autre choisie à côté. Refait, ou avec *Relire* une fois l'étude importée, seuls les chapitres modifiés depuis
sont remplacés et les nouveaux ajoutés ; une partie que vous y avez supprimée reste supprimée. *En faire une étude de
théorie* montre ses commentaires dans l'onglet Arbre, relus avec l'étude (voir [Études de théorie](#études-de-théorie)) ;
une étude jamais lue est d'abord lue.

*La suivre* : à l'ouverture de la page Lichess (toutes les cinq minutes au plus), RookStudio demande à Lichess si
chaque étude suivie a changé, une requête chacune, sans la télécharger. Une étude qui a changé le dit, dans la carte et
sur sa ligne quand la carte est repliée, avec *Relire* : rien n'est téléchargé avant. Après une lecture, les chapitres
modifiés depuis la lecture précédente sont marqués.

**Depuis l'Échiquier**, *lichess.org…* › *Vers une étude Lichess…* ouvre à côté de l'échiquier une carte qui envoie la
partie dans une de vos études (une étude pleine, à 64 chapitres, n'est pas proposée) ou dans une nouvelle, dont le nom
et la visibilité se choisissent là : privée, non listée ou publique, privée d'abord. Le nom du chapitre, le côté d'où
il est vu et si les commentaires de l'assistant partent aussi (comme simples commentaires après ceux du coup) se
choisissent dans la même carte ; Entrée envoie, Échap l'abandonne. Ce qui part, c'est la partie en PGN : ses en-têtes,
ses coups et variantes, vos commentaires et symboles, ses flèches et cases, ses pendules ; les données des moteurs, les
évaluations et tout le reste de ce qui est à vous restent ici. Le premier envoi demande à Lichess la permission d'écrire
dans vos études. Une fois l'envoi fait, *L'ouvrir sur lichess.org* ou *Copier son lien*.

Plus tard, le bandeau au-dessus des coups dit *Envoyée à Lichess · 2 modifications depuis*, avec *Envoyer les
modifications* : les coups, variantes et notes du chapitre sont remplacés sur Lichess par ceux de la partie, ses
balises aussi quand elles ont changé. Rien ne part de lui-même. Un chapitre ouvert depuis vos études dit *De votre étude
Lichess*, et envoie ses modifications de la même façon.

Les limites de Lichess : 64 chapitres par étude, 30 nouvelles études par jour.

### Diffusions officielles
<!-- en: official-broadcasts 9c582d92 -->

Les diffusions officielles en direct, les plus connues d'abord (*Toutes les diffusions en direct* pour les autres), et
les prochaines. *Suivre* ouvre une ronde dans une mosaïque sur la page Lichess : la carte de chaque partie avec les
noms, les pendules, le dernier coup, la barre d'évaluation, et le score et la ligne du moteur choisi dans *Analysées
par* ; à droite, la partie choisie avec ses derniers coups, *Suivre sur l'échiquier* et *Copier le PGN*, puis la ronde.
Les parties sont analysées sur votre machine, avec votre moteur, autant à la fois que le permettent les cœurs que
laissent les tournois, la partie choisie en premier, et seulement tant que la mosaïque est affichée. Sur l'échiquier, la
partie avance à chaque coup reçu ; revenir en arrière pour l'analyser la laisse avancer derrière, et *Retour au direct*
la ramène ; *Retour à la mosaïque* (Échap) revient à la ronde.

Lichess permet de suivre quatre rondes à la fois sans compte, huit avec un compte. Depuis août 2026, il ralentit
fortement une diffusion suivie sans un compte autorisé à lire les diffusions : la première fois, RookStudio demande
cette permission (*Autoriser sur Lichess…*, ou *Suivre sans elle*). Une ronde dont toutes les parties sont terminées va
dans la base *Diffusions*.

### Plus loin avec une diffusion
<!-- en: more-of-a-broadcast 3d035f0f -->

À droite de la mosaïque d'une diffusion, sous la ronde, **le classement** : le rang, le titre, le classement Elo et les
points de chaque joueur tels que les organisateurs les donnent (la fédération, l'équipe, la performance et la
variation de classement sous la souris), les douze premiers ou tous ; pour une compétition par équipes, les équipes
d'abord, par points de match puis par points de partie. Lichess les donne sans compte ; ils sont redemandés toutes les
deux minutes tant que la mosaïque est affichée.

*Tout le tournoi*, à côté du nom d'une ronde, suit toutes les rondes en cours du tournoi, et chaque suivante dès
qu'elle commence : la mosaïque montre la ronde en direct, et **Les rondes** au-dessus en montre une autre (un clic sur
celle en direct suit de nouveau les suivantes). Chaque ronde va dans la base *Diffusions* quand elle se termine.
*Tableau croisé*, à côté du classement, montre le tableau croisé des rondes suivies à la place des échiquiers (voir
[Tournois et tableaux croisés](#tournois-et-tableaux-croisés)).

**Chercher dans les diffusions**, en haut des diffusions officielles, cherche une diffusion récente par son nom :
Lichess ne répond qu'à un compte autorisé à lire les diffusions, demandé la première fois. *Retour à la liste* montre de
nouveau les diffusions en cours.

### Liens Lichess
<!-- en: lichess-links c975cfa4 -->

Une adresse Lichess collée avec Ctrl+V sur la page Échiquier ou sur la page Bases est reconnue sans rien demander à
Lichess : une partie (`lichess.org/abcd1234`, avec `/white`, `/black` ou un coup après `#`), une étude ou un de ses
chapitres, une ronde ou un tournoi de diffusion, une arène, un tournoi suisse, un joueur (`lichess.org/@/name`) ou vos
favoris. Une adresse que RookStudio ne connaît pas est signalée comme telle, et rien n'est demandé.

Une carte dit alors ce que c'est, où vont ses parties et ce qui est demandé à Lichess ; Entrée le fait, Échap
l'abandonne :

- une partie ou un chapitre s'ouvre sur l'échiquier, du côté et au coup que montre l'adresse, ou va dans une base ;
- une étude, une diffusion, une arène, un tournoi suisse ou vos favoris arrivent dans une base en arrière-plan, leurs
  parties comptées à mesure qu'elles arrivent, avec *Annuler* ; puis *Ouvrir la base* ;
- une ronde en cours peut plutôt être suivie en direct (voir [Diffusions officielles](#diffusions-officielles)) ;
- les parties d'un joueur vont dans sa base, par [sa synchronisation](#les-parties-dun-joueur).

La base proposée est celle choisie sur la page Bases quand le lien y a été collé, sinon *Parties Lichess*, *Études
Lichess*, *Diffusions*, *Tournois Lichess* ou *Favoris Lichess*, créée si elle manque ; une autre peut être choisie.
Une partie est demandée par son identifiant, sans compte ; une étude privée avec votre jeton ; les diffusions avec un
compte autorisé à les lire, demandé une fois, comme pour suivre une ronde ; vos favoris demandent un compte associé.

### Fair-play
<!-- en: fair-play 49031bc3 -->

Lichess interdit toute aide pendant une partie. Avec votre compte associé, RookStudio s'y tient où que vous jouiez, dans
le navigateur ou sur un téléphone :

- tant que dure une de vos parties en direct, la page Échiquier verrouille ses onglets Analyse, Arbre, Références et
  Questions, et ni le moteur, ni la menace, ni les tables, ni le cloud, ni l'assistant ne regardent la moindre
  position ; les échiquiers ne montrent aucune des flèches de l'analyse ni son évaluation, y compris celles de la
  recherche que le verrouillage a arrêtée. Un bilan en cours s'arrête, les passes qu'il a faites étant gardées. Les
  tournois de moteurs continuent, sans analyse sur leur Échiquier. Tout revient de lui-même quand la partie se termine.
- une partie par correspondance verrouille le moteur, le cloud, les tables et l'assistant sur la partie de l'échiquier
  qui passe par sa position, du premier coup jusqu'à ce qui la suit, y compris une position de cette partie montrée
  depuis une variante ; Lichess y autorise un livre et une base, si bien que l'arbre de vos bases et leurs parties de
  référence restent ouverts. Avant son premier coup, elle ne verrouille que la position de départ : toute partie y
  passe. Sur toute autre partie, tout fonctionne.
- tant que vous êtes dans une arène depuis RookStudio, chaque aide reste verrouillée entre deux parties aussi, les
  rapports avec elles, jusqu'à *Pause* (Alt+P) ou la fin de l'arène (voir [Arènes et tournois
  suisses](#arènes-et-tournois-suisses)).

Vos parties par correspondance sur chess.com verrouillent les mêmes aides une fois que la page Accueil les montre ; ses
parties en direct ne sont pas signalées à RookStudio (voir [Vos parties en cours sur
chess.com](#vos-parties-en-cours-sur-chesscom)).

Un bandeau sur la page Échiquier dit quelle partie verrouille quoi. La carte Lichess de la page Accueil liste vos
parties en cours, celles où c'est votre tour d'abord, chacune avec sa pendule ou le temps qui reste pour jouer, et
*Ouvrir sur lichess.org*, ou *Sur l'Échiquier* une fois que RookStudio peut jouer vos parties (voir [Une partie sur
Lichess](#une-partie-sur-lichess)). Les parties de votre bot Lichess ne sont pas les vôtres et ne verrouillent rien ;
pendant votre propre partie en direct, la recherche du bot n'est pas montrée (voir [Un bot Lichess](#un-bot-lichess)).
Lichess TV ne montre jamais vos propres parties, même à la une, et les moteurs de la mosaïque se reposent pendant votre
partie en direct (voir [Lichess TV](#lichess-tv)). Votre moteur proposé à l'échiquier d'analyse de lichess.org se met en
pause pendant votre partie en direct, et n'analyse jamais les positions de vos parties par correspondance (voir [Votre
moteur sur lichess.org](#votre-moteur-sur-lichessorg)).

Vos parties en cours sont demandées avec le jeton de votre compte quand la page Accueil s'affiche, toutes les trente
secondes tant que dure une partie en direct et toutes les dix minutes tant que dure une partie par correspondance. La
page Lichess propose une fois d'être plutôt averti de leur début et de leur fin, pendant que RookStudio est ouvert :
une permission de plus, lire vos défis ; la permission de jouer vos parties (voir [Sur Lichess](#sur-lichess)) en est
avertie par le même flux. RookStudio ne lit les coups que des parties que vous jouez depuis lui, et ne joue que les
coups que vous jouez. Sans l'une ni l'autre permission, le verrouillage vient quand la page Accueil s'affiche.

### Vos parties terminées
<!-- en: your-finished-games 3109239c -->

Quand une de vos parties se termine, RookStudio l'amène dans *Lichess · votre nom*, une base créée si elle manque, avec
ses pendules, son ouverture et, quand vous avez demandé à Lichess de l'analyser, les évaluations de Lichess. Un bandeau
sur la page Échiquier, et une ligne sur la page Accueil, disent comment elle s'est terminée ; *Faire son bilan* (Entrée)
redemande à Lichess son analyse, qui a pu être demandée entre-temps, ouvre la partie et lance son bilan.
*Pas maintenant* (Échap) met le bandeau de côté.

L'analyse de Lichess s'affiche alors à côté de celle de votre moteur : sa courbe sur le graphe, et la précision de
chaque analyse sous les chiffres des deux camps dans l'onglet Bilan, la même formule pour les deux. *Faire aussitôt le
bilan de mes parties terminées*, sur la page Lichess, lance le bilan de lui-même, sauf si l'Échiquier contient une
partie aux modifications non enregistrées ou un travail en cours ; le bandeau le propose alors. Les parties d'une arène
arrivent de la même façon, leur bilan proposé à la fin de l'arène.

### Joueurs suivis
<!-- en: followed-players 9a60f4cb -->

La carte *Joueurs suivis* de la page Lichess liste les joueurs que votre compte suit sur Lichess et ceux que vous
ajoutez par leur nom, chacun avec un point : rouge pendant qu'il joue, avec la cadence de la partie, vert quand il est
en ligne. Leur statut est demandé toutes les quinze secondes tant que la carte ou leur mosaïque est affichée, sans
compte.

*Leurs parties dans la mosaïque* montre les parties qu'ils jouent dans la mosaïque des diffusions, chacune analysée
par votre moteur, huit au plus, comme Lichess le permet à une adresse, les rondes que vous suivez et les parties de
Lichess TV comptées avec elles ; Lichess montre leurs coups avec trois coups de retard, à tout le monde. Une partie qui
se termine reste avec son résultat jusqu'à ce qu'une autre prenne sa place. Lire les joueurs que suit votre compte
demande une permission de plus, demandée la première fois ; *Sans elle*, les joueurs ajoutés par leur nom sont suivis.
Votre propre compte et vos propres parties n'y viennent jamais.

### Lichess TV
<!-- en: lichess-tv 820042bb -->

La carte *Lichess TV* de la page Lichess liste les chaînes d'échecs standard : *Mieux classés*, *Bullet*, *Blitz*,
*Rapide*, *Classique*, *UltraBullet*, *Bots* et *Ordinateur* (des joueurs contre l'IA de Lichess) ; les chaînes des
variantes ne sont pas montrées. Chacune donne la partie que Lichess met à la une sur elle, ses deux joueurs avec leurs
classements, et sa cadence. La liste est relue quand la carte s'affiche, au plus une fois toutes les
30 secondes.

*La mosaïque* montre les parties en cours de la chaîne dans la mosaïque des diffusions, sa troisième source : la ligne
en haut passe de l'une à l'autre (*Diffusions*, *Joueurs suivis*, *Lichess TV*, *Tournois Lichess*), et les chaînes
sont des pastilles en dessous. Les mêmes tuiles, un de vos moteurs pour chaque partie, la partie choisie à droite avec *Suivre sur
l'échiquier*. Lichess liste jusqu'à 30 parties par chaîne, et permet à une adresse de suivre 8 parties à la fois, les
rondes que vous suivez (une chacune) et les parties des joueurs suivis comptées avec elles : la mosaïque montre ce qui reste,
la partie à la une d'abord. Une partie terminée montre son résultat quelques secondes, puis laisse sa place à une autre
de la chaîne. Lichess montre les coups avec trois coups de retard à quiconque regarde, et la mosaïque le dit.

*L'Échiquier* (ou un double clic sur une tuile) ouvre la partie sur l'Échiquier, qui la suit ; la carte au-dessus de sa
colonne dit ce qu'elle est : *Lichess TV · Blitz · la partie à la une, 3+0*. Quand elle se termine, l'Échiquier passe de
lui-même à la partie à la une suivante de la chaîne, la partie quittée à un Ctrl+Tab ; *Rester sur cette partie* garde
l'échiquier sur elle. *Garder cette partie…* la met, à sa fin, dans une base de votre choix : *Lichess TV*, créée si
elle manque, ou une autre des vôtres ; d'ici là, elle attend dans votre profil, même si RookStudio se ferme. *Retour à
la mosaïque* (Échap) revient à la mosaïque de la chaîne.

Sur la page Moteurs, la fiche d'un moteur a *Lichess TV : Bots, Ordinateur* : les meilleurs bots de Lichess, ou des
joueurs contre son IA, dans la mosaïque, ce moteur analysant chaque partie.

Vos propres parties ne s'affichent jamais, même à la une : celles de votre compte associé et de votre bot Lichess (voir
[Un bot Lichess](#un-bot-lichess)). Tant que dure une de vos parties en direct, les moteurs de la mosaïque se reposent
(voir [Fair-play](#fair-play)). Ce qui quitte la machine : la chaîne demandée et les parties suivies, sans compte ; rien
n'est gardé de lui-même. Ctrl+K a *Lichess TV*, chaque chaîne dans la mosaïque (et sur l'Échiquier une fois la carte
lue), et, pour la partie de l'Échiquier, rester sur elle ou passer à la partie suivante de la chaîne, la garder, et
revenir à la mosaïque.

### Les tournois Lichess
<!-- en: lichess-tournaments fe42cfa6 -->

La carte *Tournois Lichess* de la page Lichess liste les arènes de Lichess en cours et à venir, lues sans compte :
*Rapide*, *Classique* ou *Toutes*, chaque ligne avec son nom, sa cadence, quand (*encore 38 min*, *dans 40 min*), ses
joueurs, *Suivre*, et *Rejoindre* ou pourquoi pas : *Blitz : sur lichess.org* (un clic l'ouvre), *condition non
remplie* (sous la souris, laquelle, avec vos chiffres). Les arènes des variantes ne sont pas montrées ; la liste est
relue quand la carte s'affiche, au plus une fois par minute.

*Les tournois suisses de vos équipes*, en dessous, liste ceux des équipes dont vous êtes membre : lire vos équipes
demande une permission de plus, `team:read`, demandée une fois (*Lire mes équipes…*). Chaque ligne donne ses rondes, sa
cadence, quand, ses joueurs, et *Rejoindre* ; *Suivre* pendant qu'il se joue ; *Le garder dans une base…* une fois
terminé.

*Suivre* montre le tournoi dans la mosaïque des diffusions, sa quatrième source à côté de *Diffusions*, *Joueurs
suivis* et *Lichess TV* : les parties en cours de ses huit premiers, comme le tournoi les donne, une partie terminée
laissant sa place à la suivante ; Lichess montre leurs coups avec trois coups de retard, et permet à une adresse de
suivre huit parties à la fois, les rondes et les joueurs que vous suivez comptés avec elles ; chacune analysée par votre
moteur, comme le fait la mosaïque. À droite, son classement, demandé toutes les 15 secondes : le rang, le classement,
la feuille de chaque joueur (les points de chaque partie, la plus récente en dernier comme sur lichess.org, les points
doublés d'une série en orange) et son score ; celui d'un suisse après sa dernière ronde. Un clic choisit une partie, un
double clic l'ouvre sur la page Échiquier ; votre propre partie ne s'affiche jamais. Un suisse ne liste pas ses parties
en cours : elles sont trouvées par joueur, ceux de ses huit premiers, à chaque ronde. Sans compte ; rien n'est gardé de
lui-même. Ctrl+K a *Tournois Lichess : arènes et tournois suisses*, *Suivre l'arène : …* (une fois que la carte a lu
la liste) et le tournoi suivi dans la mosaïque.

### Préparer une partie
<!-- en: preparing-a-game e92b6c53 -->

La carte *Préparer une partie contre* de la page Lichess prend un nom Lichess et ouvre son dossier (voir [Le dossier
d'un joueur](#le-dossier-dun-joueur)) avec sa source Lichess cochée. Les parties de ce joueur sur la dernière année, en
blitz, rapide et classique, arrivent dans une base à part, *Lichess · nom*, synchronisée de nouveau la fois suivante,
et son profil public donne son niveau. Le dossier montre alors ce qu'il joue en ligne à côté de ce que vos bases ont
de lui (le joueur dont c'est le compte Lichess, une fois associé), vos parties contre lui (votre compte associé), et les
lignes qu'il joue souvent auxquelles vos répertoires ne répondent pas, sur les deux sources, les plus fréquentes
d'abord ; un clic sur l'une d'elles l'ouvre sur l'Échiquier, son onglet Arbre sur ses parties. Seuls son nom et ces
filtres partent chez Lichess. Pendant qu'une de vos parties contre lui se joue sur Lichess, le dossier ne montre rien
de lui.

Pour un adversaire qui joue sur chess.com, tapez son nom dans *Préparer une partie contre* de la carte chess.com de
l'Accueil (elle est là une fois votre propre pseudo donné, voir [Vos classements chess.com](#vos-classements-chesscom)),
ou après Ctrl+K, *Préparer une partie contre un joueur de chess.com…*. Ses douze derniers mois de parties arrivent un
par un dans *chess.com · nom*, sans bullet ni variantes, *Annuler* gardant ceux déjà arrivés ; la fois suivante, seuls
les mois manquants et le plus récent sont demandés. Vos propres parties chess.com contre lui comptent aussi, chacune une
fois. Seul son nom part chez chess.com, avec les demandes de ses mois et de ses classements. Pendant que vous jouez
contre lui là-bas par correspondance, son dossier est verrouillé et rien n'est demandé sur lui. RookStudio ne peut pas
voir vos parties en direct sur chess.com : ne préparez pas contre quelqu'un pendant une telle partie avec lui, le
respect de ses règles de fair-play vous revient.

### Les évaluations de Lichess, hors ligne
<!-- en: lichesss-evaluations-offline e972bc19 -->

La carte *Les évaluations de Lichess, hors ligne* garde sur votre disque ce que les serveurs de Lichess ont calculé pour
418 millions de positions (database.lichess.org, CC0) : pour chacune, l'évaluation, la profondeur et le premier coup
de sa recherche la plus profonde. Plus rien n'est demandé au réseau ensuite, et une évaluation s'affiche aussitôt
partout où Lichess en a une.

- **Ce qui est gardé** : toutes les positions (environ 3,6 Go), ou les ouvertures seulement (environ 1,5 Go), les
  positions à 24 pièces ou plus sur l'échiquier, pions compris. Le fichier de Lichess ne donne aucun numéro de coup :
  dans les parties de Lichess, 24 pièces ou plus, c'est 89 % des positions des 20 premiers coups et 8 % des suivantes.
  Les lignes de Lichess sont écartées : elles prendraient près de cinq fois la place, pour ce que votre moteur retrouve
  en une seconde.
- **Télécharger et préparer** (Entrée) lit le fichier de Lichess, environ 21 Go, pendant son téléchargement, et n'en
  garde que ce que vous avez choisi ; *Un fichier déjà téléchargé…* lit à la place `lichess_db_eval.jsonl.zst` sur votre
  disque. Pendant la préparation, il faut un peu plus de deux fois la place de ce qui est gardé ; la carte dit ce que
  votre disque a de libre.
- Les positions lues répondent par quelques millions à la fois, sans attendre la fin. *Annuler*, une coupure du
  réseau ou la fermeture du programme : *Continuer* reprend le fichier là où il s'était arrêté, *Recommencer* oublie
  ce qui a été lu.
- Une fois prête, la carte donne les positions, la taille et la date du fichier. Lichess publie le fichier de nouveau
  chaque mois : *Mettre à jour* demande sa date à database.lichess.org et lit un fichier plus récent, les évaluations
  gardées répondant jusqu'à ce qu'il soit prêt. *Les retirer* libère le disque.

Elles s'affichent à trois endroits :

- l'onglet Analyse : une ligne au-dessus du moteur, *Lichess hors ligne · +0.31 · profondeur 46 · 6…e6*, le score des
  Blancs (un clic montre le coup sur l'échiquier) ;
- le bilan d'une partie : une position connue à la profondeur 30 ou plus est prise telle quelle, sans recherche, et le
  moteur cherche les autres (sa dernière passe, 5 secondes par position par défaut, va rarement plus loin) ;
- l'onglet Arbre : une colonne *Éval.*, l'évaluation après chaque coup.

Ce qui quitte la machine : la demande du fichier à database.lichess.org, et rien d'autre. Pendant qu'une de vos
parties se joue sur Lichess, elles se masquent comme le moteur (voir [Fair-play](#fair-play)).

### En ligne pour l'analyse
<!-- en: online-for-the-analysis 1f447190 -->

Trois services, chacun demandé à sa première utilisation (pour cette position, toujours, ou pas maintenant) et
réglable ici :

- **L'évaluation cloud de Lichess**, dans l'onglet Analyse : le FEN de chaque position affichée est envoyé, sans
  compte, et Lichess répond avec les lignes que ses serveurs ont déjà calculées, quand il les a. Votre moteur répond
  toujours.
- **Finales en ligne, jusqu'à 7 pièces** : pour une position de sept pièces ou moins que les tables de votre disque ne
  connaissent pas, son FEN est envoyé aux tables de Lichess, sans compte. Elles donnent le verdict et la distance de la
  fin, dans l'onglet Analyse, et chaque coup selon son issue dans l'onglet Finales, avec les lignes principales de ses
  coups (voir [L'onglet Finales](#longlet-finales)). Un gain que la règle des 50 coups change en nulle, un « gain
  maudit » dans les mots des tables, se dit « gain, mais nulle par la règle des 50 coups ». Avec huit pièces et des
  pions face à face, elles donnent le verdict et les coups jusqu'à la prochaine prise, promotion ou mat. La vérification
  des finales d'un tournoi terminé leur demande quelques positions par partie, une fois autorisée pour cette
  vérification ou toujours (voir [Vérifier les finales avec les tables](#vérifier-les-finales-avec-les-tables)).
- **L'explorateur de Lichess**, dans l'onglet Arbre : pour chaque position, son FEN et le filtre choisi sont envoyés
  avec votre jeton ; il demande un compte associé. Rien de vos bases n'est envoyé.

Les réponses sont gardées dans votre profil : celles des tables pour toujours, celles du cloud pendant un mois. Quand
Lichess demande une pause (trop de requêtes en peu de temps), le compte à rebours s'affiche ; hors ligne, ce qui
fonctionne encore est indiqué.

## L'assistant
<!-- en: the-assistant d3ffeeba -->

L'assistant commente vos parties et répond à vos questions à leur sujet, sur votre machine. Il s'appuie sur ce
qu'établissent votre moteur, vos bases et les tables de finales, et le dit en mots ; quand rien ne l'établit, il le dit
aussi. Il écrit en anglais ou en français (en anglais pour les autres langues de l'interface).

### Son modèle
<!-- en: its-model 1e5f4544 -->

L'assistant a besoin de son modèle, *RookStudio commentary v11*, téléchargé une fois pour toutes depuis huggingface.co
(environ 2,7 Go sur le disque, et environ 3 Go de mémoire quand il est actif), vérifié à l'arrivée ; un téléchargement
coupé reprend où il en était. La première carte de l'onglet Questions, de *Commenter ce coup* et du bilan le propose ;
*Un fichier GGUF sur le disque…* prend un autre modèle, qui répond aux questions mais n'a pas appris les commentaires
de RookStudio (ceux-ci restent des commentaires types). Seul le téléchargement du modèle passe par Internet : vos
parties, vos questions et ses réponses restent sur la machine.

Il tourne dans un processus à part, sur le GPU quand il y en a un disponible (un commentaire en un quart de seconde
environ), sinon sur le processeur (environ 3 secondes). Il est chargé à la première question ou au premier
commentaire, et déchargé après un quart d'heure d'inactivité, ou avec *Décharger* (sur la page Accueil, dans
**Réglages**, ou dans Ctrl+K). Pendant qu'un tournoi utilise le GPU, il répond sur le processeur (*Prendre le GPU quand
même* si vous le souhaitez) ; un pilote graphique qui échoue l'envoie sur le processeur, et *Réessayer le GPU* réessaie.
*Réglages* > *Assistant* : son modèle, le GPU ou le processeur, les minutes avant qu'il soit déchargé (0 : gardé
jusqu'à *Décharger*).

Sans le modèle, tout le reste fonctionne : l'analyse, les chiffres du bilan, les commentaires types, l'arbre.

### Questions
<!-- en: questions e1e09fc4 -->

L'onglet Questions (Alt+5) prend une question sur la position ou la partie, tapée ou choisie parmi les suggestions :
pourquoi le dernier coup, quelle est la menace, le meilleur coup, qui a joué cette position, quelle est cette ouverture.
L'assistant sait expliquer un coup, donner le meilleur coup ou la menace, essayer un coup, en comparer deux ; donner
les parties de référence et les coups joués dans une base ; nommer l'ouverture ; dire ce que disent les tables de
finales. Chaque réponse montre ce sur quoi elle s'appuie (la recherche du moteur, l'arbre, les noms d'ouvertures, les
tables) et ses gestes : jouer le coup, montrer la ligne en aperçu, ouvrir la partie la plus forte, ajouter la réponse
à la notation. Une question au-delà de ce qu'il sait faire reçoit un « Je ne peux pas le dire » et ce qu'il peut
montrer à la place.

Le moteur de l'onglet Analyse répond pour lui, dans un processus à part (un thread, 300 000 nœuds par position) : les
questions ont besoin d'un moteur dans la bibliothèque.

### Les commentaires de l'assistant
<!-- en: comments-by-the-assistant 009c27cb -->

*Commenter ce coup* (Alt+C, ou Ctrl+K) écrit le commentaire de l'assistant sur le coup affiché, et *Commenter les
moments clés*, dans le bilan, un commentaire sur chaque moment clé. Ses commentaires sont affichés en gris bleu et en
italique, après une bulle ; au curseur, ce sur quoi chacun s'appuie : le moteur, les faits des positions, la base de la
théorie, le modèle ou un commentaire type. Sans le modèle, les commentaires sont des commentaires types, écrits à
partir des mêmes faits.

Un coup qui a déjà un commentaire (le vôtre, l'analyse de Lichess d'une partie, celui de l'annotateur d'une partie) le
garde tel quel : celui de l'assistant vient après lui, à part, dans un encadré de sa couleur sous son nom. Dans le PGN,
ce sont deux commentaires à la suite, celui de l'assistant marqué `[%rs assistant]` ; un autre programme lit deux
commentaires, et RookStudio redonne à chacun sa place. Ctrl+Z retire le commentaire de l'assistant. Un double clic le
corrige, et il devient le vôtre : sur un coup qui a déjà un commentaire de vous, le texte corrigé est ajouté après lui,
en un seul commentaire. Une réponse de l'onglet Questions ajoutée à la notation est aussi un commentaire de
l'assistant.

## Suites de tests
<!-- en: test-suites 2127eb6d -->

La page **Suites** fait passer une suite de tests EPD : des positions avec leur meilleur coup (`bm`), les coups à
éviter (`am`), ou, pour la Strategic Test Suite, les points de plusieurs coups (`c0 "f5=10, Be5+=2"`).

- **Suite** : un fichier EPD, ou un livre EPD de la bibliothèque. Les lignes sans position légale ou sans aucune de
  ces opérations sont écartées (leur nombre est affiché).
- **Moteurs** : autant de moteurs de la bibliothèque que vous voulez, avec leurs options ; *Hash* et *Threads* imposent
  une valeur à chacun (0 = celle de chaque moteur).
- **Temps**, **Nœuds** ou **Profondeur** par position. *Trouvé depuis (demi-coups)* : une recherche s'arrête dès
  qu'une solution est restée le premier coup du moteur pendant ce nombre de demi-coups de profondeur supplémentaires
  (0 = chaque recherche prend tout son temps).
- **Parallélisme automatique** : avec un temps, les cœurs physiques − 1 divisés par les threads des moteurs ; avec des
  nœuds ou une profondeur, tous les threads matériels. Quand **Réglages** › *Cœurs hors tournoi* choisit des cœurs, les
  moteurs de la suite s'y tiennent, et le compte est d'un par cœur choisi, ou par thread.

Une position est résolue quand le coup final du moteur est une solution : l'un des `bm`, aucun des `am`, ou, avec des
points seulement, le coup qui en a le plus. Son temps de résolution est le moment où le moteur s'est fixé sur ce coup.
La grille montre les positions face aux moteurs, ✓ avec le temps de résolution ou ✗ avec le coup joué, et les points
STS ; les totaux viennent en premier : positions résolues, leur temps moyen, et le score STS. Un passage terminé est
gardé dans `suites/` dans le profil ; *Comparer avec un passage enregistré…* ajoute les colonnes d'un passage
précédent de la même suite, pour comparer des versions d'un moteur. *Exporter en CSV…* écrit la grille.

## Nouveau tournoi
<!-- en: new-tournament 6d169de4 -->

**Tournois → Nouveau tournoi** ouvre la configuration : une carte de lignes repliées qui disent comment les parties
se jouent, les participants avec la bibliothèque de moteurs à côté, et un résumé en direct à droite (nombre de
parties, parties par moteur, durée estimée, ouvertures, réglages communs, handicaps de temps). La configuration du
dernier tournoi est gardée : tester de nouveau deux versions d'un moteur revient donc à choisir A et B, puis
**Lancer**.

Tout, sur la page, peut se faire au clavier : Tab et les flèches passent d'une ligne, d'une liste ou d'un bouton à
l'autre, Entrée ou Espace ouvre une ligne ou une liste, et les touches des
[participants et de la bibliothèque](#participants-et-bibliothèque) y fonctionnent. **Lancer** crée le tournoi et le
joue ; **Mettre en file d'attente** le garde pour plus tard (voir
[File d'attente et relance](#file-dattente-et-relance)).

### Le résumé et ses vérifications
<!-- en: the-summary-and-its-checks d0557940 -->

Le résumé donne la mémoire que peuvent prendre les tables de hachage : deux processus de moteur par partie jouée en
même temps, et les moteurs qui attendent leur partie suivante, chacun avec son `Hash`. Au-delà de la mémoire libre, il
avertit (le système va utiliser le swap), en nommant le moteur qui a le plus grand `Hash` ; au-delà de la mémoire
installée, le tournoi ne démarre pas. `--run` dit la même chose. Quand le budget de mémoire des **Réglages** laisse
jouer moins de parties à la fois que le parallélisme, le résumé dit combien (chaque partie prend le `Hash` de ses deux
moteurs et ce que leurs processus prennent en plus), et la ligne *Parallélisme* aussi ; de même pour les parties avec
un moteur qui utilise un GPU, face aux *GPU*. Il nomme aussi les moteurs dont le programme a changé depuis leur dernier
tournoi (une nouvelle compilation), avec *Ce qui a changé* quand la fiche du moteur liste de nouveaux défauts ou de
nouvelles options (voir [Programmes recompilés](#programmes-recompilés)).

Ce qui n'irait pas est dit avec le moteur, la ressource et la correction, un bouton sous la ligne (la palette de
commandes liste les mêmes corrections) :

- un programme ou un dossier de travail introuvable : *Ouvrir le moteur* (sa fiche dans la page Moteurs),
  *Localiser…* ; un livre d'ouvertures introuvable : *Localiser…* ;
-  un moteur dont les `Threads` propres (son réglage, sinon son défaut : certains moteurs prennent tous les cœurs)
  dépassent les threads dont dispose chaque partie avec les parties jouées à la fois (les cœurs physiques avec une
  pendule et plusieurs parties à la fois ; tous les threads matériels pour une partie seule, dont les deux moteurs
  réfléchissent chacun à leur tour), ou la moitié des threads matériels quand plusieurs parties se jouent à la fois :
  *Ramener Threads à N* règle l'option du moteur dans la bibliothèque, *Ouvrir le moteur*. Des `Threads` donnés par la
  configuration au-delà de ce qu'a la machine reçoivent *Ramener Threads* là où ils sont donnés (la case du
  participant, les réglages communs). Quand une partie à la fois les contiendrait, *Jouer une partie à la fois* met
  plutôt le parallélisme à 1, les moteurs gardant leurs threads. La liste des participants marque un tel moteur d'un
  *!*, les moteurs du match sont signalés en dessous ;
- une valeur d'option qu'un moteur refuse (hors de sa plage, pas l'un de ses choix, une option qu'il n'a plus) :
  fastchess ne l'envoie pas, et le moteur joue avec son défaut ;
- les tables Syzygy qu'utilise le tournoi : les dossiers de l'adjudication et ce que désigne le `SyzygyPath` de chaque
  moteur (plusieurs dossiers séparés par `;` sous Windows, `:` ailleurs). Pour les pièces utilisées (les *Pièces max*
  de l'adjudication, sinon les plus grandes tables trouvées), chaque fichier WDL (`.rtbw`) doit être là, et aucun
  fichier tronqué (un fichier Syzygy fait 16 octets de plus qu'un multiple de 64 ; les moteurs laissent de côté un
  fichier d'une autre taille, et certains s'arrêtent quand ils le rencontrent) : *Syzygy 6 pièces : 14 fichiers
  manquants dans D:\TB (KRPPvKR.rtbw…)*, *Adjudication jusqu'à 6 pièces, mais seulement des fichiers de 5 pièces*,
  *SyzygyPath de Alpha désigne un dossier sans fichier de tables*, avec *Ouvrir le dossier* et *Descendre à 5
  pièces* ; l'infobulle liste les fichiers. Ce sont des avertissements : l'adjudication et les moteurs se passent des
  fichiers manquants. Seule une adjudication sans dossier, ou dont les dossiers ne contiennent aucune table, arrête le
  tournoi à son lancement (fastchess la refuse) : *Localiser…* choisit un autre dossier. Les dossiers sont lus en
  arrière-plan, et de nouveau toutes les quelques secondes tant que le résumé est affiché.

Un lancement refusé nomme les mêmes problèmes, avec leurs corrections et *Ouvrir le journal*. Chaque problème a un
**?** qui ouvre son entrée dans [Dépannage](#dépannage).

### Profils et modèles
<!-- en: profiles-and-templates df08e65d -->

**Profils.** Les cinq premières lignes, *Format*, *Cadence*, *Ouvertures*, *Adjudication* et *Réglages des moteurs*,
sont chacune un profil nommé : sa liste en choisit un, la ligne à côté dit ce qu'il joue (« 40 coups en 15 min,
répété », « nulle 40/8/10 cp · TB 6 pièces » ; son infobulle donne la même chose telle que cutechess et fastchess
l'écrivent, `tc=40/900`, `-draw movenumber=40 movecount=8 score=10`), et ✎, ou un clic sur cette ligne, ouvre les
détails sur place, en dessous. Une modification faite pour ce tournoi seulement met un point à côté du profil, et sa
liste et ses détails proposent *Mettre à jour* (le profil prend la modification, pour chaque tournoi et chaque modèle
qui l'utilisent), *Revenir* et *Enregistrer comme profil…* (sous un nouveau nom). Le programme est livré avec des
préréglages :

- cadences : 10+0.1 et 60+0.6 (les tests courts et longs de fishtest), 2+1, 40/4, 40/15 et 40/20 (40 coups en 4, 15 ou
  20 minutes, répété, comme les jouent les listes de classement), et 200k nœuds par coup ;
- formats : SPRT gain [0, 3] et non-régression [-5, 0], un match de 1000 parties, un toutes rondes, un gauntlet, un
  suisse de 9 rondes, un KO et un match par équipes ;
- adjudications : aucune, une standard (nulle à partir du coup 40 après 8 coups à moins de 10 cp, défaite après
  3 coups à 600 cp) et la même avec les tables jusqu'à 6 pièces ;
- réglages des moteurs : ceux de chaque moteur, ou Hash 16, 64 ou 256 Mo avec 1 thread et les livres propres des
  moteurs désactivés ;
- ouvertures : pas de livre, ou les 960 positions du Chess960.

Un profil à vous enregistré sous le nom d'un préréglage prend sa place ; le supprimer (depuis sa liste, après
confirmation) fait revenir le préréglage, et les configurations et modèles qui l'utilisaient gardent ses valeurs. Les
profils sont gardés dans `profiles.json`, dans le dossier du profil, et la palette de commandes (Ctrl+K) les liste :
en choisir un l'applique à la configuration. La palette ouvre aussi chaque ligne de la configuration par son titre, et
charge ou enregistre des modèles. Les dossiers Syzygy ne sont dans aucun profil : ils appartiennent à cet ordinateur,
et l'adjudication et les moteurs les partagent. Les lignes *Parallélisme* et *PGN et divers* contiennent ce qui
n'appartient qu'à ce tournoi.

**Modèle** et **Nom**, à côté de *Lancer* : un modèle est la configuration entière, un profil pour chaque section plus
ce qu'aucun profil ne contient (le nom, les participants, le parallélisme, les fichiers PGN, la diffusion). Le menu en
charge un ou enregistre la configuration comme modèle (*Enregistrer le réglage comme modèle…*, qui demande avant de
remplacer un modèle du même nom), et la palette de commandes les charge aussi. Une section qui suivait son profil
quand le modèle a été enregistré suit ce profil, si bien que mettre à jour un profil met à jour chaque modèle qui
l'utilise ; une section modifiée pour ce tournoi garde ses propres valeurs. Les modèles enregistrés par des versions
précédentes se chargent tels qu'ils étaient, et leurs sections prennent les profils auxquels elles correspondent. Un
nom vide est formé à partir des moteurs.

### Format
<!-- en: format 29a36e7c -->

L'infobulle de chaque format dit ce qu'il est.

-  *Match* : deux moteurs, A (le moteur testé ; chaque statistique est donnée de son point de vue) et B (la référence).
  Un nombre fixe de parties, jusqu'à ce que vous l'arrêtiez, ou un SPRT : elo0, elo1, alpha, beta, modèle (`normalized`
  utilise des bornes en nElo comme fishtest et OpenBench, `logistic` l'Elo classique, `bayesian` le BayesElo) et un
  nombre maximum de parties facultatif. Les profils SPRT gain et non-régression donnent les bornes habituelles, et la
  ligne sous les bornes dit combien de parties le test devrait durer. *Calculateur…* trace, comme le calculateur SPRT de
  fishtest, la probabilité que H1 soit acceptée et le nombre de parties attendu en fonction de la vraie différence
  d'Elo, à partir d'un taux de nulles attendu et du biais RMS des ouvertures ; *Utiliser ces bornes* recopie dans la
  configuration les bornes qui lui ont été données. *Biais Elo* (0 par défaut) est ajouté aux deux bornes, pour tester
  contre une version qu'on sait plus forte ou plus faible d'autant : [0, 3] avec un biais de 5 donne le SPRT [5, 8], que
  le résumé, la vue d'ensemble et le mode sans interface écrivent `SPRT [0, 3] + 5` ; le calculateur et la ligne sous
  les bornes en tiennent compte. *Parties min.* (0, aucune, par défaut) retient la décision tant que ce nombre de
  parties n'est pas joué, le LLR étant toujours calculé et affiché, pour protéger un test court d'un arrêt précoce dû à
  la chance : un LLR au-delà d'une borne avant ce moment est signalé sous la barre du LLR et le match continue ; une
  fois les parties jouées, la première paire qui se termine avec le LLR au-delà d'une borne termine le match. Un maximum
  de parties inférieur au minimum termine le match sans décision. C'est la façon la plus rapide de comparer deux
  versions d'un moteur, et il n'en faut pas plus.
  *Couleurs* (*Alternées* par défaut) dit qui a les Blancs : A et B à tour de rôle, ou *A toujours avec les Blancs* ou
  *B toujours avec les Blancs*, comme `-noswap` (et `-reverse`) de fastchess, pour les parties à handicap où le moteur
  le plus fort doit toujours avoir le camp handicapé, ou une ouverture essayée d'un seul côté. Les parties vont toujours
  par paires, toutes deux avec les mêmes couleurs, mais chaque partie a sa propre ouverture, la suivante du livre (comme
  `-games 1` de fastchess) : les paires et leurs statistiques restent, le score inclut l'avantage des Blancs, et le
  biais RMS, qu'inverser les couleurs annule, n'est pas affiché. Le résumé et l'en-tête du match l'indiquent.
- *Toutes rondes* : chaque moteur joue contre chacun des autres, *Cycles* fois, chaque fois deux parties avec les
  couleurs inversées (ce que cutechess appelle des rondes, de 2 parties par rencontre). Les rondes suivent les tables
  de Berger, si bien que chaque moteur joue une fois par ronde.
- *Gauntlet* : les premiers *Moteurs testés* (les têtes de série) jouent contre tous les autres, les autres ne jouent
  pas entre eux.
- *Suisse* : un nombre de *Rondes*. Chaque ronde est de deux parties, couleurs inversées, contre un moteur au score
  proche ; personne ne rencontre deux fois le même adversaire quand on peut l'éviter. Avec un nombre impair de
  moteurs, le moteur le moins bien classé qui n'a pas encore été exempt l'est, ce qui vaut un point.
- *KO* : les moteurs sont têtes de série dans l'ordre de leur liste, les meilleures têtes de série sont exemptes du
  premier tour quand le nombre de participants n'est pas une puissance de deux, et les deux premières têtes de série
  ne peuvent se rencontrer qu'en finale. Un match est de *Paires de parties par match* paires de parties ; un match à
  égalité reçoit une paire de plus à la fois, jusqu'à dix, après quoi la meilleure tête de série se qualifie.
- *Match par équipes* : deux équipes de moteurs, pour comparer une famille de moteurs, ou un ensemble de versions, à
  une autre dans son ensemble. *Appariements* : *Tous contre tous*, chaque moteur d'une équipe contre chaque moteur de
  l'autre équipe, un adversaire par ronde (un système Scheveningen ; les équipes peuvent être de tailles
  différentes), ou *Échiquier par échiquier*, le premier moteur de chaque équipe contre le premier de l'autre, le
  deuxième contre le deuxième et ainsi de suite (équipes de même taille). Chaque appariement est joué *Cycles* fois,
  chaque fois deux parties sur la même ouverture, couleurs inversées ; les couleurs de la première partie alternent
  d'un échiquier à l'autre et d'un cycle au suivant. *Équipe A* et *Équipe B* nomment les équipes (« Équipe A » et
  « Équipe B » sans nom) ; à côté, combien de moteurs chacune compte. Les équipes se font dans la liste des
  participants : la moitié haute de la liste est l'équipe A, la moitié basse l'équipe B (l'équipe A a le moteur en
  plus), jusqu'à ce que des moteurs soient mis dans une équipe.

### Participants et bibliothèque
<!-- en: participants-and-the-library a7ef2e55 -->

**Participants**, avec la **Bibliothèque** à côté (en dessous dans une fenêtre étroite). Chaque participant est une
ligne : sa place (une étoile pour les têtes de série d'un gauntlet), son nom, son Elo de référence, ce qu'il joue
autrement que les réglages communs (« Hash 512 Mo · 80 % du temps ») et ⋯, mis en évidence quand il a des réglages
propres. ⋯, un clic droit, ou la touche Menu les ouvre : son propre `Hash`, ses `Threads`, des nœuds ou une profondeur
fixes, un handicap de temps (un pourcentage de la cadence, pour une pendule), son propre *Livre*, *Ce moteur une fois
de plus, avec un autre livre*, les déplacements et *Retirer*. L'ordre de la liste est celui des têtes de série : faites
glisser les participants pour changer leur ordre (têtes de série en premier), ou appuyez sur Ctrl+Haut ou Ctrl+Bas
pour les envoyer tout en haut ou tout en bas, Alt+Haut ou Alt+Bas pour les déplacer d'une place. Un clic avec Ctrl ou
Maj en sélectionne plusieurs ; Suppr (ou *Retirer*) les retire.

Dans un match par équipes, la place est l'équipe et l'échiquier, A1, A2… pour l'équipe A, B1, B2… pour l'équipe B,
dans l'ordre de la liste (échiquier par échiquier, A1 joue B1). Le menu ⋯ met le participant dans une équipe ;
*Équipe A* et *Équipe B* sous la liste mettent les participants sélectionnés dans l'une d'elles, et *Moitiés* refait
les équipes à partir des moitiés de la liste (la palette de commandes propose la même chose). Un moteur ajouté une
fois les équipes choisies rejoint la plus petite. Le résumé dit combien de moteurs compte chaque équipe, et un
lancement est refusé, avec la raison, quand une équipe est vide ou, échiquier par échiquier, quand les équipes sont de
tailles différentes.

La bibliothèque liste les moteurs actifs avec leur Elo de référence, triés par nom ou par Elo (clique sur la
colonne), un `!` sur ceux qui ont un problème (programme manquant ou recompilé, dernière vérification en échec :
l'infobulle dit lequel) et un ✓ sur ceux qui jouent déjà. Le filtre cherche dans les noms, les noms que les moteurs
annoncent, leurs auteurs, programmes, notes et groupes (Ctrl+F lui donne le clavier ; Entrée dans le filtre ajoute
les moteurs sélectionnés, ou le premier affiché) ; une puce par groupe ne montre que ce groupe, et *Ajouter tous ceux
affichés* ajoute le groupe entier. Double-cliquez sur un moteur, ou sélectionnez-en plusieurs avec Ctrl ou Maj
(Ctrl+A : tous ceux affichés) et appuyez sur Entrée, pour les ajouter ; ou faites-les glisser à une place parmi les
participants. *Suggérer…* sélectionne les N moteurs actifs qui fonctionnent et dont l'Elo de référence est le plus
proche de celui du premier participant (le moteur testé d'un gauntlet), à 150 au plus par défaut ; Entrée les ajoute.
Pour un match, la bibliothèque remplit A, puis B (B est remplacé quand les deux sont choisis), et un moteur glissé sur
A ou B prend sa place.

### Livres propres des participants
<!-- en: participants-own-books 580e52cc -->

*Livre* : un livre d'ouvertures propre au participant, comme `book=`/`bookdepth=` de Cute Chess : un livre Polyglot
(`.bin`) ou PGN de la page Livres et la profondeur jusqu'à laquelle il est suivi, en demi-coups depuis le début de la
partie, ouverture du tournoi comprise (*tout* : tant que le livre a un coup ; pour un livre PGN, les 40 premiers
demi-coups de ses parties). Un livre PGN est d'abord transformé en livre Polyglot : les coups de chaque partie jusqu'à
cette profondeur, chaque coup pondéré par le nombre de parties qui le jouent ; les parties avec un coup illégal sont
écartées et comptées. Cela se fait en arrière-plan dès que le livre est choisi (progression sur le bouton *Livre*, dans
sa fenêtre et dans le résumé), et le résultat est gardé dans le dossier `book-cache` du profil jusqu'à ce que le fichier
ou la profondeur change ; un lancement qui arrive avant la fin l'attend. Un livre qui ne peut pas être préparé montre
pourquoi dans sa fenêtre, avec *Réessayer* ; chaque lancement réessaie aussi. Un tournoi joue à partir du livre préparé
quand il a été lancé ou repris, même si le fichier PGN change entre-temps.

Tant que la position est dans ce livre, le participant joue aussitôt le coup du livre, choisi selon les poids du
livre tels que les règle le *Hasard* des ouvertures (aussi dans la fenêtre *Livre*, le même pour tous les livres du
tournoi : voir [Ouvertures](#ouvertures)) ; puis son moteur prend le relais. Les ouvertures du tournoi, s'il y en a,
sont jouées d'abord, par chaque moteur ; les livres EPD ne donnent que celles-là et sont grisés dans la liste. Pour
comparer des livres avec un moteur, choisissez *Ce moteur une fois de plus, avec un autre livre* dans son menu ⋯ :
chaque copie joue sous le nom `<engine> (<book>)`, si bien que ses résultats et son classement restent à part. Dans un
match, les boutons *Livre* sont à côté de A et de B, et un moteur peut jouer contre lui-même avec deux livres. Les coups
de livre sont marqués `{book}` dans le PGN ; survoler un nom dans le classement montre son livre. Les moteurs WinBoard
peuvent en avoir un aussi.

### Réglages des moteurs
<!-- en: engine-settings 7a93d075 -->

*Hash* et *Threads* imposés à chaque moteur, pour un match aussi (0 = ceux de chaque moteur ; ceux d'un participant,
depuis son menu ⋯, passent en premier) ; *Tables Syzygy pour les moteurs* donne les dossiers des tables (les mêmes que
ceux de l'adjudication) à chaque moteur qui a une option `SyzygyPath`, et *Livres propres des moteurs désactivés*
règle `OwnBook` à false là où elle existe, pour que chaque partie soit jouée à partir des ouvertures du tournoi. Les
deux sont désactivés par défaut.

### Cadence
<!-- en: time-control 672cb041 -->

Temps de base et incrément en secondes, nombre de coups par période facultatif, et une marge avant qu'une partie soit
perdue au temps ; un temps fixe par coup (`go movetime`, avec la même marge) ; un nombre fixe de nœuds par coup ; ou
une profondeur fixe en demi-coups (`go depth`), avec laquelle aucun moteur ne peut perdre au temps.

### Parallélisme
<!-- en: concurrency 2a1855c3 -->

Le nombre de parties jouées en même temps. En mode automatique, il est mesuré au démarrage :

- nœuds ou profondeur fixes : une partie par thread matériel, puisque l'Hyper-Threading ne change pas les coups joués ;
- avec une pendule : les cœurs physiques − 1, pour que les moteurs ne se ralentissent pas les uns les autres.

*Cœurs* choisit les processeurs que les moteurs peuvent utiliser : *Tous les cœurs* (par défaut), *Cœurs P* ou *Cœurs E*
sur une machine qui a les deux (Intel depuis sa 12ᵉ génération, Apple silicon, les cœurs big et LITTLE d'ARM), ou
*Choisis…* : une liste comme l'écrit `taskset -c` (`0-7,16-23`), avec une carte des cœurs groupés par le cache qu'ils
partagent, où un clic prend ou retire un cœur et le nom d'un groupe choisit ce groupe seul (la moitié d'un processeur
X3D qui a le grand cache, en un clic). Le processus du tournoi s'y tient, et les moteurs qu'il lance aussi. Sur macOS,
qui ne garde aucun programme sur des cœurs donnés, *Cœurs E* fait tourner les moteurs en arrière-plan, comme
`taskpolicy -b` : moins de chaleur et plus d'autonomie, plus lents quand le Mac est occupé ; il n'y a ni *Cœurs P* ni
*Choisis…*. Sur une partie des cœurs, le nombre automatique est d'une partie par cœur choisi avec une pendule, d'une par
thread choisi à nœuds ou profondeur fixes, et le champ s'arrête aux threads choisis. Un tournoi garde son choix, que
montrent sa ligne dans les listes et son en-tête : repris sur un ordinateur qui ne peut pas le suivre (des cœurs P sur
une machine qui n'a qu'une sorte de cœur, un processeur qui lui manque), il joue sur tous les cœurs et le dit sur son
en-tête et dans son journal. Un tournoi sur une machine des **Réglages** n'a pas de *Cœurs*.

La ligne et le texte sous le champ disent quelle règle a choisi le nombre. *Affinité CPU* (désactivée par défaut ; pas
sur macOS, qui n'en a pas) attache chaque partie à un processeur, parmi les cœurs choisis, partagé par ses deux moteurs
puisqu'ils ne réfléchissent jamais en même temps. fastchess ne la prend en charge que pour les moteurs à un seul thread,
elle est donc désactivée automatiquement quand un moteur a `Threads` > 1. Un avertissement apparaît quand parallélisme ×
threads dépasse les threads matériels (ou, avec une pendule et plusieurs parties à la fois, les cœurs physiques). Une
partie seule peut utiliser tous les threads matériels : ses deux moteurs réfléchissent chacun à leur tour et ne
ralentissent aucune autre partie, si bien que la ligne sous le champ dit seulement qu'au-delà des cœurs physiques,
l'hyperthreading n'ajoute que peu de vitesse. *Jouer sur* choisit la machine sur laquelle le tournoi joue (voir [Un
tournoi sur une machine](#un-tournoi-sur-une-machine)).
### Ouvertures
<!-- en: openings 0592eef6 -->

Un livre EPD, PGN ou Polyglot (`.bin`) (une suite d'ouvertures), l'ordre aléatoire ou séquentiel, le nombre de
demi-coups gardés d'un livre PGN, l'indice de départ et la graine aléatoire (0 = un nouvel ordre pour chaque tournoi).
Chaque ouverture est jouée deux fois, couleurs inversées (dans un match dont les *Couleurs* sont fixées, chaque partie
depuis sa propre ouverture).

Un livre Polyglot est suivi depuis la position initiale jusqu'à une profondeur (8 demi-coups sauf réglage contraire), en
laissant de côté les coups qui pèsent moins d'un dixième du meilleur de leur position ; ses lignes (une pour chaque
position atteinte, la première qui l'atteint) sont écrites une fois dans `<book>-<N>plies.pgn` dans le dossier du
tournoi et jouées comme un livre PGN : chaque partie part de la position initiale, et son PGN contient les coups du
livre, marqués `{book}`. En ordre aléatoire, elles sont écrites dans l'ordre où elles sont tirées, chacune une fois :
une ligne vient d'autant plus tôt qu'elle est probable, selon les poids de ses coups, si bien qu'un tournoi qui ne joue
qu'une partie du livre joue d'abord ses lignes principales ; la même graine reproduit le même ordre. En ordre
séquentiel, elles gardent l'ordre du livre. Un tournoi commencé par une version antérieure, qui écrivait les positions
atteintes dans `<book>-<N>plies.epd`, continue de jouer depuis ces positions. *Hasard*
(−100 à 100, 0 par défaut) dit comment comptent les poids, comme Polyglot et Cute Chess choisissent un coup de livre : 0
les poids tels quels, −100 le meilleur coup de chaque position seulement (une seule ligne, à moins que plusieurs
partagent le meilleur poids), 100 tous les coups à égalité (les coups rares reviennent) ; entre les deux, −50 élève les
poids au carré et 50 prend leurs racines carrées. Il choisit aussi les coups des livres propres des participants, et est
affiché pour eux même avec un livre EPD ou PGN ; le résumé l'indique, et la ligne sous les copies du classement donne le
livre avec sa profondeur et, pour un livre Polyglot, ce hasard.

*Variantes comme lignes à part entière* (un livre PGN ; désactivé par défaut) fait aussi de chaque variante de ses
parties une ouverture : les coups qui la précèdent, puis les siens jusqu'à sa fin, après la ligne principale de la
partie, variantes imbriquées comprises ; une ligne que les demi-coups ramènent à une autre déjà donnée par sa partie ne
vient qu'une fois. Sans cela, seule la ligne principale de chaque partie est jouée, et le résumé dit combien de
variantes ne sont pas jouées, avec *Jouer ses variantes*. Les lignes sont écrites une fois dans `<book>-lines.pgn`
dans le dossier du tournoi, coupées aux demi-coups, et jouées comme n'importe quel livre PGN, que la ligne sous le
classement nomme avec ses variantes. Pour essayer plusieurs coups dans une position, écrivez-les comme variantes d'une
seule partie (`12...Qc7 (12...d6) (12...d5) (12...f6) (12...O-O)`), décochez *Ordre aléatoire*, et chacun est joué
aussi souvent que les autres, dans l'ordre du livre, deux fois chacun avec les couleurs inversées ; l'onglet
*Ouvertures* donne ensuite les résultats de chacun. Les livres PGN propres aux participants comptent eux aussi
les coups de leurs variantes, comme ceux de leurs parties (chaque coup une fois par partie) ; la case leur est
montrée même sans livre PGN.

Dans un toutes rondes, un gauntlet, un suisse ou un match par équipes, *La même ouverture pour toutes les paires d'une
ronde* donne la même ouverture à chaque paire de parties d'une ronde (échiquier par échiquier, un cycle est une ronde :
chaque échiquier joue la même ouverture), la suivante du livre pour chaque ronde, pour qu'aucun moteur n'ait des
ouvertures plus faciles que les autres de sa ronde (un moteur ajouté plus tard rattrape son retard dans des rondes à
lui, chacune avec son ouverture).

*Signaler les ouvertures déséquilibrées* (désactivé par défaut) montre, au fil des parties, les ouvertures qui décident
la partie à elles seules : une partie est signalée quand elle se termine si les deux moteurs ont vu le même camp en
avance d'au moins le score réglé (200 cp par défaut) à chacun de leurs premiers coups après le livre (4 par défaut ; les
coups du livre propre d'un participant comptent comme coups de livre). Il lit les scores des moteurs, si bien qu'un
moteur qui n'en donne pas ne signale rien ; les résultats ne sont pas changés. L'onglet *Parties* filtre ces parties
(*Ouverture déséquilibrée*), l'onglet *Ouvertures* marque leurs ouvertures d'un `!` et les compte, et la vue d'ensemble
compte les parties. *Rejouer la paire depuis une autre ouverture* annule une telle paire une fois ses deux parties
jouées (elles restent dans les fichiers PGN et le journal, comme toute partie annulée) et la rejoue depuis une ouverture
de la fin du livre (dans l'ordre de jeu du livre), que le tournoi aurait jouée en dernier, pour que les ouvertures des
paires à venir ne bougent pas ; au plus trois fois pour une paire, après quoi la paire compte, signalée. La console et
la vue d'ensemble disent combien d'ouvertures ont été remplacées.

### Chess960
<!-- en: chess960 515f3f2d -->

Fischer random, dans les ouvertures : sans livre, les 960 positions de départ en ordre aléatoire (écrites une fois dans
`chess960.epd` dans le dossier des tournois) ; avec un livre, ses positions. Chaque moteur doit jouer le Chess960 : les
moteurs UCI avec l'option `UCI_Chess960`, les moteurs WinBoard avec la variante `fischerandom`. Le résumé nomme ceux
qui ne le jouent pas, et un tel tournoi ne démarre pas.

### Adjudication
<!-- en: adjudication a18dca1e -->

Nulle (à partir d'un numéro de coup, pendant N coups consécutifs, sous un score), abandon (N coups consécutifs
au-dessus d'un score, avec l'accord des deux moteurs si l'on veut), un nombre maximum de coups, et les tables Syzygy.

### PGN et divers
<!-- en: pgn-and-misc ddcc7fe4 -->

- Nom de l'événement : son infobulle nomme les deux fichiers PGN dans lesquels chaque partie est écrite.
- *Ajouter aussi chaque partie à* : un fichier PGN à vous auquel chaque tournoi ajoute ses parties, comme `-pgnout` de
  cutechess (jamais écrasé, dans le style de commentaires ChessBase / Lichess ou cutechess), dans l'ordre du
  calendrier : les deux parties d'une ouverture côte à côte, les rondes dans l'ordre, quel que soit l'ordre dans lequel
  elles se terminent. Une partie y attend que celles qui la précèdent soient écrites ; une reprise continue ; quand le
  fichier ne peut pas être écrit (verrouillé, déplacé), les parties attendent et le tournoi continue, avec un
  avertissement dans la vue d'ensemble. Un plantage ou une coupure de courant pendant l'ajout de parties ne les écrit
  jamais deux fois : la reprise vérifie le fichier et complète une écriture interrompue, et n'en retire jamais rien.
- Champs en plus dans les commentaires des coups (nodes, seldepth, nps, pv, tbhits, `wdl=W/D/L` pour les moteurs qui
  le donnent, et le temps de décision `dt=` : le moment où le moteur s'est fixé sur le coup qu'il a joué), activés par
  défaut puisque les graphiques de l'onglet *Parties* les lisent (pv rend le PGN nettement plus gros). Tous décochés,
  le commentaire d'un coup ne garde que son évaluation, sa profondeur et son temps.
- *Relancer un moteur qui plante*, et *Arrêter le tournoi quand un moteur ne démarre pas* (désactivé par défaut : voir
  [Un moteur qui ne démarre pas](#un-moteur-qui-ne-démarre-pas)).
- Garder le journal moteur de chaque partie (il est toujours gardé pour les parties qui finissent mal).
- *Vérifier les PV de mat* : la PV d'un score de mat doit avoir la bonne longueur et finir par un mat. Chaque PV est
  vérifiée pour les coups illégaux, les coups après la fin de la partie et un meilleur coup qui n'est pas son premier
  coup ; les coups avec une PV fausse sont marqués dans l'onglet Parties et écrits dans le journal.

### Conseils pour les réglages
<!-- en: tips-for-the-settings bdbfc7b7 -->

- **Comparer deux versions d'un moteur** : un SPRT, gain [0, 3] pour une modification censée gagner, non-régression
  [-5, 0] pour une simplification ou un nettoyage. Une cadence courte (10+0.1) d'abord, puis une longue (60+0.6) pour
  ce qui passe. Utilisez un livre de positions équilibrées, pas la position de départ : sinon chaque partie serait l'une
  d'une poignée d'ouvertures.
- **Parallélisme** : laissez-le automatique. Avec une pendule, plus de parties que de cœurs physiques moins un font que
  les moteurs se ralentissent les uns les autres, et les résultats dérivent ; avec des nœuds ou une profondeur par
  coup, chaque thread matériel peut jouer.
- **Threads** : 1 par moteur pour tester ; beaucoup de parties d'un thread chacune donnent plus de résultats par heure
  que peu de parties de beaucoup de threads. Donnez à chaque moteur les mêmes `Threads` et `Hash` dans *Réglages des
  moteurs*. Pour voir comment deux moteurs jouent une position avec toute la machine, donnez-leur tous les threads
  matériels et mettez le *Parallélisme* à 1 : ils ne réfléchissent jamais sur le temps de l'adversaire, donc chacun à
  son tour.
- **Hash** : assez pour la cadence (16 à 64 Mo en 10+0.1, 256 Mo en 40/15 et plus long) ; le résumé dit quand le hash
  des parties ne tient plus dans la mémoire.
- **Adjudication** : le profil standard fait gagner du temps dans les longs tournois sans beaucoup changer les
  résultats ; laissez-la désactivée pour tester les finales d'un moteur, ou utilisez les tables.
- **Ouvertures** : l'ordre aléatoire avec une graine fixe permet de rejouer un test à l'identique ; *La même ouverture
  pour toutes les paires d'une ronde* est plus équitable dans un toutes rondes avec peu de cycles.
- **Plusieurs tournois** : donnez à celui qui compte le plus un poids plus grand plutôt que de mettre les autres en
  pause (voir [Plusieurs tournois à la fois](#plusieurs-tournois-à-la-fois)).

## Un tournoi en cours
<!-- en: running-a-tournament 9bcba803 -->

Un tournoi en cours ou ouvert a un espace de travail avec un en-tête (nom, progression, *Pause*, *Arrêter*,
*Cloner*, *Dossier*, *Disposition*) et des panneaux, montrés par défaut sous forme d'onglets :

| Onglet | Ce qu'il montre |
|---|---|
| Vue d'ensemble | Les résultats jusqu'ici et les statistiques, les graphiques, la liste de contrôle avant envoi |
| Classement | Le classement sous forme de tableau ou de tableau croisé, les adversaires d'un moteur, les copies pour un forum |
| Équipes | Un match par équipes : le score des équipes et le tableau croisé des deux équipes |
| Tableau | Un KO : le tableau, tour par tour |
| Calendrier | Chaque paire de parties, et les modifications du tournoi |
| Diffusion | Les fichiers en direct, le serveur TLCS, la page web et lichess |
| Direct | Les parties en cours |
| Parties | Les parties terminées, leurs filtres, leur rejeu et leur export |
| Ouvertures | Les résultats par position de départ |

### Vue d'ensemble
<!-- en: overview 4199cd3c -->

**Un match** : l'Elo et le nElo avec leur intervalle de confiance à 95 %, la LOS, le score, les comptes pentanomiaux,
les bornes du SPRT et le LLR. *Statistiques* (replié) donne les chiffres de fishtest à partir des parties et à partir
des paires : score, Elo, nElo et BayesElo avec DrawElo, écart type par partie, LLR des deux, le rapport de variance des
paires aux parties seules, le biais RMS des ouvertures, les sortes de paires équilibrées et les paires gagnées sur
perdues, que *Copier* inclut. Puis les graphiques : Elo et LLR au fil du temps, longueurs des parties, façons dont les
parties se sont terminées, et *Recherche par moteur*.

**Un tournoi** : le classement (avec *TF*, les pertes au temps de chaque moteur, en orange dès qu'il y en a une ; un *!*
à côté d'un moteur qui a planté ou joué un coup illégal), l'Elo de chaque moteur avec son intervalle à 95 % en graphique
en dessous, puis *Recherche par moteur*, la progression par cycle ou par ronde, les parties par heure et le temps
restant, les derniers résultats.

*Recherche par moteur* donne la moyenne de chaque moteur sur les coups qu'il a cherchés, hors coups du livre :
profondeur, NPS, temps par coup, temps de décision et utilisation du processeur ; un clic sur une colonne trie les
moteurs selon elle. À côté de ses NPS, ×4 dit que le moteur cherche avec 4 threads : il compte plus de nœuds que sur un
seul sans être plus rapide pour autant, donc compare ses NPS à ceux des moteurs qui en ont autant. Les NPS demandent des
moteurs qui les donnent, et *nps* dans *PGN et divers* pour être relus à une reprise.

Les deux comptent les parties issues d'ouvertures déséquilibrées, et les ouvertures remplacées, quand la
configuration les cherche, avec *Afficher* pour ces parties. Un tournoi terminé ajoute une *Liste de contrôle avant
envoi* : toutes les parties jouées, chaque paire avec les deux couleurs, pas de parties en double, pas de plantages,
de pertes au temps ni de coups illégaux (avec des boutons qui ouvrent ces parties), le hash de chaque moteur (montré,
pas jugé), ponder désactivé, le livre d'ouvertures, les tables.

### Classement
<!-- en: standings 5f5e0950 -->

Points, parties, pertes au temps (*TF*), victoires/nulles/défaites, classements avec leur intervalle de confiance,
Sonneborn-Berger (Buchholz pour un suisse), exempts. *Tableau* les liste un moteur par ligne ; *Tableau croisé* (toutes
rondes, jusqu'à 200 moteurs) montre chaque appariement. *Ordre :* aux points, au score % ou dans l'ordre de départ
(qui garde en place les colonnes du tableau croisé d'un gauntlet). Un clic sur un moteur liste ses adversaires en
dessous : parties, avec les Blancs, avec les Noirs, + = −, points et %, avec les paires dont une seule partie a été
jouée marquées ; un gauntlet s'ouvre avec son moteur testé sélectionné.

*Copier* en texte, ou en BBCode pour un message de forum (avec une ligne qui donne le format, la cadence, les parties
et le livre), et dans un gauntlet *Tableau du gauntlet en texte* ou *En BBCode, pour un forum* (le moteur testé, puis
ses adversaires selon leurs propres points, chacun avec ses points, %, Elo ±, victoires-défaites-nulles) ; *Exporter
en HTML…*. Tous ont *TF* comme le classement du mode sans interface, suivent l'ordre choisi, et finissent par une
ligne qui donne les parties jouées sur celles prévues, le taux de nulles, la cadence, le livre (avec les demi-coups
gardés d'un livre PGN ; pour un livre Polyglot, sa profondeur et la façon dont ses coups ont été choisis, par exemple
`book:Perfect2023.bin (8
plies, moves by weight)`) et l'événement. Les copies signent ensuite avec *RookStudio* et sa version, et le tableau
du gauntlet est tracé avec des = plutôt que des -, pour qu'un tableau posté sur un forum se distingue de ceux des
autres programmes.

### Équipes
<!-- en: teams 8c845645 -->

Un match par équipes seulement, dans l'onglet *Classement* (où il s'ouvre) et en haut de la *Vue d'ensemble* : le
score des équipes, « Lynx 17½ – 18½ Otter », avec les parties jouées, le score % de l'équipe A, la différence d'Elo
que ce score représente avec son intervalle à 95 % et la LOS, comptés sur les paires de parties comme le sont les
statistiques d'un match (pentanomial) ; puis les moteurs de chaque équipe avec leurs parties, points, %, classement
et les points que chacun a marqués contre chaque moteur de l'autre équipe (B1, B2… en colonnes, le nom au curseur) :
le tableau croisé des deux équipes. *Tableau* et *Tableau croisé* montrent les moteurs comme dans tout tournoi.
*Copier* et *Exporter en HTML…* donnent les scores des équipes et les moteurs des deux équipes les uns contre les
autres, avec la ligne en dessous.

### Tableau et calendrier
<!-- en: bracket-and-schedule fe207ac0 -->

*Tableau*, un KO seulement : le tableau, tour par tour, avec le score de chaque match. *Calendrier* : chaque paire de
parties par cycle ou par ronde, avec son état et l'ouverture qu'elle joue (une fois commencée, ou une fois sa ronde
commencée quand la ronde en partage une), et les modifications du tournoi (voir
[Modifier un tournoi en cours](#modifier-un-tournoi-en-cours)).

### Direct
<!-- en: live 59d5ab65 -->

Les parties en cours, en mosaïque d'échiquiers ou en une partie mise en avant avec les pendules, la recherche en cours
de chaque moteur (profondeur, score, nœuds, nps, PV en SAN), la liste des coups et le graphe de la partie (voir
[Le graphe de la partie](#le-graphe-de-la-partie)) : les évaluations des deux moteurs, et dans ses onglets leurs
chances de gain, le temps par coup avec le temps de décision, la profondeur avec la seldepth, les nœuds, la vitesse,
les accès aux tables, leur écart, ou combien de demi-coups une PV reprend de ce que la PV de l'autre moteur avait
prévu. Les parts de victoire, de nulle et de défaite (`UCI_ShowWDL`, activé pour les moteurs qui l'ont quand ils sont
ajoutés) suivent chaque ligne de recherche ; l'onglet *G/N/P* les dessine en bandes, les victoires des Blancs en bas.

Quand la place le permet (une partie mise en avant, un grand panneau), chaque moteur a sa carte : son logo aussi haut
que son nom et sa pendule (quand les logos sont activés, voir [Apparence](#apparence)), ce qu'il fait (il réfléchit, ou
le coup qu'il a joué), sa recherche chiffre par chiffre (profondeur et seldepth, score, nœuds, vitesse, les accès aux
tables et le remplissage du hash quand le moteur les envoie, le temps passé sur le coup jusque-là) et toute sa PV ; le
moteur qui attend montre ce qu'il disait au moment de jouer, avec l'instant où il s'est décidé. À côté de la mosaïque,
le panneau garde une ligne de chiffres et les 12 premiers demi-coups de la PV. *Score du camp au trait* | *Score des
Blancs*, à droite de l'onglet, choisit le côté de tous ses scores : celui du camp au trait, comme fastchess les écrit
dans le PGN, ou celui des Blancs ; la barre d'évaluation et le grand écran sont toujours du côté des Blancs.

Au-dessus des coups : l'ouverture, le code ECO et le nom de la position la plus avancée de la partie que la table des
ouvertures nommées connaît (coups du livre et des moteurs confondus, si bien qu'une transposition après le livre est
nommée aussi), avec le dernier coup du livre ; et dès que les tables Syzygy du tournoi (celles de son adjudication,
sinon celles données aux moteurs) connaissent la position affichée, leur verdict : le camp qui gagne avec la DTZ (les
demi-coups jusqu'à la prochaine prise ou au prochain coup de pion : les tables Syzygy n'ont pas de distance au mat), ou
la nulle, la règle des 50 coups comptée d'après le compteur de la partie sauf si l'adjudication l'ignore. Chaque
position est sondée une fois, hors des fils qui font jouer les parties. Dans la liste, chaque coup d'un moteur a son
score, sa profondeur et son temps ; le survol y ajoute l'instant où le moteur s'est décidé et la réponse qu'il attendait
(le second coup de sa PV : fastchess fait jouer sans réflexion sur le temps de l'adversaire). Les coups du livre disent
*livre*, une ligne marque la fin du livre, et le coup en réflexion dit *réfléchit*.

La mosaïque a un échiquier par partie que le tournoi a jouée en même temps, et non par partie que le parallélisme permet
: avec moins de parties que cela, les échiquiers grandissent. Un échiquier dont la partie s'est terminée garde sa
position finale jusqu'à ce que la partie suivante de son emplacement y commence : vers la fin d'un tournoi, les
échiquiers restent à leur place, chacun avec la fin de sa dernière partie. Quand les échiquiers demanderaient une barre
de défilement, la mosaïque prend de la largeur à la partie mise en avant, jusqu'à lui laisser 40 % de la page.

Sous l'échiquier : le compteur des 50 coups (demi-coups depuis la dernière prise ou le dernier coup de pion, sur 100),
la différence de matériel avec les pièces qu'un camp a en plus, et les pièces restantes, marquées *TB* quand
l'adjudication par les tables peut terminer la partie ; *Détails sous les échiquiers* les ajoute à la mosaïque. En
dessous, les boutons qui parcourent les coups (voir [Les échiquiers et leurs boutons](#les-échiquiers-et-leurs-boutons))
: on peut revenir en arrière dans la partie mise en avant, ou dans un échiquier détaché, pendant qu'elle continue (aussi
avec ← → Origine Fin, un clic sur un coup de la liste ou sur la courbe), la position antérieure affichée avec son coup
marqué dans la liste et sur la courbe ; *Revenir au coup en cours* (ou Fin, ou un clic sur le dernier coup) fait de
nouveau suivre la partie, comme à chaque nouvelle partie.

*Flèches* (activé par défaut) dessine le coup auquel pense le camp au trait, dans la couleur de son moteur, et la
réponse qu'il attend, plus claire, dans la couleur de l'adversaire, sur l'échiquier mis en avant et les échiquiers
détachés (pas la mosaïque), quand il montre le coup en cours. Dans un gauntlet, *Moteur testé en bas* (activé par
défaut) montre chaque nouvelle partie du côté du moteur testé ; retourner l'échiquier (F, ou son bouton) le retourne
toujours jusqu'à la partie suivante. *Détacher* ouvre un échiquier dans sa propre fenêtre. Un clic droit sur un
échiquier termine sa partie avec un résultat (voir [Modifier un tournoi en cours](#modifier-un-tournoi-en-cours)).
*Grand écran* montre la partie suivie en remplissant la fenêtre (voir [Grand écran](#grand-écran)).

### Grand écran
<!-- en: big-screen 14c8f0d6 -->

Pour une télévision, un club ou un stream, *Grand écran* (dans l'onglet *Direct*, sur un échiquier détaché, ou dans
la palette de commandes) montre une partie qui remplit la fenêtre, en clair sur fond noir : les noms des joueurs et
leurs pendules en gros caractères (le camp au trait et sa pendule qui tourne en jaune, une pendule sous dix secondes en
rouge), la barre d'évaluation, l'évaluation, la profondeur et la vitesse de la recherche, le dernier coup encadré sur
l'échiquier et écrit en grand, l'ouverture, les lignes des moteurs (*Lignes*, activé par défaut : celle du camp au
trait pendant qu'il cherche, en jaune, celle de l'autre à son dernier coup, deux lignes chacune au plus), le verdict
des tables une fois qu'elles connaissent la position, et les coups en gros caractères, le dernier marqué ; le résultat par-dessus l'échiquier
une fois la partie finie. Son texte suit la taille de la fenêtre et a une taille propre (*A-* / *A+*, ou les touches
+ et -). Il montre la partie suivie, ou passe d'une partie en cours à l'autre toutes les N secondes (*Chaque partie à
tour de rôle*), ou suit *La plus intéressante* : la plus proche de l'équilibre, la plus longue parmi celles qui le
sont autant, gardée tant qu'elle le reste. Les commandes s'affichent trois secondes quand la souris bouge (le pointeur
se cache avec elles) ; ← et → changent de partie, F11 met la fenêtre en plein écran, Échap quitte. Un échiquier
détaché déplacé sur un autre écran (la télévision) le montre dans sa propre fenêtre, F11 mettant cette fenêtre en
plein écran pendant que la fenêtre principale continue ; ancré dans la fenêtre principale, c'est la fenêtre principale
qui le montre.

### Parties
<!-- en: games ba4a9604 -->

Les parties terminées avec leur ouverture (code ECO et nom), et un échiquier de rejeu : les boutons en dessous, ← →
Origine Fin et F, ou un clic sur un coup ou sur le graphe ; les mêmes détails en dessous et le même graphe de la
partie que dans *Direct* (voir [Le graphe de la partie](#le-graphe-de-la-partie)), à partir des champs avec lesquels
le PGN a été écrit : un graphique dont le tournoi n'a pas écrit le champ est dans le menu `⋯` du graphe, grisé, et le
dit avec un bouton vers les options PGN de la configuration.

**Filtres** : par résultat (victoires, nulles, défaites, pertes au temps, plantages et coups illégaux, adjudications,
PV fausses, et les parties d'une ouverture signalée déséquilibrée quand la configuration les cherche) ; par ce que
disent les évaluations (les moteurs sont en désaccord de N pions pendant 3 coups de chacun d'affilée, l'évaluation d'un
moteur varie de N pions d'un de ses coups au suivant, le perdant se croyait mieux de N pions ; la partie s'ouvre à ce
moment) ; et par ouverture (un code ECO ou son début, une plage comme `B20-B99`, ou des mots du nom).

**Export** d'une partie, de toutes ou des parties filtrées : *Exporter tout…* propose `<name>.pgn` à côté du dossier du
tournoi ; les propres fichiers PGN du tournoi sont refusés comme cible. *Exporter pour une liste de classement…* écrit
les parties comme les envoient les testeurs des listes de classement (par exemple le CCRL) :
`[Tester YYYY-MM-DD] Event (hash NMB) (book X) (egtb N-man).pgn`, un zip aussi si on le demande ; les joueurs nommés
comme les listes les écrivent, `<engine> 64-bit 4CPU` (modifiable pour chaque participant), les rondes renumérotées, les
balises `Event` et `Site` remplies, les parties annulées et les doublons écartés, et celles perdues par un plantage ou
un blocage aussi, sauf si c'est décoché ; le `PlyCount` d'une partie perdue par un coup illégal ne compte que les coups
écrits. Le testeur et le lieu sont mémorisés.

*Journal moteur* ouvre le journal d'une partie qui en a un (voir [Fichiers](#fichiers)). Un clic droit sur une partie
la rejoue, l'annule ou fixe son résultat (voir [Modifier un tournoi en cours](#modifier-un-tournoi-en-cours)).

### L'onglet Ouvertures
<!-- en: the-openings-tab c51dd29a -->

Les résultats par position de départ : ses paires de parties, le score des Blancs, les nulles, et combien de paires
les Blancs ont gagnées deux fois, les Noirs deux fois (l'ouverture favorise une couleur) ou un même moteur deux fois
(elle départage les moteurs), avec la longueur moyenne. Triées par n'importe quelle colonne, filtrées sur les
déséquilibrées, les nulles ou les décisives, ou sur celles *Signalées déséquilibrées pendant les parties* (voir
[Ouvertures](#ouvertures) dans la configuration : marquées `!`, leur nombre à côté du total, avec les ouvertures
remplacées). *Exporter en EPD…* écrit les positions affichées, pour les garder ou pour nettoyer un livre, *Sans les
déséquilibrées* (activé par défaut, affiché dès qu'une ouverture est signalée) écartant celles qui sont signalées. Un
clic montre la position et ses parties. Dans un match dont les *Couleurs* sont fixées, chaque partie a sa propre
ouverture : le décompte porte sur les parties, et les colonnes et filtres sur les paires ne sont pas affichés.

### Panneaux et dispositions
<!-- en: panels-and-layouts 9ed9b915 -->

Chaque onglet est un panneau. Faites-en glisser un par son onglet pour l'ancrer sur un côté d'un autre panneau ou comme
onglet à côté de lui, ou déposez-le ailleurs pour le faire flotter (aussi sur un second écran sous Windows et
Linux/X11, pas sous Wayland ni avec le rendu logiciel). La partie suivie dans *Direct* se décompose en panneaux
*Échiquier*, *Joueurs*, *Recherches*, *Coups* et *Graphique* ; les éléments qui n'ont pas de panneau ouvert restent à
côté de la mosaïque dans *Direct*, et les échiquiers détachés s'ancrent comme les autres panneaux. Fermez un panneau
avec le x de son onglet ; faites-le revenir depuis *Disposition* > *Panneaux*, ou avec *Afficher : …* dans la palette de
commandes, et il revient ancré.

*Disposition* propose aussi des dispositions toutes prêtes (*Onglets*, comme par défaut ; *Suivre une partie* :
l'échiquier à gauche, les joueurs, les recherches et le graphique à droite, le classement en dessous ; *Grand tournoi* :
la mosaïque à côté du classement ; *Diffusion* : un grand échiquier avec les joueurs, les recherches et le classement),
*Enregistrer la disposition sous…* (les vôtres, par nom, gardées dans `layouts.json` dans le profil), *Supprimer* et
*Disposition par défaut*. Un panneau sorti de l'espace de travail reste à l'écran sur les autres pages ; l'agencement
est gardé d'une session à l'autre.

### Utilisation du processeur
<!-- en: processor-use e5234cbe -->

Pendant que des parties se jouent, le temps processeur des processus de chaque moteur (le moteur derrière un
adaptateur WinBoard compris) est mesuré à chaque `go` et à chaque coup. La vue d'ensemble montre, pour chaque moteur,
les cœurs qu'il occupe pendant qu'il réfléchit et la part d'un cœur qu'il utilise pendant que son adversaire
réfléchit, et avertit quand un moteur utilise nettement plus de cœurs que ses `Threads`, ou réfléchit sur le temps de
son adversaire (un ponder qu'on ne lui a pas demandé, un thread d'arrière-plan) : ce qui rend une partie inéquitable
pour l'adversaire et pour les autres parties en cours. La mesure a besoin de 20 s de chacun pour se prononcer, et
compte chaque partie jouée, dans la fenêtre ou sans interface (`--run`) : ce qu'ont utilisé les moteurs de chaque
partie est écrit dans `processor.tsv` dans le dossier du tournoi, si bien qu'une reprise le garde. Elle ne fait
qu'avertir ; elle ne décide jamais une partie.

### Pause, arrêt et reprise
<!-- en: pause-stop-and-resume 83170038 -->

**Pause** ne commence aucune nouvelle paire de parties. Les parties en cours vont jusqu'au bout, de même que la
seconde partie d'une paire dont la première a commencé, si bien qu'une pause ne jette jamais un résultat. **Reprendre**
continue. **Arrêter** termine d'abord les parties en cours, ou arrête tout de suite (les parties interrompues ne sont
pas comptées et seront rejouées). Pendant que les parties en cours se terminent, aucune autre ne commence, pas même la
seconde partie d'une paire (jouée à la reprise du tournoi), et **Reprendre** annule l'arrêt.

Un tournoi arrêté par un moteur dit lequel dans son en-tête et sur la page Tournois, sous *À traiter* :
*Interrompu : Alpha n'a pas pu démarrer : …* (après son dernier essai), ou *Alpha a planté ou ne répond plus
(partie 12)* (sans *Relancer un moteur qui plante*), avec *Ouvrir le moteur* et *Ouvrir le journal*.

**Chaque tournoi reprend exactement là où il s'est arrêté**, après un arrêt, une fenêtre fermée, un plantage ou une
coupure de courant : aucune partie n'est perdue et aucune n'est jouée deux fois, et une paire de parties à moitié jouée
est complétée avec la même ouverture et les mêmes couleurs. *Reprendre* sur la page Tournois le continue, avec les
statistiques des parties déjà jouées : les résultats, et la profondeur, le temps par coup et les NPS des moteurs relus
dans les commentaires des coups (les NPS seulement quand le PGN les enregistre, *nps* dans *PGN et divers*). Quand le
programme s'est terminé pendant qu'un tournoi tournait (un plantage, une coupure de courant, un redémarrage, ou le
programme quitté pendant qu'il tournait), le lancement suivant le reprend de lui-même, et la file d'attente continue
après lui : *Reprendre au lancement le tournoi qui était en cours*, dans **Réglages**, activé par défaut. Un tournoi mis
en pause ou arrêté vous attend, et `--autostart` lance à la place la configuration enregistrée. Un participant dont le
programme a été recompilé ou a disparu depuis qu'il a rejoint le tournoi est nommé dans l'en-tête du tournoi repris,
avec *Continuer* et *Pause* : ses parties suivantes sont jouées par le programme tel qu'il est maintenant, avec les
options que le tournoi lui a données.

### Plusieurs tournois à la fois
<!-- en: several-tournaments-at-once f99b6220 -->

Plusieurs tournois peuvent jouer côte à côte : un gauntlet à côté d'un SPRT, deux gauntlets à la fois. *Lancer* sur la
page *Nouveau tournoi* en lance un autre pendant que d'autres jouent ; *Reprendre* en reprend un à côté d'eux. Chaque
tournoi joue dans son propre processus (`rookstudio --run <folder>` piloté par la fenêtre), si bien qu'un
plantage n'emporte que ce tournoi, et la fenêtre, ses vérifications de moteurs, ses tests rapides et ses suites de
tests n'attendent plus la fin d'un tournoi.

L'espace de travail a **un onglet par tournoi ouvert**, au-dessus de son en-tête : un point pendant qu'il joue (un
symbole de pause pendant qu'il est en pause), son statut au curseur, une croix pour fermer celui qui ne joue pas. Les
panneaux montrent l'onglet choisi ; la palette de commandes liste les autres (*Afficher : …*, *Pause*, *Reprendre*).
Un tournoi terminé ouvert depuis la liste prend l'onglet de celui qui était seulement consulté. La page Tournois a
une carte pour chaque tournoi qui joue, avec sa progression, son meneur, *Ouvrir* et *Pause*, et en dessous son
**poids**, les cœurs que ses parties utilisent sur ceux qu'il peut utiliser, et ce qu'attend sa prochaine partie ; la
barre *Cœurs* en haut montre la part de chaque tournoi (et celle de la page Échiquier), et combien de cœurs les tournois
se partagent. Le *Journal* montre les lignes d'un tournoi, de la fenêtre, ou toutes (chaque ligne d'un tournoi porte
son nom) ; les lignes d'un tournoi sont aussi gardées dans `rookstudio.log` dans son dossier.

**Partager la machine** : les tournois qui jouent se partagent un budget de cœurs, réglé dans **Réglages** (*Cœurs
pour les tournois* : les cœurs physiques moins un par défaut). Chacun reçoit d'abord de quoi jouer une partie tant que
le budget le permet, le plus gros poids en premier ; le reste va selon le poids (un tournoi de poids 2 reçoit deux fois
les cœurs d'un tournoi de poids 1), aucun au-delà de son propre parallélisme, ce que l'un ne peut pas prendre allant
aux autres. Une partie compte pour les `Threads` du plus gros de ses deux moteurs : l'un réfléchit pendant que l'autre
attend. Un tournoi en pause ne garde que ce dont ont besoin ses parties en cours et les secondes parties de leurs
paires. Une part plus petite n'interrompt jamais une partie : le tournoi joue moins de parties à partir de la
suivante. Un tournoi seul joue autant de parties que son parallélisme l'indique.

**Mémoire** : une partie ne commence que quand le `Hash` de ses deux moteurs, et ce que chaque processus de moteur
prend en plus (64 Mo, et 8 Mo par thread), tiennent dans ce que les parties en cours laissent du budget de mémoire
(*Mémoire pour les moteurs* dans **Réglages**, 75 % de la mémoire installée par défaut), partagé entre les tournois. Le
résumé de la configuration dit combien de parties le budget laisse jouer à la fois, et la carte *Santé* de la page
Tournois le dit quand des parties attendent de la mémoire.

**Cœurs hors tournoi** : le même choix que les *Cœurs* d'un tournoi, dans les **Réglages**, pour les moteurs lancés hors
d'un tournoi : ceux des pages Échiquier, Entraînement et Jouer (analyse, parties, entraînement), le bot Lichess, la
console des moteurs et les suites. Chaque moteur le prend à son lancement ; un moteur déjà lancé garde ses cœurs.

**GPU** : un moteur marqué *Utilise un GPU* sur sa fiche (un moteur à réseau comme Lc0) compte sur les *GPU* des
**Réglages** : pas plus de tels moteurs ne jouent à la fois qu'il n'y a de GPU, dans un tournoi et entre tournois,
pendant que les autres parties jouent à côté. Le résumé de la configuration dit combien de parties avec un moteur GPU
cela permet, et avertit quand aucun GPU n'est compté, ou quand une partie entre deux moteurs GPU demande plus de GPU que
la machine n'en a (elle joue alors seule).

**Les laisser jouer** : fermer la fenêtre pendant que des tournois jouent demande quoi faire. *Les laisser jouer et
quitter* (le choix par défaut) laisse chacun jouer dans son processus ; la fenêtre les montre de nouveau, où ils en
sont, à son lancement suivant. *Arrêter et quitter* les arrête, chacun pour être repris exactement là où il s'est
arrêté. Le test rapide s'arrête dans les deux cas. Un tournoi dont le processus a disparu au lancement suivant (un
redémarrage, un plantage) est repris comme tout tournoi interrompu. La diffusion de l'onglet *Diffusion* tourne dans
la fenêtre, pour le tournoi affiché : pour une diffusion qui continue sans la fenêtre, lancez le tournoi depuis un
terminal avec les options de diffusion (voir [Mode sans interface](#mode-sans-interface)).

### Un moteur qui ne démarre pas
<!-- en: an-engine-that-cannot-start 26c20dee -->

Une nuit sans surveillance ne s'arrête pas sur un seul moteur. Un moteur qui ne démarre pas (un programme déplacé ou
recompilé, un fichier de réseau manquant, un disque disparu) est réessayé trois fois, à 10 s d'intervalle ; puis ses
parties sont mises de côté et les autres parties continuent. Il est réessayé toutes les 5 minutes, une partie à la
fois, et ses parties reviennent dès qu'il démarre. L'en-tête du tournoi et la page Tournois (sous *À traiter*) disent
quel moteur, l'erreur, et proposent :

- **Réessayer** : tout de suite, plutôt qu'au prochain essai (après avoir corrigé le programme, par exemple).
- **Retirer…** et **Remplacer…** (toutes rondes, gauntlets et matchs par équipes) : le panneau de modification de
  l'onglet Calendrier, réglé pour ce moteur, avec l'impact montré avant que quoi que ce soit change.
- **Journal moteur** : `logs/start-<engine>.log` dans le dossier du tournoi, ce qui a été envoyé aux moteurs de son
  dernier essai et ce qu'ils ont répondu, leur sortie d'erreur comprise (souvent la raison : une bibliothèque ou un
  fichier de réseau introuvable).

Le journal et la notification du bureau disent quand un moteur est mis de côté. Le tournoi ne s'arrête que quand il ne
reste rien à jouer sans les moteurs mis de côté, après un dernier essai de chacun ; son statut et la notification de
fin le disent (*Arrêté : il ne reste aucune partie à jouer sans …*), et la file d'attente continue avec le tournoi
suivant. *Reprendre* réessaie chaque moteur à neuf. Une pause retient les essais. *Arrêter le tournoi quand un moteur ne
démarre pas*, dans *PGN et divers* de la configuration, l'arrête plutôt tout de suite, une fois les essais épuisés.

### Modifier un tournoi en cours
<!-- en: changing-a-running-tournament aebe63e2 -->

Le panneau **Modifier le tournoi** de l'onglet *Calendrier* fonctionne sans rien arrêter : les parties en cours
continuent et aucune partie jouée n'est perdue. Chaque modification montre son impact avant d'être appliquée.

- **Ajouter un moteur** : il joue les cycles déjà commencés (*Rattraper*) ou se joint à partir du cycle suivant.
- **Retirer un moteur** : ses parties restantes sont abandonnées ; ses parties jouées jusque-là comptent ou non.
- **Remplacer un moteur** : ses parties cessent de compter et sont rejouées par le nouveau moteur.
- **Nombre de cycles** : plus ou moins.
- **Rejouer des parties** : toutes les parties d'un moteur, ou les pertes au temps et les plantages.
- Clic droit sur une partie (ici, ou dans l'onglet *Parties*) : la rejouer, l'annuler (sans la rejouer), ou fixer son
  résultat.

Un moteur ajouté ou remplaçant joue avec les réglages du tournoi (sa cadence, son Hash et ses Threads, affichés sous le
moteur), ou avec des *Réglages propres* : Hash, Threads, part du temps (ou nœuds, profondeur), comme les réglages
propres d'un participant sur la page *Nouveau tournoi*. Un tournoi créé avant la 0.6.6 n'enregistrait pas ses réglages :
ceux de son premier moteur en tiennent lieu, et ce pouvaient être ses réglages propres.

Dans un match par équipes, un moteur ajouté rejoint l'équipe choisie et joue contre chaque moteur de l'autre équipe ;
échiquier par échiquier, on ne peut pas ajouter de moteur (son échiquier n'aurait pas d'adversaire) : remplacez-en un
à la place. Un remplaçant prend l'équipe et l'échiquier du moteur qu'il remplace ; davantage de cycles apparient les
moteurs qui jouent encore (échiquier par échiquier, sur les échiquiers du premier cycle). Les parties qu'un moteur
retiré ou remplacé a jouées comptent toujours pour son équipe, à moins qu'elles ne soient annulées.

**Fixer le résultat** tranche une partie que le programme n'a pas su bien trancher : un blocage qu'il n'a pas détecté,
une finale gagnée où les moteurs tournent en rond, une partie terminée pour une mauvaise raison. Choisissez 1-0, ½-½ ou
0-1 et donnez une raison ; les points que cela déplace sont montrés avant que *Fixer le résultat* l'applique. Le
classement, le tableau croisé, les classements Elo et la liste de contrôle avant envoi comptent le nouveau résultat
(une adjudication : une perte au temps changée en nulle ne compte plus comme telle) ; l'onglet *Parties* le marque d'un
`*`, son infobulle donnant la raison et la façon dont la partie s'est terminée telle que jouée, et *Revenir au résultat
joué* revient en arrière. Une partie en cours se termine de la même façon : clic droit sur son échiquier dans l'onglet
*Direct*, *Terminer avec un résultat* (aussi dans la palette de commandes pour la partie suivie). Le moteur au trait est
arrêté, fastchess termine aussitôt la partie et elle compte avec le résultat choisi ; le moteur redémarre pour sa
partie suivante. Il faut pour cela *Relancer un moteur qui plante* (configuration, *PGN et divers*, activé par
défaut).

Les parties annulées et les résultats fixés à la main restent dans les fichiers PGN et le journal tels qu'ils ont été
joués : les fichiers PGN ne font jamais que s'allonger. Tout ce qui lit les parties en tient compte : les parties
annulées sont écartées, et un résultat fixé à la main est dans chaque export (*Exporter la partie…*, *Exporter tout…*,
*Exporter pour une liste de classement…*, l'export face-à-face de la page *Classements*, le fichier d'*Ajouter aussi
chaque partie à*) avec `[Termination "adjudicated by the operator"]` et la raison dans un commentaire avant le résultat.
**Annuler la dernière modification** est proposé jusqu'au début de la partie suivante : rien n'a encore été joué sous la
modification, elle peut donc être défaite exactement (les parties qui étaient déjà en cours quand elle a été faite sont
gardées). Un résultat fixé à la main peut être défait tant que c'est la dernière modification, que des parties aient été
jouées depuis ou non (dans un KO, dont les tours suivants découlent des résultats, jusqu'au début de la partie suivante)
; l'onglet *Parties* propose aussi *Annuler* à côté de la partie.

### File d'attente et relance
<!-- en: queue-and-relaunch 06904b6c -->

La **File d'attente** de la page Tournois contient des tournois à jouer l'un après l'autre : quand l'un se termine de
lui-même, le suivant commence (pas après un arrêt ou une erreur, ni pendant que *Tout mettre en pause* retient la file
d'attente). Avec *Lancer quand des cœurs sont libres*, le suivant commence à côté de ceux qui jouent dès que le budget
de cœurs dépasse ce qu'ils peuvent prendre, chacun à son parallélisme. Ils peuvent être réordonnés ou retirés, et le
premier lancé tout de suite quand rien ne tourne. La page Tournois dit quand le tournoi en cours se termine (*Fin vers
HH:MM (dans …)*) et quand toute la file d'attente se termine, chaque tournoi en attente avec sa durée et, tant que les
durées de ceux qui le précèdent sont connues, l'heure à laquelle il commence ; les tournois dont la durée ne peut pas
être connue (un SPRT sans maximum, des nœuds ou une profondeur par coup) sont comptés à part.

**Relancer avec…** sur un match terminé (dans son en-tête, ou sous *Derniers terminés* sur la page Tournois) le
rejoue avec un autre moteur A, typiquement la version suivante, contre le même moteur B, avec les autres réglages du
match (ceux de la page *Nouveau tournoi* pour un match lancé par une version plus ancienne, qui ne les gardait pas).

**Cloner** (dans l'en-tête d'un tournoi, sous *Derniers terminés* et dans *Tous les tournois* sur la page Tournois)
ouvre la page *Nouveau tournoi* remplie avec la configuration de ce tournoi, quel que soit son format : les
participants avec leurs propres réglages, la cadence, les ouvertures, l'adjudication et le reste, chaque valeur telle
qu'elle a été jouée. Ses profils sont nommés, et un profil modifié depuis est marqué comme changé pour ce tournoi.
Changez ce qui doit différer (une autre cadence, la version suivante d'un moteur, un autre livre), puis **Lancer** ou
*Mettre en file d'attente*. Un tournoi qui joue encore peut aussi être cloné ; un tournoi lancé par une version plus
ancienne, qui ne gardait pas sa configuration, ne le peut pas.

### Vérifier les finales avec les tables
<!-- en: checking-the-endgames-against-the-tables fb5b1e89 -->

Le menu d'un tournoi terminé, un clic droit sur son en-tête ou sur sa ligne de la page Tournois (ou **Ctrl+K**), a
*Vérifier les finales avec les tables* : les parties arrivées à sept pièces ou moins, chaque résultat confronté à ce
que disent les tables de finales. La réponse arrive dans une carte sous l'en-tête du tournoi, « 12 parties sont
arrivées à sept pièces ou moins : 3 gains gâchés (Alpha: 2, Bravo: 1), 1 position perdue sauvée, 2 nulles adjugées
dans une position gagnée », avec une ligne pour chaque constat, *Ouvrir* montrant sa partie dans l'onglet *Parties* au
coup concerné :

- **un gain gâché** : un coup d'un moteur après lequel les tables ne lui donnent plus le gain (une nulle, ou le gain
  de l'autre camp) ; **une nulle gâchée** : un coup d'un moteur après lequel elles donnent le gain à l'autre camp ;
- **une position perdue sauvée** : une partie annulée par les règles (une triple répétition, la règle des 50 coups)
  alors que les tables donnent encore le gain à un camp à sa fin ;
- **une nulle adjugée dans une position gagnée**, par la règle de nulle du tournoi ou sa limite de coups, et **un gain
  adjugé contre les tables**, par sa règle d'abandon. L'adjudication propre aux tables est d'accord avec elles ; une
  partie perdue au temps, par un coup illégal ou par un crash n'est jugée que sur ses coups.

Quelques positions par partie sont demandées : la première que les tables savent dire et la dernière, et quand leurs
verdicts diffèrent, une dichotomie entre elles jusqu'au coup qui l'a changé (une dizaine de positions pour une longue
finale). Vos tables sur le disque d'abord (voir [Des tables pour les finales](#des-tables-pour-les-finales)), puis les
réponses que Lichess a données avant, gardées dans votre profil, puis les tables à 7 pièces de Lichess pour le reste,
une fois autorisées : pour cette vérification, toujours, ou pas maintenant (le FEN de chaque position part vers
tablebase.lichess.ovh, sans compte), une requête à la fois, chaque réponse gardée pour de bon. Sans elles, les parties
que les tables de votre disque ne savent pas dire sont comptées comme non jugées. Rien de la page du tournoi ne change
avant le clic.

## Classements
<!-- en: ratings 3e4be48f -->

La page **Classements** calcule des classements au maximum de vraisemblance (le modèle logistique, les nulles comptant
pour un demi-point, comme Ordo le fait par défaut) sur toutes les parties de tous les tournois du profil, et des
fichiers PGN importés. Les moteurs sont identifiés par leur nom. Les parties comptées peuvent être restreintes en haut
de la page, pour tous les onglets :

- une cadence, un groupe de la bibliothèque de moteurs (les parties entre ses moteurs), les 30 ou 365 derniers jours ;
- *Parties importées* : les parties des fichiers PGN listés sous *Fichiers PGN…* (le téléchargement d'une liste de
  classement, les parties d'un autre programme), lues dans leurs en-têtes ; leurs moteurs sont connus par les noms que
  le PGN leur donne, et un nom qui est celui d'un moteur de la bibliothèque, aux majuscules et aux espaces près
  (« stockfish  17 » pour « Stockfish 17 »), est ce moteur : ses parties comptent comme celles du moteur et son Elo
  de référence peut les ancrer. Rien de plus lâche n'est appliqué de soi-même : « Stockfish 17 64-bit » reste un
  moteur à part jusqu'à ce que vous disiez quel moteur c'est dans *Joueurs PGN…* (à côté du nombre de moteurs de la
  bibliothèque, ou dans *Fichiers PGN…*). Cette fenêtre liste par leur nom les joueurs qui ne sont aucun moteur de la
  bibliothèque, avec une recherche : pour chacun, *Un moteur à part* (le défaut) ou un moteur de la bibliothèque. Un
  nom que deux moteurs de la bibliothèque partagent, aux majuscules près, est affiché dans la couleur d'avertissement
  pour que vous choisissiez ; un moteur probable (son nom commence celui du joueur) est suggéré sous la forme *Peut-être
  … ?*, jamais appliqué. La fenêtre s'ouvre d'elle-même après l'ajout d'un fichier PGN quand il y a quelque chose à
  décider. Les choix, un moteur à part compris, sont gardés avec le moteur (ils suivent un renommage) et s'appliquent
  à chaque fichier PGN et aux listes de classement importées pour l'Elo de référence ; les parties sont relues avec eux
  quand la fenêtre est fermée. La liste de classement dit combien de moteurs de la bibliothèque contiennent les
  fichiers PGN, son infobulle lesquels ;
- *Ancre* : la moyenne à 0, ou un moteur à un classement fixe (par défaut le premier moteur qui a un Elo de
  référence).

### Liste de classement
<!-- en: rating-list c726b55e -->

La liste, avec un nombre minimum de parties. Outre l'Elo, le ± et les parties, chaque moteur montre son score, ses
victoires (+), nulles (=) et défaites (−), son taux de nulles, *Adv.* : le classement moyen des adversaires qu'il a
rencontrés, partie par partie, *LOS* : la probabilité qu'il soit plus fort que le moteur suivant de la liste, d'après
les deux classements et la covariance de leurs erreurs (approchée au-delà de 1000 moteurs, comme le dit son
infobulle), et *Écart* : son Elo au-dessus du moteur suivant. Un clic sur l'en-tête d'une colonne trie selon elle
(# garde la place au classement) ; un clic droit montre ou masque des colonnes (*Écart* est masquée au départ). Un
clic sur un moteur ouvre sa fiche.

*Copier* en texte ou en BBCode, avec *Avec un en-tête* pour mettre au-dessus de la liste l'en-tête décrit ci-dessous.
*Exporter…* : CSV avec toutes les colonnes ; une page HTML (claire ou sombre) et du Markdown (un tableau que GitHub et
les forums affichent), qui s'ouvrent tous deux par un en-tête qui dit comment la liste a été faite : les tournois et
les fichiers PGN comptés, les parties avec les victoires des Blancs et des Noirs, les nulles et le score des Blancs,
l'ancre, les filtres, le nombre minimum de parties, la date et la version ; et *Parties pour Ordo…* : les parties
comptées sous forme de PGN d'en-têtes, que lisent Ordo et BayesElo (`ordo -p ratings.pgn -o ratings.txt`).

### Fiche du moteur
<!-- en: engine-card 80442e81 -->

La fiche d'un moteur : son classement, ses résultats en tout et par cadence, ses pertes au temps, plantages et coups
illégaux (chaque partie s'ouvre dans son tournoi), ses tournois (chacun s'ouvre), sa profondeur moyenne, son temps par
coup et ses NPS lus dans les commentaires des coups, et son classement après chaque tournoi. La page *Moteurs* y mène
avec *Ses résultats…*.

### Face-à-face
<!-- en: head-to-head 1021ba2f -->

Deux moteurs l'un contre l'autre : le score, l'Elo et la LOS, les comptes pentanomiaux des paires dont ils ont joué
les deux parties, par cadence et par tournoi, leurs parties (chacune s'ouvre dans son tournoi) et *Exporter les
parties…*.

### Progression
<!-- en: progress e2ea28fc -->

Le classement des moteurs cochés après chaque tournoi qu'ils ont joué, sur un axe du temps : les versions d'un moteur
côte à côte.

## Diffusion
<!-- en: broadcast c2f489e7 -->

L'onglet *Diffusion* d'un tournoi en cours le publie pendant qu'il joue ; l'instantané est actualisé deux fois par
seconde. *Partie diffusée* choisit la partie envoyée à TLCS et à la page web : automatique, ou celle choisie dans
l'onglet *Direct*.

### Fichiers en direct
<!-- en: live-files 09341896 -->

Écrits de façon atomique dans un dossier de votre choix, à publier où vous voulez (FTP, rsync, un site web) : `live.pgn`
(les parties en cours), `standings.html` (classement et tableau croisé), `tournament.json` (tout, pour les scripts).

### Serveur TLCS
<!-- en: tlcs-server 712f28cb -->

Port UDP, 16001 par défaut : le protocole du Tom's Live Chess Server, pour que TLCV et d'autres visionneuses TLCS
puissent suivre le tournoi (échiquier, pendules, PV, tableau croisé et parties jouées). Il est vérifié avec
node-tlcv. *Un port par partie* met chaque partie simultanée sur son propre port : la partie n° 1 de l'onglet *Direct*
sur le port UDP, la n° 2 sur le suivant, et ainsi de suite. Chaque port s'ouvre quand sa partie commence, avec ses
propres limites de clients et de connexions, et reçoit le tableau croisé après chaque partie ; *Partie diffusée* ne
s'applique alors pas.

### Page web
<!-- en: web-page bc743ffc -->

Port TCP : une page servie par RookStudio lui-même, pour n'importe quel navigateur du réseau, en lecture seule et
actualisée chaque seconde. La partie suivie (la première en cours, ou celle cliquée) est au milieu : l'échiquier avec le
dernier coup, un roi en échec, les coordonnées et les flèches ; la pendule de chaque joueur en gros caractères ;
l'évaluation de chaque moteur en gros caractères, avec celui qui réfléchit, sa recherche en vignettes
(profondeur/profondeur sélective, nœuds, vitesse, temps, accès aux tables, hash) et sa ligne de jeu ; et les coups, avec
les coups de livre en italique. Parcourez les coups avec les flèches sous l'échiquier ou les touches ← → (▶ après le
dernier coup revient à la partie telle qu'elle se joue), retournez l'échiquier avec ⇅ ou F, et copiez le PGN de la
partie ou le FEN de la position.

À côté de la partie, des onglets montrent le classement et le tableau croisé, les graphiques de la partie suivie, la
recherche de chaque moteur en moyenne par coup avec ses anomalies, les prochaines parties du calendrier (un suisse ou un
KO apparie ses rondes suivantes au fur et à mesure), les statistiques et anomalies des parties jouées, et l'événement.
Chaque partie en cours est montrée en dessous, avec une petite barre d'évaluation à côté de chaque joueur. *Moves* fait
passer les coups des lettres (Nf3) aux figurines (♘f3), et le thème suit le système ou est réglé sur clair ou sombre ;
le navigateur se souvient de ces choix. La page ne charge rien d'ailleurs et fonctionne sur les téléphones. *Download
the games (PGN)* donne le fichier PGN du tournoi, jusqu'à la dernière partie enregistrée. `state.json`, que la page lit,
contient tout cela pour les scripts. Les logos des moteurs (voir [Apparence](#apparence)) s'affichent à côté de leurs
noms, sous forme de petites images PNG que le programme en tire et sert lui-même ; la page ne connaît que ceux des
moteurs du tournoi.

### lichess
<!-- en: lichess 920e12d1 -->

Une diffusion lichess, avec l'échiquier, la barre d'évaluation et la discussion de lichess, pour n'importe qui sur
internet. Il lui faut un jeton d'API personnel avec la portée `study:write` (*Créer un jeton sur lichess…*), gardé dans
`settings.json` dans le profil seulement, enregistré quand on quitte son champ. Sans ronde donnée, une diffusion
nommée d'après le tournoi est créée, non listée sauf si *Listée parmi les diffusions de lichess* est coché ; son lien
est affiché une fois qu'elle est à l'antenne. Sinon, les parties vont à la ronde dont l'URL ou l'identifiant est donné
(une diffusion alimentée par envois, pas par une URL source). Les parties en cours sont envoyées toutes les 8 secondes
avec leurs pendules, et chaque partie terminée une fois ; une ronde contient 64 parties, après quoi la ronde suivante
de la même diffusion est créée. Seules les parties terminées après son activation sont envoyées ; `lichess.json` dans
le dossier du tournoi se souvient de l'endroit où elles sont allées, si bien qu'un tournoi repris continue la même
diffusion. lichess ne garde que les pendules de ce qu'on lui envoie (il abandonne les `[%eval]` et le texte des
commentaires des coups) : sa barre d'évaluation est la sienne, et les évaluations des moteurs n'y apparaissent pas.

La connexion utilise Mbed TLS, intégré au programme, et ne fait confiance qu'aux certificats racines qui signent
lichess.org (Google Trust Services) et à ceux de Let's Encrypt (ainsi qu'à ceux qui signent GitHub, pour les moteurs, et
à ceux d'Amazon, qui signent Hugging Face, pour les modèles de Maia-3 et celui de l'assistant). Elle passe par le proxy
HTTP que nomme `HTTPS_PROXY` (ou `ALL_PROXY`), sous la forme `http://proxy.example:3128` ou
`http://user:password@proxy.example:3128`, sauf pour les hôtes de `NO_PROXY` ; sous Windows aussi, le proxy vient de ces
variables, pas des réglages du système. Les proxys SOCKS ne sont pas pris en charge.

### Votre propre diffusion Lichess
<!-- en: your-own-lichess-broadcast 114edd02 -->

*Diffuser sur Lichess…*, dans l'en-tête d'un tournoi qui joue sur cette machine, ouvre une feuille : le nom de la
diffusion (celui du tournoi par défaut), non listée (pour ceux qui ont son lien) sauf si vous choisissez *Publique :
listée sur Lichess*, et ce qui part chez Lichess, le nom, le format et la cadence du tournoi, et le PGN de chaque
partie. *Créer la diffusion* demande la première fois une permission de plus à votre compte associé, créer des études et
des diffusions (la page de Lichess s'ouvre pour cela), ou associe le compte avec elle ; le jeton collé dans la carte
lichess ci-dessus sert quand aucun compte n'est associé. Ensuite, les parties vont à la diffusion comme décrit plus
haut, et un bandeau sous l'en-tête dit combien de parties ont été envoyées et quand la dernière l'a été, avec *Ouvrir
sur lichess.org* et *Arrêter*.

### Un match par équipes à l'antenne
<!-- en: a-team-match-on-the-air fd32027f -->

Un match par équipes montre le score des équipes partout : dans l'en-tête de la page web et au-dessus de son
classement (avec le score % de l'équipe A, l'Elo ± et la LOS), dans `standings.html` (les équipes, puis les moteurs de
chaque équipe face à ceux de l'autre équipe), dans `tournament.json` et `state.json` (`teams`, `team_elo`,
`team_elo_error`, `team_los`), et dans le tableau croisé TLCS, sous forme d'une ligne sous le tableau (« Lynx 17½ -
18½ Otter · 48.6 % · Elo -9.7 ± 31.2 »). Ses parties portent les balises `WhiteTeam` et `BlackTeam` dans les fichiers
PGN, que les exports gardent.

### Mettre la page web sur internet
<!-- en: putting-the-web-page-on-the-internet ec2bc274 -->

La page web peut être suivie de n'importe où sans ouvrir de port dans le routeur : cochez *Publier sur internet* sous
*Page web* dans l'onglet *Diffusion*. Pendant qu'un tournoi tourne, RookStudio ouvre un tunnel SSH (libssh2,
intégré au programme) vers un service de tunnel, qui donne à la page une adresse https publique ; rien n'a besoin
d'être installé.

- *localhost.run* (le défaut) : gratuit, sans compte. Ses adresses changent de temps en temps, et son débit est
  limité ; la page et son état sont envoyés compressés, si bien que cela compte peu. Sa clé d'hôte est connue de
  RookStudio : une connexion à quoi que ce soit d'autre est refusée.
- *Un autre serveur SSH* : son hôte, son port et son utilisateur, et le port qu'il ouvre pour la page (comme le
  demanderait `ssh -R REMOTE_PORT:localhost:PORT user@host` ; 0 le laisse choisir). Seuls les serveurs qui laissent
  entrer l'utilisateur sans clé ni mot de passe peuvent être utilisés (authentification « none »), et ils doivent
  proposer curve25519-sha256, une clé d'hôte RSA de 2048 à 4096 bits, et AES (GCM ou CTR). La clé du serveur est
  approuvée la première fois et gardée dans le profil (`known_hosts.json`) ; si elle change, le tunnel s'arrête et le
  dit, et *Faire confiance à la nouvelle clé* sert quand le propriétaire du serveur confirme qu'elle a changé.

L'onglet montre l'état (connexion, à l'antenne avec le nombre de connexions, reconnexion, ou une erreur) et, une fois
connue, l'adresse publique avec *Copier*, *Ouvrir* (pour voir la page comme les spectateurs) et un QR code pour un
téléphone (clique dessus pour l'agrandir). Le tunnel se reconnecte de lui-même après un échec, en attendant un peu plus
longtemps chaque fois, et montre la nouvelle adresse si elle a changé. Il s'arrête avec la page web ou avec le tournoi.

D'autres tunnels fonctionnent aussi, lancés à part : avec celui de Cloudflare, par exemple, activez la page web (port
8080 ici) et lancez `cloudflared tunnel --url http://localhost:8080` ; il affiche une adresse comme
`https://some-words.trycloudflare.com`. ngrok, tailscale funnel ou un reverse proxy comme nginx, également sous un
chemin à lui (`location /live/ { proxy_pass http://localhost:8080/; }`), fonctionnent de la même façon.

La page est en lecture seule : elle ne répond qu'aux requêtes GET pour la page, son état et le fichier PGN, jamais à
un fichier qu'une requête nomme, et rien en elle ne change le tournoi. Chaque requête reçoit une réponse séparée, 32 à
la fois au plus, et doit arriver en moins d'une seconde et recevoir sa réponse en moins de dix, si bien qu'un
visiteur lent ou muet ne bloque personne d'autre ; derrière le tunnel, la connexion de chaque spectateur compte pour
l'une d'elles : 40 sont relayées à la fois, autant attendent leur tour, et les suivantes sont refusées ; un spectateur
qui envoie plus que ce que la page accepte est déconnecté, lui seul. Deux téléchargements du fichier PGN se font à la
fois, et il est demandé au suivant de revenir un instant plus tard. L'état n'est jamais mis en cache, par le tunnel
non plus, si bien que les spectateurs voient les parties au fur et à mesure ; la page est gardée par le navigateur et
revérifiée à chaque chargement. Les spectateurs affichés dans l'onglet *Diffusion* sont comptés d'après les requêtes
que font les pages, si bien que le compte est juste derrière un tunnel aussi.

Les spectateurs voient le nom du tournoi, les noms des moteurs, leurs classements, recherches et anomalies, les
ouvertures et le fichier PGN des parties jouées. Les dossiers et les fichiers des moteurs restent privés. Sans
interface :

```
rookstudio --run FOLDER --tunnel                      # localhost.run, the address printed on the console
rookstudio --run FOLDER --web 8080 --tunnel ssh://user@host[:port][/remote_port]
```

### Où les spectateurs discutent
<!-- en: where-the-viewers-talk e66bf5c5 -->

La page n'a pas de discussion à elle ; elle renvoie là où la discussion a lieu. Un *Lien de discussion* sous *Page web*
(une invitation Discord, une chaîne Twitch, un fil de forum ; https seulement, tout le reste est refusé avec un
message sous le champ) met dans l'en-tête de la page un bouton *Chat* qui l'ouvre dans un nouvel onglet. Pendant que
les parties sont envoyées à lichess, la page renvoie aussi à la ronde lichess, qui a sa propre discussion.

Un *ID du serveur Discord* ajoute un onglet *Discord* à côté d'*Event*, avec le widget de serveur de Discord lui-même
dans le thème clair ou sombre de la page : le nom du serveur, les membres en ligne, ses salons vocaux et un bouton
*Join*, pas les messages. Le propriétaire du serveur l'active dans Paramètres du serveur, Widget (« Activer le widget
du serveur »), qui montre aussi l'ID du serveur à copier (17 à 20 chiffres) ; avec le mode développeur activé, un clic
droit sur l'icône du serveur donne aussi *Copier l'identifiant du serveur*. Le widget n'est chargé depuis discord.com
qu'une fois qu'un spectateur ouvre l'onglet, et Discord voit alors la visite de ce spectateur (son adresse, son
navigateur, sa connexion Discord s'il en a une) ; sans ID, la page ne contacte personne d'autre que RookStudio. Les
liens de discussion et de lichess n'envoient rien tant qu'un spectateur ne clique pas dessus, et alors pas de
référent. Un fichier de configuration lancé sans interface (`--run SETUP.json`) prend les deux dans `web_chat_link` et
`web_discord_id`.

## Mode sans interface
<!-- en: headless-mode a3cec26b -->

```
rookstudio --run TOURNAMENT_FOLDER     # resume a tournament
rookstudio --run SETUP.json            # create one from a setup or template file, with the profile's engines
```

Aucune fenêtre n'est ouverte ; la version, puis la progression, sont affichées dans la console, avec les essais d'un
moteur qui ne démarre pas, le moteur mis de côté (avec son journal moteur) ou revenu, comme dans la fenêtre, et le
classement toutes les 20 parties et à la fin (un match par équipes : les scores des équipes, puis les moteurs de chaque
équipe face à ceux de l'autre), et, à la fin d'un tournoi, la ligne des copies du classement (parties, nulles,
cadence, livre et événement). **Ctrl+C** arrête après les parties en cours et le tournoi peut être repris plus
tard, depuis la ligne de commande ou l'interface graphique. Codes de sortie : 0 terminé, 1 erreur pendant le jeu,
2 rien à lancer, 3 arrêté avant la fin (par Ctrl+C, ou parce qu'il ne reste rien à jouer sans un moteur qui ne démarre
pas). Le
budget de mémoire et les GPU des **Réglages** du profil s'y appliquent aussi.

`--detach` le joue plutôt en arrière-plan : la commande rend la main aussitôt, et le tournoi continue sans terminal ;
la fenêtre le montre (elle s'y connecte) quand elle s'ouvre avec le même profil, et `--attach` dialogue avec lui :

```
rookstudio --run FOLDER --detach         # in the background, on a local socket
rookstudio --attach FOLDER               # its control channel on the standard input and output
```

La fenêtre pilote chaque tournoi de la même façon : `--run FOLDER --control socket` (ou `--control stdio`) le joue sans
rien afficher, en échangeant des lignes JSON avec la fenêtre : les événements du tournoi (son état, chaque ligne du
journal, les parties en cours coup par coup, chaque partie enregistrée, son journal, sa fin) et les commandes de la
fenêtre (pause, reprise, arrêt, modifications, la fin d'une partie, sa part de la machine avec
`--allowance THREADS:MEMORY_MB:GPUS:ONE`). La première ligne dans chaque sens est un bonjour,
`{"hello": {"protocol": 1, ...}}` ; un script passant par `--attach` reçoit le bonjour et les événements du tournoi, et
peut envoyer des commandes comme `{"c": "pause"}`. Une seule fenêtre (ou un seul script) à la fois dialogue avec un
tournoi ; `--attach` le lâche quand son entrée standard se termine ou que sa sortie n'est plus lue, si bien qu'un
script garde son entrée ouverte pendant qu'il lit les réponses.

Le tournoi peut être diffusé en même temps, comme depuis l'onglet *Diffusion* :

```
rookstudio --run FOLDER --tlcs 16001             # a TLCS server on UDP port 16001
rookstudio --run FOLDER --tlcs 16001 --tlcs-lanes  # one port per game: 16001, 16002…
rookstudio --run FOLDER --web 8080               # the web page on http://<this machine>:8080/
rookstudio --run FOLDER --tunnel                # the web page on the internet (serves it too, --web's port or 8080)
rookstudio --run FOLDER --live-files [DIR]       # live.pgn, standings.html, tournament.json ("live" by default)
rookstudio --run FOLDER --lichess new            # a new lichess broadcast; or --lichess ROUND_URL|ROUND_ID
```

`--lichess` prend le jeton dans la variable d'environnement `FCG_LICHESS_TOKEN`, ou celui du profil.

Les options peuvent être combinées. Un fichier de configuration enregistré avec la diffusion activée diffuse de la même
façon sans elles. Pour des spectateurs hors du réseau local, ouvrez les ports dans le routeur : TLCV et node-tlcv se
connectent au port TLCS. Pour la page web, un tunnel évite d'ouvrir un port (voir
[Mettre la page web sur internet](#mettre-la-page-web-sur-internet)).

## Machines
<!-- en: machines 4d8fbfef -->

D'autres ordinateurs sur lesquels faire tourner des tournois : une machine de test, un serveur, un second PC.
**Réglages** > *Machines* les liste. Une machine est jointe par SSH : rien n'a besoin d'y être ouvert à part son
serveur SSH, et le programme ne garde rien de secret.

### Ajouter une machine
<!-- en: adding-a-machine 61cfa111 -->

*Ajouter une machine*, puis sur sa carte :

- *Nom*, *Hôte* (son nom sur le réseau, ou son adresse), *Port* (22) et *Utilisateur*, le compte sous lequel ses
  tournois tournent ;
- *Connexion avec* : l'*Agent SSH* (ssh-agent sous Linux et macOS, Pageant ou le service *OpenSSH Authentication
  Agent* sous Windows ; ajoutez-y votre clé avec `ssh-add`), ou un *Fichier de clé*, RSA ou Ed25519
  (`~/.ssh/id_ed25519`). La phrase de passe d'un fichier de clé est demandée une fois par session : elle reste en
  mémoire et n'est jamais écrite nulle part. La machine doit connaître la clé : sa moitié publique (`id_ed25519.pub`)
  va dans `~/.ssh/authorized_keys` sur la machine (`ssh-copy-id user@host` l'y met), ou, pour un administrateur d'une
  machine Windows, dans `C:\ProgramData\ssh\administrators_authorized_keys` ;
- *Dossier là-bas* : le dossier de RookStudio sur la machine, pour le programme, ses tournois, ses livres et ses
  tables, relatif au dossier personnel de l'utilisateur (`rookstudio` par défaut) ou absolu (`/srv/fcg`, `D:\fcg`) ;
- *Budget* : les cœurs et la mémoire que les tournois de la machine, et les moteurs des tournois de cet ordinateur qui y
  tournent, peuvent utiliser à la fois ; 0 prend ce que le test a trouvé, tous les threads sauf un et 80 % de la
  mémoire.

*Tester la connexion* se connecte, puis indique le système de la machine, ses threads, sa mémoire, l'espace libre là où
se trouve son dossier, et si RookStudio y est installé, dans quelle version. La première connexion montre la clé
d'hôte de la machine (son empreinte SHA256) et lui fait confiance dès lors (`known_hosts.json` dans le profil, celui du
tunnel de diffusion aussi). Quand la clé change plus tard, rien n'est envoyé et la carte le dit, avec *Faire confiance
à la nouvelle clé* pour une machine qui a été réinstallée. Chaque échec nomme la machine et ce qu'il faut faire : l'hôte
qui ne peut pas être joint, une clé que la machine refuse (et où va sa moitié publique), une phrase de passe qui n'est
pas la bonne, aucun agent en cours.

*Installer RookStudio* (*Mettre à jour RookStudio* une fois qu'il y est) copie le programme dans le dossier de la
machine par SFTP, puis vérifie qu'il y démarre (`rookstudio --version`). Il copie ce programme-ci quand la machine a
le même système (Linux x86-64 vers Linux x86-64) ; pour un autre, une machine Windows depuis Linux par exemple,
téléchargez la version pour ce système et choisissez son programme sur la carte (*RookStudio pour Windows x86_64*). Une
copie coupée par le réseau reprend là où elle s'est arrêtée.

### Moteurs sur une machine
<!-- en: engines-on-a-machine 4b00e462 -->

*Moteurs sur cette machine* : les moteurs de la bibliothèque que la machine a, chacun avec son chemin là-bas
(`/opt/engines/stockfish`, `C:\Engines\sf.exe`). *Vérifier les moteurs* vérifie chaque chemin : le programme est là,
peut être lancé, et répond à `uci` (`xboard` pour un moteur WinBoard) en moins de 10 secondes. La marque à côté, et son
infobulle, disent ce qui a été trouvé : le nom du moteur, ou pourquoi il ne tourne pas (manquant, non exécutable, fait
pour un autre système, muet).

Un moteur absent de la machine y est copié avec *Copier…* sur sa ligne (ou *Copier \<moteur\> sur \<machine\>* dans la
palette de commandes, ou le bouton d'un lancement refusé parce qu'un moteur n'a pas de chemin là-bas). Le panneau qui
s'ouvre dit d'abord ce qui part : le programme, sa taille et le système pour lequel il est compilé, lu dans ses
premiers octets (un programme Windows, un programme Linux ou macOS, universel ou non, ou un script). Un programme que
la machine ne peut pas lancer est refusé avant que quoi que ce soit soit envoyé, en disant quelle compilation choisir :
« Alpha est un programme Windows ; tc-box tourne sous Linux : choisissez la compilation Linux d'Alpha ». L'architecture
compte aussi (x86-64 ou arm64) ; une compilation x86-64 sur un Mac arm64 ne tourne que sous Rosetta, et un format que
le programme ne connaît pas est copié quand même : les deux sont signalés, pas refusés. Un script ne va que sur une
machine Linux ou macOS, et seulement quand l'interpréteur de sa première ligne (`python3`, `/bin/sh`) y est.
*Choisir la compilation \<système\> de \<moteur\>…* prend un autre fichier de cet ordinateur, la compilation Windows du
moteur par exemple, le vérifie de la même façon, et le garde pour cette machine : les comparaisons et remplacements
suivants l'utilisent, pas le programme de la bibliothèque.

*Avec son dossier* copie tout le dossier du moteur à côté du programme (son dossier de travail, ou le dossier du
programme), pour un moteur qui a besoin de fichiers à côté de lui : ses réseaux, un livre. Le panneau compte d'abord
ses fichiers et leur taille, et nomme les options du moteur qui pointent à l'intérieur (`EvalFile` d'un réseau) : dans
un tournoi sur la machine, elles pointent vers la copie là-bas, et le dossier est le dossier de travail du moteur. Un
dossier de plus de 2000 fichiers n'est pas proposé (un programme dans `/usr/bin` n'est pas à copier avec son dossier),
un dossier `.git` est laissé de côté, et pour une machine Windows, un nom de fichier que Windows ne peut pas accepter
(`:`, `*`, `?`, un point final, `CON`, `NUL`...) est nommé et arrête la copie avant qu'elle commence. Les fichiers sont
copiés tels quels, fins de ligne comprises.

*Copier* envoie les fichiers par SFTP vers `engines/<engine>/` dans le dossier de la machine, en arrière-plan avec le
temps restant et *Annuler*, la copie reprenant là où elle s'est arrêtée après une coupure ; le SHA-256 de chaque fichier
est comparé à celui de cet ordinateur après la copie, et les fichiers déjà là et identiques ne sont pas renvoyés. Sous
Windows, le programme garde ou reçoit son `.exe` ; ailleurs, il est rendu exécutable (`chmod 755`). Puis le chemin du
moteur sur la machine est réglé sur la copie et vérifié comme le fait *Vérifier les moteurs*. Sur un Mac, un programme
copié depuis un autre ordinateur, s'il ne démarre pas, peut avoir besoin d'une signature ou de sortir de la quarantaine
: le message donne les deux commandes à y lancer (`codesign -s -` et `xattr -d com.apple.quarantine`) ; le programme ne
les lance pas lui-même.

La colonne *Compilation* compare le moteur de là-bas avec celui de cet ordinateur, par leur SHA-256 (*Vérifier les
moteurs* et *Comparer* le font, le programme de cet ordinateur étant haché une fois jusqu'à ce qu'il change) : *même
compilation que cet ordinateur*, ou *une autre compilation là-bas*, avec *Remplacer par celui de cet ordinateur*.
Remplacer copie le programme de cet ordinateur dans le dossier du moteur, dans le dossier de la machine, et y fait
pointer le moteur : un programme situé ailleurs sur la machine (`/opt/engines/stockfish`) n'est jamais écrasé, il
reste tel qu'il était.

### Livres et tables sur une machine
<!-- en: books-and-tablebases-on-a-machine 8542f2e7 -->

*Vérifier ce que la configuration utilise* compare le livre d'ouvertures et les livres propres des participants de la
configuration avec le dossier des livres de la machine, par taille et SHA-256 (un livre du même nom mais d'un autre
contenu n'est pas le même livre), et les fichiers Syzygy de 6 pièces au plus de la configuration avec le dossier des
tables de la machine, par nom et taille. *Envoyer les fichiers manquants* copie ce qui manque ou diffère, en
arrière-plan, avec le temps restant ; chaque livre est vérifié par son hachage une fois copié, chaque table par sa
taille, et une copie interrompue reprend. Les tables de 7 pièces ne sont pas proposées : elles occupent des
téraoctets. Un tournoi ne démarre pas sur une machine sans son livre ; des tables manquantes sont un avertissement
(l'adjudication et les moteurs s'en passent).

### Un tournoi sur une machine
<!-- en: a-tournament-on-a-machine 9c52bc25 -->

Dans la configuration, *Jouer sur* (dans *Parallélisme*) choisit où le tournoi joue : *Cet ordinateur*, ou une
machine. *Lancer* l'y prépare alors : RookStudio doit y être installé dans cette version (sinon *Mettre à jour
RookStudio*), chaque moteur doit avoir son chemin sur la machine (sinon le lancement propose *Copier \<moteur\> sur
\<machine\>…*), et les livres de la configuration doivent être dans son dossier des livres (sinon le lancement dit lequel
manque, et *Envoyer les fichiers manquants* l'y met) ; des tables manquantes ne sont qu'un avertissement. Le tournoi
reçoit son dossier dans `tournaments/` du dossier de la machine, avec les moteurs, les livres et les tables à leurs
chemins là-bas, et son processus y démarre hors de la session SSH (`rookstudio --run <folder> --detach`) : il
joue quoi qu'il arrive à la fenêtre ou au réseau. La fenêtre le suit comme un tournoi de cet ordinateur : Direct,
Parties, le classement, la pause, l'arrêt et les modifications, par le canal de contrôle de son processus
(`rookstudio --attach <folder>` par SSH).

Sa carte sur la page Tournois dit *Sur \<machine\>*, et *Connexion à \<machine\>…* pendant que la connexion est coupée : la
fenêtre se reconnecte d'elle-même, en attendant un peu plus après chaque échec, et reprend les événements là où sa copie
s'était arrêtée. Le journal et les fichiers PGN sont recopiés dans le dossier du tournoi ici au fur et à mesure qu'ils
grandissent, toutes les quelques secondes, pour que Classements, les exports et la liste de contrôle avant envoi les
lisent ; le dossier de la machine reste la référence (`machine.json` ici dit quelle machine et quel dossier). Fermer la
fenêtre le laisse jouer là-bas ; le lancement suivant le montre de nouveau. *Reprendre* sur un tournoi interrompu d'une
machine le reprend là-bas. Le budget de la machine (ses cœurs et sa mémoire) est partagé par ses propres tournois,
séparément de celui de cet ordinateur. Un tournoi joue sur une seule machine : ses parties ne sont pas réparties sur
plusieurs.

Une machine a besoin d'un serveur OpenSSH (Linux, macOS, BSD ; Windows 10 1809 et ultérieur), avec une clé d'hôte RSA ou
Ed25519 et SFTP, tous deux présents par défaut. Les commandes passent par `sh` quel que soit le shell de l'utilisateur
(fish ou csh conviennent), et par cmd sous Windows, le shell par défaut de son serveur OpenSSH.

### Moteurs joués depuis cet ordinateur
<!-- en: engines-played-from-this-computer 6334eb13 -->

Un moteur de la bibliothèque peut tourner sur une machine pendant que le tournoi joue ici : un moteur GPU sur la machine
à GPU, un moteur compilé pour un autre système, une machine réservée à un moteur. Sur sa carte, *Tourne sur* choisit
*Cet ordinateur* ou une machine ; *Programme là-bas* et *Dossier de travail là-bas* sont alors des chemins sur la
machine (vide : le dossier du programme là-bas), et les boutons *…*, ceux des options qui nomment un fichier compris,
parcourent les fichiers de la machine. Dès qu'il y a des machines, *Ajouter…* propose *Un programme sur \<machine\>…*,
*Importer…* propose *Tous les moteurs d'un dossier sur \<machine\>…*, et *Ajouter un moteur…* de la machine propose *Un
programme là-bas…*. Le moteur est lu, vérifié, et joué dans la console, le test rapide et les tournois comme l'est un
moteur de cet ordinateur. Son chemin est aussi celui de la liste des moteurs de la machine, et le SHA-256 de son
programme là-bas dit quand il a été recompilé (Δ, relu).

La machine doit avoir été testée une fois (*Tester la connexion*), pour que sa clé d'hôte soit connue : un moteur ne se
connecte jamais à une machine dont la clé n'a pas été montrée et acceptée. La phrase de passe de la clé, si elle en a
une, est demandée une fois par session, avant la première lecture ou le lancement, et gardée en mémoire : le processus
du tournoi la reçoit de la fenêtre et la garde, pour que le tournoi continue de jouer une fois la fenêtre fermée.
`--run` dans un terminal ne la demande pas : là, utilisez l'agent SSH.

Chaque moteur est lancé par un relais, `rookstudio --remote-engine <key>`, que sert le processus qui le fait jouer :
une connexion SSH à la machine pour dix moteurs au plus (le `MaxSessions` d'un serveur OpenSSH), chaque moteur étant
lancé depuis son dossier là-bas. Un moteur dont le relais disparaît est arrêté là-bas aussi, par son identifiant de
processus, quand il ne s'arrête pas de lui-même (sous Windows, avec le cmd qui l'a lancé, dont PowerShell donne
l'identifiant).

*Vérifier* mesure l'aller-retour jusqu'à la machine, la médiane de quelques `isready`. La pendule le compte : le résumé
de la configuration avertit quand il prend plus de 5 % de l'incrément, ou du temps dont dispose un coup sans incrément,
avec *Mettre une marge de … ms* (deux fois l'aller-retour). Une machine jamais testée arrête le lancement, de même qu'un
tournoi qui joue sur une autre machine que celle du moteur (un tournoi qui joue sur la machine du moteur l'y fait jouer
comme son propre moteur).

Pendant que le tournoi joue, la page Tournois a une ligne *Machines* sous les cœurs : chaque machine, connectée et ce
qui y joue, ou depuis quand elle ne répond pas. Une machine qui ne répond pas fait une seule entrée sous *À traiter* :
les parties de ses moteurs sont mises de côté et réessayées, les autres continuent, avec *Réessayer* et *Tester
\<machine\>*. Une partie qu'un moteur a perdue parce que sa connexion s'est rompue (sa fin étant une déconnexion) est
annulée et rejouée, écrite dans le journal avec sa raison (`connection to its machine lost: <machine>`) ; *Santé* la
compte à part, pas comme un plantage du moteur. Une machine coupée plus de trois fois en une heure voit ses moteurs mis
de côté. Les cœurs, la mémoire et les GPU de cet ordinateur ne comptent pas les moteurs sur des machines, seulement
leurs relais : chaque moteur compte dans le budget de sa machine, partagé avec les tournois qui y jouent, et une partie
attend tant que la machine de son moteur est pleine. La ligne *Machines* montre les cœurs en usage du budget de chaque
machine.

### Une machine Windows
<!-- en: a-windows-machine cd5493d1 -->

Windows 10 (1809 et ultérieur) et Windows 11 contiennent un serveur OpenSSH, non installé par défaut. Dans PowerShell,
en administrateur :

```powershell
Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0
Start-Service sshd
Set-Service sshd -StartupType Automatic
```

L'installation ouvre le port 22 dans le pare-feu. Mettez ensuite votre clé publique dans
`C:\Users\<user>\.ssh\authorized_keys`, ou, pour un compte du groupe Administrateurs, dans
`C:\ProgramData\ssh\administrators_authorized_keys`, que seuls les Administrateurs et SYSTEM peuvent lire (les groupes
sont désignés par leurs SID, les mêmes dans toutes les langues de Windows) :

```powershell
icacls C:\ProgramData\ssh\administrators_authorized_keys /inheritance:r /grant "*S-1-5-32-544:F" /grant "*S-1-5-18:F"
```

Gardez cmd comme shell du serveur : RookStudio parle cmd, pas PowerShell (si une valeur `DefaultShell` a été créée
sous `HKEY_LOCAL_MACHINE\SOFTWARE\OpenSSH`, supprimez-la). Sur la carte de la machine, choisissez le `rookstudio.exe` de
la version Windows, puis *Installer RookStudio*.

## Fichiers
<!-- en: files d79e45d8 -->

Tout se trouve dans le dossier du profil : `~/.local/share/rookstudio/` sous Linux,
`%APPDATA%\rookstudio\` sous Windows, `~/Library/Application Support/rookstudio/` sous macOS.
Les fichiers que le programme crée ne sont pas modifiables par les autres utilisateurs, et `settings.json` n'est
lisible que par son propriétaire dès qu'il contient un jeton lichess. **Réglages** montre le dossier du profil, avec
*Ouvrir le dossier*.

### Mode portable
<!-- en: portable-mode 228dba26 -->

Avec un fichier nommé `portable` (vide, sans extension) à côté du programme (à côté de `rookstudio.exe` ou de
`rookstudio`, à côté de `RookStudio.app` sous macOS), le profil est à la place le dossier `data` à côté du
programme, et le dossier des tournois par défaut est `data/runs` : rien n'est écrit ailleurs, sauf dans les dossiers
choisis pour les tournois, les exports et autres. Les chemins de ce qui se trouve dans le dossier du programme
(moteurs, livres, tables, suites de tests, fichiers PGN des classements et de la configuration, dossiers choisis) sont
gardés relatifs à lui dans les fichiers du profil, si bien que le dossier entier peut être déplacé, copié sur une
autre machine ou lancé depuis une clé USB, quelle que soit sa lettre de lecteur, et ses moteurs sont retrouvés.
**Réglages** affiche *Mode portable* à côté du dossier du profil. Pour reprendre un profil existant, copiez ses
fichiers dans `data`. `--profile` choisit toujours un autre dossier, hors du mode portable. Un tournoi garde les
chemins des moteurs du moment de sa création : reprenez un tournoi inachevé avant de déplacer le dossier. Sous macOS,
retirez d'abord la quarantaine (voir le README) : sinon macOS lance l'application depuis un emplacement temporaire, où
le fichier `portable` n'est pas.

### Le dossier du profil
<!-- en: the-profile-folder 2259128b -->

- `engines.json` : la bibliothèque de moteurs, et `engines.json.bak` sa version précédente, lue si la première est
  perdue ;
- `setup.json` : la dernière configuration ; `profiles.json` : vos profils des sections de la configuration ;
  `templates/*.json` : les modèles enregistrés ; `queue.json` : la file d'attente ;
- `book-cache/` : les livres PGN transformés en livres Polyglot pour les livres propres des participants (supprimés
  après 30 jours sans usage) ;
- `layout.ini` : la disposition de la fenêtre et les panneaux de l'espace de travail ; `layouts.json` : les
  dispositions enregistrées par nom ; `rookstudio.log` : le journal de la dernière session ;
- `suite.json` : la dernière configuration de la page Suites ; `suites/<suite>-<date>.json` : les passages de suites
  de tests terminés ;
- `board.json` : les réglages de l'analyse et des parties de la page Échiquier ; `analyses/*.json` : les parties
  analysées coup par coup, un fichier chacune ; `games/*.pgn` : les parties jouées depuis la page Échiquier ;
- `settings.json` : le dossier des tournois, quand un autre a été choisi dans **Réglages**, *Rendu logiciel*, le
  dossier de *Tous les moteurs d'un dossier…*, le testeur et le lieu d'*Exporter pour une liste de classement…*, le
  jeton lichess, la taille et la position de la fenêtre, la largeur du panneau du guide, la carte des premiers pas
  masquée, la recherche de nouvelle version (voulue ou non, sa dernière date, la version trouvée, l'avis masqué),
  l'apparence (couleurs de l'échiquier, pièces, sons des coups), et le budget de la machine (cœurs, mémoire et GPU pour
  les tournois, *Lancer quand des cœurs sont libres*) ;
- `logos/` : les logos des moteurs, copies des images choisies sur leurs fiches ;
- `machines.json` : les machines distantes des **Réglages** (leur adresse, leur dossier, leurs budgets, les chemins
  des moteurs et ce que le dernier test a trouvé ; pas de phrase de passe), et `known_hosts.json` les clés d'hôte
  approuvées, des machines et du tunnel ;
- `running.json` : les tournois qui jouent en ce moment, avec leurs poids, chacun retiré quand il s'arrête ; trouvé au
  lancement, il dit quoi montrer de nouveau (un tournoi qui a continué de jouer sans la fenêtre) ou reprendre ;
- `runs/` : les tournois, à moins qu'un autre dossier ait été choisi (voir
  [Le dossier d'un tournoi](#le-dossier-dun-tournoi)) ;
- `databases.json` : vos bases, et `databases/` les dossiers de celles créées ici (`Name.fcgdb`) ; `searches.json` :
  les recherches gardées ; `repertoires/` : vos répertoires, un fichier PGN chacun ;
- `recent.json` : la partie de la page Échiquier et les parties récentes, avec leurs modifications non enregistrées ;
- `engines/` : les moteurs populaires téléchargés, chaque version dans un dossier à part ;
- `assistant.json` : les réglages de l'assistant, et `models/` son modèle ;
- `lichess-account.json` : le compte Lichess associé, ses permissions et son jeton (un fichier lisible par vous seul) ;
  `lichess-cache/answers.db` : les réponses des tables, du cloud et de l'explorateur de Lichess, pour qu'une position ne
  soit demandée qu'une fois (une base SQLite ; les fichiers d'une version précédente, un par position, sont lus une fois
  et laissés en place).

### Le dossier d'un tournoi
<!-- en: a-tournaments-folder 2189632d -->

`runs/<date>_<A>_vs_<B>/` pour un match, `runs/<date>_<name>/` pour un tournoi (dans `runs/` ou le dossier choisi), un
dossier chacun, qui peut être déplacé, copié, zippé et envoyé :

- `tournament.json` : le format, les participants (moteurs copiés avec leurs options) et les conditions ;
- `setup.json` : la configuration de la page *Nouveau tournoi* dont il est parti, que lisent *Cloner* et *Relancer
  avec…* (voir [File d'attente et relance](#file-dattente-et-relance)) ; un tournoi lancé par une version plus
  ancienne n'en a pas ;
- `journal.jsonl` : tout ce qui s'est passé depuis, une ligne par événement (paires de parties commencées, parties
  terminées, modifications, appariements des suisses et des KO) ; avec les fichiers PGN, c'est ce que lit une reprise.
  Une partie est sur le disque avant sa ligne, si bien qu'une coupure de courant fait perdre au plus les parties en
  cours. Le texte d'une partie vers lequel aucune ligne ne pointe (une partie abandonnée par une modification pendant
  qu'elle était enregistrée, ou laissée par un plantage) est remplacé par des lignes vides, si bien que les autres
  visionneuses PGN ne montrent que les parties du tournoi ;
- `tournament.lock` : tenu par le programme qui joue le tournoi ; un autre programme qui ouvre le dossier ne fait que
  le montrer ;
- `<name>.pgn` : commentaires des coups dans le style cutechess / fastchess, `{+0.35/18 1.234s}`, avec le score du
  point de vue du camp qui a joué ; les parties dans l'ordre où elles se sont terminées (le journal retrouve chacune par
  sa place dans le fichier ; *Exporter tout…* dans l'onglet *Parties*, et le fichier d'*Ajouter aussi chaque partie à*,
  suivent le calendrier) ;
- `<name>-chessbase.pgn` : `{[%eval 0.35,18] [%clk 0:00:59.200] [%emt 0:00:01.234]}`, avec l'évaluation du point de
  vue des Blancs, telle que la lisent ChessBase / Fritz et Lichess ;
- `<name>` est le nom du tournoi au moment de sa création (le renommer plus tard garde les fichiers), avec les
  caractères que Windows n'autorise pas remplacés par `_` et coupé à 64 octets ; `tournament.json` enregistre les deux
  noms. Un tournoi sans nom, un tournoi plus ancien, ou un match importé de la 0.2.x a `games.pgn` et
  `games-chessbase.pgn` ;
- `lichess.json` : la diffusion et la ronde lichess où sont allées ses parties (pas de jeton) ;
- `processor.tsv` : le temps processeur qu'ont utilisé les moteurs de chaque partie, pour l'*Utilisation du
  processeur* d'un tournoi repris ;
- `rookstudio.log` : le journal des processus qui l'ont joué (chaque tournoi joue dans son propre processus) ;
  `control.json`, pendant qu'un processus le joue : où est son socket local (`control.sock` dans le dossier, ou dans
  le dossier d'exécution de l'utilisateur quand ce chemin est trop long ; un tube nommé sous Windows), et quel
  processus écoute ;
- `logs/game-N.log` : chaque ligne échangée avec les deux moteurs pendant la partie N (le numéro affiché dans l'onglet
  *Parties*), avec l'heure à laquelle elle a été envoyée ou lue (`W>` envoyée au moteur des Blancs, `W<` lue sur sa
  sortie, `W!` lue sur sa sortie d'erreur : assertions, messages de plantage), pour les parties perdues au temps, par un
  plantage, un blocage ou un coup illégal (ou toutes les parties, si on le demande). Les 300 premières lignes de chaque
  moteur et les 5000 dernières lignes de la partie sont gardées, dans l'ordre où elles sont venues. C'est ce dont
  l'auteur d'un moteur a besoin pour reproduire un bug. Pour un moteur WinBoard, il montre le côté UCI ;
  `FCG_WB2UCI_LOG` donne le côté WinBoard ;
- `logs/start-<engine>.log` : le dernier essai raté de lancer un moteur qui ne démarre pas : son programme, l'erreur,
  et les lignes échangées avec les moteurs de cette partie jusque-là (voir
  [Un moteur qui ne démarre pas](#un-moteur-qui-ne-démarre-pas)).

Un dossier reçu de quelqu'un d'autre peut être ouvert sans risque : le fichier d'*Ajouter aussi chaque partie à* doit
être un fichier `.pgn` (un autre nom est ignoré, avec un avertissement), et un dossier dont le journal, les fichiers
PGN ou le fichier de verrou sont des liens symboliques n'est pas ouvert en écriture, si bien qu'il ne peut pas faire
écrire le programme en dehors de lui. Le reprendre lance les moteurs que nomme son `tournament.json`, comme le fait
tout tournoi.

Les matchs joués avec la version 0.2 apparaissent sur la page Tournois : *Les importer* en fait des tournois terminés.

## Ligne de commande
<!-- en: command-line ab7d1780 -->

```
rookstudio [--profile DIR] [--autostart] [--size WxH] [--software]
           [--shot FILE.png[@WINDOW[@SECONDS]]]... [--select-game N] [--focus WINDOW]
           [--quit-after SECONDS]
rookstudio [--profile DIR] --run TOURNAMENT_FOLDER|SETUP.json [--tlcs UDP_PORT [--tlcs-lanes]]
           [--web TCP_PORT] [--tunnel [localhost.run|ssh://USER@HOST[:PORT][/REMOTE_PORT]]] [--live-files [DIR]] [--lichess ROUND_URL|ROUND_ID|new]
           [--control stdio|socket] [--detach] [--allowance THREADS:MEMORY_MB:GPUS:ONE]
rookstudio --attach TOURNAMENT_FOLDER
rookstudio --version
```

- `--profile DIR` utilise un autre dossier de profil ;
- `--autostart` lance la configuration enregistrée au démarrage (plutôt que de reprendre le tournoi qui était en
  cours, voir [Pause, arrêt et reprise](#pause-arrêt-et-reprise)) ;
- `--size WxH` ouvre la fenêtre à cette taille, centrée, plutôt que comme elle a été laissée, et ne touche pas à la
  taille et à la position gardées pour le lancement suivant ;
- `--software` fait dessiner la fenêtre par le processeur (le rendu logiciel de SDL) plutôt que par OpenGL, comme le
  fait *Rendu logiciel* dans **Réglages**, pour ce lancement (voir [Rendu de la fenêtre](#rendu-de-la-fenêtre)) ;
- `--shot` enregistre une capture d'écran de la fenêtre après le nombre de secondes donné (5 par défaut), avec WINDOW
  mis au premier plan, et quitte une fois toutes les captures faites. Il peut être répété. WINDOW est une page
  (`home`, `setup`, `engines`, `books`, `board`, `ratings`, `ratings-engine`, `ratings-h2h`, `ratings-progress`,
  `console`, `settings`) ou un onglet (`live`, `games`, `openings`, `standings`, `schedule`, `bracket`, `broadcast`).
  La souris est ignorée dans ce mode et, sous Linux, la fenêtre est rendue hors écran (aucune fenêtre n'apparaît ;
  réglez `SDL_VIDEODRIVER` pour passer outre) ; la fenêtre s'ouvre à la taille par défaut, ou à `--size`, et la taille
  et la position gardées ne sont pas touchées ;
- `--focus WINDOW` ouvre cette page ou cet onglet au lancement, ou : `engines-card` (la fiche du premier moteur),
  `engines-refresh` (*Actualiser : les nouveaux moteurs du dossier*), `engines-ratings=FILE` (l'aperçu de cette liste
  de classement), `setup-picker` et `setup-suggest` (le filtre de la bibliothèque avec le focus, ou les adversaires
  suggérés sélectionnés), `setup-open=ROW` et `setup-profiles=ROW` (une ligne de la configuration ouverte, ou sa liste
  de profils : `format`, `time`, `openings`, `adjudication`, `engines`, `concurrency`, `pgn`), `setup-book` (le livre
  propre du premier participant), `submission-export` (*Exporter pour une liste de classement…*), `ratings-players`
  (la fenêtre *Joueurs PGN…*), `clone=DIR` (la page *Nouveau tournoi* remplie par *Cloner* du dossier de ce
  tournoi), `palette[=TEXT]` (la palette de commandes, avec TEXT tapé dedans), `game-menu=N` (le
  menu de la partie N dans l'onglet *Parties*, un résultat choisi), `end-menu=N` (*Terminer avec un résultat* de la
  partie de l'emplacement N, à partir de 1), `big-screen[=N]` (le grand écran, de la partie de l'emplacement N),
  `live-back=N` (la partie suivie dans *Direct*, reculée de N demi-coups), `engines-console` (la console du premier
  moteur), `board-analyse` (la page Échiquier, analysée), `board=FILE` (un fichier PGN, FEN ou EPD sur la page
  Échiquier ; `board-analyse=FILE` analysé, `board-review=FILE` sa première partie analysée coup par coup),
  `board-edit` (l'éditeur de position), `board-play` et `board-play-start` (une partie entre les deux premiers
  moteurs, lancée), `machines` (la carte de la première machine distante dans **Réglages** ; `machines-test` testée,
  `machines-files` les livres et les tables de la configuration comparés avec elle), `guide[=ID]` (le panneau du guide,
  à la section ID), `guide-search=TEXT` (le panneau du guide, en train de chercher TEXT) ;
- `--select-game N` ouvre la partie N (dans l'ordre de fin) dans l'onglet *Parties* dès qu'elle existe ;
- `--quit-after SECONDS` arrête le tournoi et quitte ;
- `--run`, `--detach`, `--attach`, `--control`, `--allowance` : voir [Mode sans interface](#mode-sans-interface) ;
- `--version` affiche la version et le protocole du canal par lequel la fenêtre suit un tournoi distant (voir
  [Machines](#machines)), et quitte.

## Dépannage
<!-- en: troubleshooting e8c4882d -->

### Le programme ne démarre pas
<!-- en: the-program-does-not-start dc0a0128 -->

- **Windows dit que le programme n'est pas sûr, ou un antivirus le supprime.** Le programme n'est pas signé, si bien
  que Windows SmartScreen et certains antivirus s'en méfient. *Informations complémentaires*, *Exécuter quand même*
  le laisse démarrer ; on peut dire à un antivirus d'autoriser son dossier. Les versions sont compilées par GitHub
  Actions à partir des sources publiques.
- **macOS refuse de l'ouvrir.** Il n'est pas signé par un compte de développeur Apple : Contrôle-clic (clic droit)
  dessus, Ouvrir, puis Ouvrir de nouveau ; sur macOS 15 et ultérieur, essayez de l'ouvrir une fois, puis Réglages
  Système, Confidentialité et sécurité, Ouvrir quand même. Ou lance `xattr -dr com.apple.quarantine` sur le dossier
  décompressé.
- **Un message dit qu'aucune manière de dessiner la fenêtre ne fonctionne, ou la fenêtre reste noire.** Le pilote
  graphique n'a pas OpenGL 3.2 ou échoue : lancez avec `--software` (le processeur dessine la fenêtre), et si cela
  fonctionne, cochez *Rendu logiciel* dans **Réglages**. Sous Wayland sans pilote graphique, lancez avec
  `SDL_VIDEODRIVER=x11`. Voir [Rendu de la fenêtre](#rendu-de-la-fenêtre).
- **Le texte chinois s'affiche en carrés.** Le chinois a besoin d'une police du système : Microsoft YaHei sous
  Windows, Noto Sans CJK ou WenQuanYi sous Linux (installe `fonts-noto-cjk` ou un équivalent).

### Un moteur ne démarre pas
<!-- en: an-engine-does-not-start 202a67d4 -->

- **Sa vérification échoue, ou son tournoi dit qu'il ne démarre pas.** Lisez l'erreur sous le moteur, puis son journal
  moteur (*Journal moteur*, ou `logs/start-<engine>.log` dans le dossier du tournoi) : la sortie d'erreur du moteur
  nomme souvent le fichier manquant. Les causes habituelles : le programme a été déplacé (*Localiser…*), un réseau ou
  une bibliothèque introuvable (règle le dossier de travail, ou `EvalFile`, sur sa fiche), un programme compilé pour un
  autre processeur (une compilation qui utilise l'AVX-512 sur une machine qui ne l'a pas), un démarrage lent (augmente
  le *Délai de démarrage* sur sa fiche). Voir [Un moteur qui ne démarre pas](#un-moteur-qui-ne-démarre-pas).
- **Un moteur WinBoard ne part pas des positions du livre.** Un moteur du protocole 1 sans `setboard` ne peut partir
  que de la position initiale : donnez-lui un livre PGN (des coups), pas un livre EPD. Voir
  [Moteurs WinBoard](#moteurs-winboard).
- **Le tournoi refuse de démarrer : un moteur ne joue pas le Chess960.** Chaque moteur doit avoir l'option
  `UCI_Chess960` (UCI) ou la variante `fischerandom` (WinBoard) ; le résumé nomme ceux qui ne l'ont pas.

### Des parties sont perdues ou semblent fausses
<!-- en: games-are-lost-or-look-wrong 0a9cef29 -->

- **Un moteur perd au temps tôt dans ses parties.** Il est plus souvent mal réglé qu'il ne joue mal : trop de threads
  pour les cœurs dont disposent les parties, un hash trop grand pour être alloué à temps, un réseau chargé à chaque
  partie, un démarrage lent. Baissez ses `Threads` et son `Hash`, décochez *Relancer le moteur à chaque partie*,
  augmentez le *Délai de démarrage* ; la carte *Santé* et la colonne *TF* de la vue d'ensemble montrent les pertes au
  temps.
- **Les moteurs semblent plus lents qu'ils ne devraient.** Trop de parties à la fois : laissez le *Parallélisme* en
  automatique, et gardez parallélisme × threads dans la limite des cœurs physiques (une partie seule peut prendre tous
  les threads matériels). *Utilisation du processeur*, dans la
  vue d'ensemble, nomme un moteur qui utilise plus de cœurs que ses `Threads`, ou réfléchit sur le temps de son
  adversaire.
- **Le résumé avertit que la mémoire ne suffira pas.** Les tables de hachage des parties ne tiendraient pas dans la
  mémoire libre : baissez le `Hash` (dans *Réglages des moteurs*, ou celui du moteur qu'il nomme) ou le parallélisme.
- **Des fichiers de tables seraient manquants ou tronqués.** Un téléchargement s'est arrêté à mi-chemin, ou le dossier
  ne contient que des tables plus petites : téléchargez de nouveau les fichiers nommés dans l'infobulle, ou ramenez
  l'adjudication aux pièces trouvées (*Descendre à 5 pièces*).
- **Un livre contiendrait des positions illégales ou des doublons.** fastchess les écarte ; *Enregistrer une copie
  nettoyée…* sur la page Livres écrit un livre sans eux. Voir [Vérifier un livre](#vérifier-un-livre).
- **Une partie a été mal tranchée.** Clic droit dessus dans *Parties* ou *Calendrier* : la rejouer, l'annuler, ou fixer
  son résultat, avec la raison. Voir [Modifier un tournoi en cours](#modifier-un-tournoi-en-cours).

### Problèmes de diffusion
<!-- en: broadcasting 4a2e6916 -->

- **TLCV ou une autre visionneuse ne se connecte pas.** Lancez le tournoi (et son serveur TLCS) avant la visionneuse :
  elle ne se reconnecte pas d'elle-même. Ouvrez le port UDP dans le routeur pour les spectateurs hors du réseau local.
- **La page web n'est pas joignable de l'extérieur.** Cochez *Publier sur internet* pour un tunnel (voir
  [Mettre la page web sur internet](#mettre-la-page-web-sur-internet)), ou ouvrez le port TCP dans le routeur.
- **lichess refuse le jeton.** Le jeton a besoin de la portée `study:write` : créez-en un nouveau avec *Créer un jeton
  sur lichess…*. Derrière un proxy, réglez `HTTPS_PROXY`.

### Autre chose
<!-- en: anything-else ce59c083 -->

*Signaler un problème…* dans **Réglages** ou sur la page **Journal** ouvre un ticket GitHub déjà rempli avec la
version, le système et les dernières lignes du journal (voir [Signaler un problème](#signaler-un-problème)).

## Glossaire
<!-- en: glossary 7cb8fba3 -->

- **Adjudication** : terminer une partie avant le mat quand son résultat est clair : une nulle quand les deux scores
  restent proches de 0, une défaite quand ils restent très en dessous, ou ce que disent les tables. Voir
  [Adjudication](#adjudication).
- **BayesElo, DrawElo** : un modèle de classement avec un paramètre à part pour les nulles (DrawElo), tiré du
  programme de Rémi Coulom.
- **Buchholz, Sonneborn-Berger** : départages : la somme des scores des adversaires (un suisse), et la somme des scores
  des adversaires battus plus la moitié de ceux avec qui la partie a été nulle (un toutes rondes).
- **Chess960, Chess324** : des positions de départ avec la première rangée mélangée : 960 avec le roi entre les tours
  (le roque allant sur ses cases habituelles), 324 avec le roi et les tours à leur place.
- **Cycle** : dans un toutes rondes, chaque appariement joué une fois avec chaque couleur (cutechess l'appelle une
  ronde, de 2 parties par rencontre).
- **ECO** : les codes de l'Encyclopaedia of Chess Openings, de A00 à E99.
- **Elo, nElo** : la différence de classement que représente un score. Le nElo (Elo normalisé) divise par la
  dispersion des résultats, si bien que sa valeur ne dépend pas du taux de nulles ; fishtest et OpenBench expriment
  en nElo les bornes de leurs SPRT.
- **EPD, FEN** : une ligne qui décrit une position ; une ligne EPD peut porter des opérations, comme le meilleur coup
  `bm` d'une suite de tests.
- **Gain maudit** : une position que les tables comptent comme gagnée, mais dont le mat demande plus de coups que la
  règle des 50 coups n'en permet : une nulle dans une partie jouée selon cette règle.
- **Gauntlet** : les moteurs testés (les têtes de série) jouent contre tous les autres moteurs, qui ne jouent pas entre
  eux.
- **H0, H1** : les deux hypothèses d'un SPRT : la différence d'Elo est de elo0 ou moins (H0), ou de elo1 ou plus (H1).
- **Hash** : la mémoire qu'un moteur prend pour sa table de transposition, en Mo.
- **LLR** : le log-likelihood ratio (logarithme du rapport de vraisemblance) d'un SPRT ; le test se termine quand il
  sort de ses bornes, calculées à partir d'alpha et beta.
- **LOS** : la likelihood of superiority, la probabilité qu'un moteur soit plus fort qu'un autre, d'après leurs
  parties.
- **MultiPV** : un moteur qui analyse plusieurs lignes à la fois.
- **Nouveauté** : le premier coup d'une partie qu'aucune partie de la base n'avait joué dans cette position.
- **Parallélisme** : le nombre de parties jouées en même temps.
- **Pentanomial** : les résultats des paires de parties comptés selon leur total : 0, ½, 1, 1½ ou 2 points. Il donne
  des barres d'erreur plus serrées que le compte des parties seules, puisque les deux parties d'une paire partagent une
  ouverture.
- **PGN** : le format texte des parties d'échecs : des balises comme `[White "…"]`, puis les coups.
- **Polyglot** : le format binaire de livres d'ouvertures (`.bin`) lu par la plupart des programmes, avec un poids pour
  chaque coup.
- **Ponder** : réfléchir sur le temps de l'adversaire ; désactivé dans les tournois de RookStudio.
- **Répertoire** : les ouvertures qu'on joue, un coup choisi pour son camp dans chaque position, et les coups de
  l'adversaire qui ont leur réponse.
- **SPRT** : le sequential probability ratio test (test séquentiel du rapport de vraisemblance), qui joue des parties
  jusqu'à pouvoir dire, avec les taux d'erreur choisis (alpha, beta), si un moteur gagne elo1 ou plus (H1) ou pas plus
  de elo0 (H0).
- **Suite d'ouvertures, livre** : les positions ou les coups dont partent les parties, chacun joué deux fois, couleurs
  inversées.
- **Syzygy** : les tables de finales qui donnent le résultat de chaque position avec peu de pièces (fichiers WDL,
  `.rtbw`).
- **Tables de Berger** : l'ordre des rondes d'un toutes rondes dans lequel chaque moteur joue une fois par ronde.
- **Tête de série** : une place dans l'ordre des participants : les moteurs testés d'un gauntlet, les favoris d'un KO.
- **TF** : time forfeits, les parties perdues au temps.
- **Threads** : les threads du processeur avec lesquels un moteur calcule.
- **TLCS, TLCV** : Tom's Live Chess Server et Viewer, un protocole pour suivre des parties de moteurs en direct.
- **UCI, WinBoard (CECP)** : les deux protocoles par lesquels les programmes parlent aux moteurs d'échecs.
- **WDL** : les chances de victoire, de nulle et de défaite qu'un moteur donne avec son score.

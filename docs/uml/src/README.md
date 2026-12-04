# Sources des diagrammes UML

Chaque diagramme de `docs/uml/*.png` est généré à partir d'un fichier source de ce dossier.
Les sources sont des pages HTML : elles décrivent les éléments UML (classes, lignes de vie,
messages, fragments `alt`/`loop`/`par`, actions, décisions) sous forme de données JavaScript.
Les moteurs de dessin sont `engine.js` (classes, activités, architecture) et `seq.js` (séquences).
Ils produisent un SVG, que `render.js` capture en PNG avec Chromium (Playwright).

PlantUML n'a pas pu être utilisé : son exécution était bloquée dans l'environnement où les
diagrammes ont été produits. Les sources restent du texte lisible et modifiable.

| PNG | Source |
|---|---|
| architecture.png | archi.html |
| class-diagram-metier.png | class_metier.html |
| class-diagram-presentation-donnees.png | class_pres.html |
| sequence-1-generation.png | seq1a.html + seq1b.html (assemblés par stack_seq1.py) |
| sequence-2-start-with-file.png | seq2.html |
| sequence-3-gui-click.png | seq3.html |
| activity-console.png | activity-console.html |
| activity-gui.png | activity-gui.html |

## Régénérer les images

Prérequis : Node.js avec le paquet `playwright` (et son Chromium), Python 3 avec Pillow,
et la police DejaVu Sans (utilisée par `stack_seq1.py`).

```sh
sh docs/uml/src/build.sh
```

Pour un seul diagramme : `node render.js seq2.html ../sequence-2-start-with-file.png`
(depuis ce dossier).

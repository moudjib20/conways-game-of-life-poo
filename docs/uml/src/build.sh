#!/bin/sh
# Regenerates every PNG of docs/uml from the sources of this folder.
# Needs Node.js + Playwright (Chromium) and Python 3 + Pillow.
set -e
cd "$(dirname "$0")"
OUT=..
node render.js activity-console.html $OUT/activity-console.png
node render.js activity-gui.html     $OUT/activity-gui.png
node render.js class_metier.html     $OUT/class-diagram-metier.png
node render.js class_pres.html       $OUT/class-diagram-presentation-donnees.png
node render.js seq2.html             $OUT/sequence-2-start-with-file.png
node render.js seq3.html             $OUT/sequence-3-gui-click.png
node render.js archi.html            $OUT/architecture.png
node render.js seq1a.html seq1a.png
node render.js seq1b.html seq1b.png
python3 stack_seq1.py seq1a.png seq1b.png $OUT/sequence-1-generation.png "sd computeRows(next, firstRow, endRow)"
rm -f seq1a.png seq1b.png

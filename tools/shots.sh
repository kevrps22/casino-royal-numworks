#!/usr/bin/env bash
# Joue un parcours dans le simulateur et assemble les captures : tools/shots.sh
set -e
cd "$(dirname "$0")/.."
rm -rf build/shots && mkdir -p build/shots docs
# « W2 » absorbe la lecture initiale des touches, « W80 » l'écran d'introduction
run() { ./build/casino-sim --script "W2 $1" build/shots; }
# ouvre le jeu numéro $1 (0 à 15)
open() { local k="W80"; for ((i = 0; i < $1; i++)); do k="$k R"; done; echo "$k OK W20"; }
run "W30 S:00a-intro W60 S:00b-menu R R R R R R R R W15 S:00c-menu2"
run "$(open 0) S:01a OK W60 S:01b-fusee"
run "$(open 1) OK U OK W5 S:02a-roulette EXE W60 S:02b-roue"
run "$(open 2) OK W60 S:03-blackjack"
run "$(open 3) OK W80 S:04-slots"
run "$(open 4) OK W5 OK W8 R OK W8 D OK W20 S:05-mines"
run "$(open 5) OK W5 OK W8 OK W8 OK W16 S:06-plinko"
run "$(open 6) OK W40 S:07-poker"
run "$(open 7) OK W20 U W40 S:08-hilo"
run "$(open 8) S:09a-wheel OK W140 S:09b-wheel"
run "$(open 9) OK W75 S:10-dice"
run "$(open 10) OK W15 S:11a-coin W60 S:11b-coin"
run "$(open 11) S:12a-horses OK W100 S:12b-horses W100 S:12c-horses"
run "$(open 12) OK R OK R OK D OK EXE W140 S:13-keno"
run "$(open 13) OK W5 OK R OK W30 S:14a-scratch EXE W50 S:14b-scratch"
run "$(open 14) OK W120 S:15-baccarat"
run "$(open 15) OK W5 OK W20 OK W30 S:16-tower"
run "$(open 16) S:17a-funky OK D OK D D OK D OK EXE W60 S:17b-funky W100 S:17c-funky"
python3 - <<'PY'
import glob
from PIL import Image
f = sorted(glob.glob("build/shots/*.ppm"))
def sheet(files, cols, out):
    rows = (len(files) + cols - 1) // cols
    s = Image.new("RGB", (cols * 328, rows * 248), (24, 18, 40))
    for i, p in enumerate(files):
        s.paste(Image.open(p), (i % cols * 328 + 4, i // cols * 248 + 4))
    s.save(out)
sheet(f, 4, "build/shots/planche.png")
want = ["00b", "00c", "01b", "02b", "03-", "04-", "05-", "06-", "07-", "08-", "09a", "10-", "11b", "12b", "13-", "14a", "15-", "16-", "17a"]
sheet([p for w in want for p in f if p.split("/")[-1].startswith(w)], 3, "docs/apercu.png")
print(len(f), "captures")
PY

#!/bin/zsh
# check.sh : builds, then runs the physics and gameplay checks. Nothing runs if the build fails. WORLD=kickinghorse checks another mountain (default lakelouise).
#   side by side, without graphics: handling rig (synthetic slope), 24 racing bots, 24 falls, rock and cornices, slides in deep snow, whole bowls that break away, a day in the life of the regulars, the cheats;
#   then, one at a time: the scripted play-through, the powder in the air and the edges of its grids, the tracks of the skis, trees changing their level of detail, and travelling from mountain to mountain
cd "${0:h}/.."; tools/build.sh > build/log.txt 2>&1 || { grep -E "error" build/log.txt | cut -c1-240 | head -8; exit 1; }; W=(--world ${WORLD:-lakelouise})
./openski --handling > build/h.txt 2>&1 & ./openski --bots 24 $W "$@" > build/b.txt 2>/dev/null & ./openski --falls $W > build/f.txt 2>/dev/null & ./openski --crags $W > build/c.txt 2>/dev/null & ./openski --slides > build/s.txt 2>/dev/null & ./openski --avalanches $W > build/a.txt 2>/dev/null & ./openski --people $W > build/p.txt 2>/dev/null & ./openski --cheats $W > build/x.txt 2>/dev/null & wait
if grep -q FELL build/h.txt; then grep FELL build/h.txt | cut -c1-200; else echo "handling: no falls at any speed"; fi; grep BAD build/h.txt | cut -c1-200; tail -1 build/b.txt; grep BAD build/f.txt; tail -1 build/f.txt; grep "NOT FINISH" build/b.txt | cut -c1-200; grep FAIL build/c.txt; tail -1 build/c.txt; grep BAD build/s.txt | cut -c1-240; tail -1 build/s.txt; grep BAD build/a.txt | cut -c1-300; tail -1 build/a.txt; grep FAIL build/p.txt; tail -1 build/p.txt; grep FAIL build/x.txt; tail -1 build/x.txt
[[ -n $SKIP_LOOP ]] || ./openski --selftest $W 2>&1 | grep -E "FAIL|checks|bot finishes|openski:"
[[ -n $SKIP_LOOP ]] || { ./openski --fluffstrip $W --only "powder wind sluff" 2>&1 | grep -E "BAD|openski:" || echo "powder in the air: stable"; }
[[ -n $SKIP_LOOP ]] || { ./openski --seams $W --only "calm wind" 2>&1 | grep -E "BAD|openski:" || echo "powder in the air: no box around the skier"; }
[[ -n $SKIP_LOOP ]] || { ./openski --tracks $W 2>&1 | grep -E "BAD|openski:" || echo "tracks: only where a ski has been"; }
[[ -n $SKIP_LOOP ]] || { ./openski --treepop $W 2>&1 | grep -E "BAD|openski:" || echo "trees: change from one model to the next unseen"; }
[[ -n $SKIP_LOOP ]] || ./openski --travel $W 2>&1 | grep -E "FAIL|travel:|openski:"

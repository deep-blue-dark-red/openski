#!/bin/zsh
# check.sh : builds, then runs the physics and gameplay checks. Nothing runs if the build fails.
#   side by side, without graphics: handling rig (synthetic slope), 24 racing bots, 24 falls, slides in deep snow, a day in the life of the regulars; then the scripted play-through and the powder in the air
cd "${0:h}/.."; tools/build.sh > build/log.txt 2>&1 || { grep -E "error" build/log.txt | cut -c1-240 | head -8; exit 1; }
./openski --handling > build/h.txt 2>&1 & ./openski --bots 24 "$@" > build/b.txt 2>/dev/null & ./openski --falls > build/f.txt 2>/dev/null & ./openski --slides > build/s.txt 2>/dev/null & ./openski --people > build/p.txt 2>/dev/null & wait
if grep -q FELL build/h.txt; then grep FELL build/h.txt | cut -c1-200; else echo "handling: no falls at any speed"; fi; tail -1 build/b.txt; grep BAD build/f.txt; tail -1 build/f.txt; grep "NOT FINISH" build/b.txt | cut -c1-200; grep BAD build/s.txt | cut -c1-240; tail -1 build/s.txt; grep FAIL build/p.txt; tail -1 build/p.txt
[[ -n $SKIP_LOOP ]] || ./openski --selftest 2>&1 | grep -E "FAIL|checks|bot finishes|openski:"
[[ -n $SKIP_LOOP ]] || { ./openski --fluffstrip --only "powder wind sluff" 2>&1 | grep -E "BAD|openski:" || echo "powder in the air: stable"; }

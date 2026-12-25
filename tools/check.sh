#!/bin/zsh
# check.sh : builds, then runs the quick physics and gameplay checks. Nothing runs if the build fails.
#   handling rig (synthetic slope) and 24 racing bots side by side, then 24 falls, then the scripted play-through
cd "${0:h}/.."; tools/build.sh > build/log.txt 2>&1 || { grep -E "error" build/log.txt | cut -c1-240 | head -8; exit 1; }
./openski --handling > build/h.txt 2>&1 & ./openski --bots 24 "$@" > build/b.txt 2>/dev/null & ./openski --falls > build/f.txt 2>/dev/null & wait
if grep -q FELL build/h.txt; then grep FELL build/h.txt | cut -c1-200; else echo "handling: no falls at any speed"; fi; tail -1 build/b.txt; grep BAD build/f.txt; tail -1 build/f.txt; grep "NOT FINISH" build/b.txt | cut -c1-200
[[ -n $SKIP_LOOP ]] || ./openski --selftest 2>&1 | grep -E "FAIL|checks|bot finishes|openski:"

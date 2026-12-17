#!/bin/sh
# The source host selects the output and volume before it takes the DAC.
play() {
    read -r dev vol < "${SOLOIFY_Q2POD:-/tmp/q2-soloify}.out" || return 1
    /usr/bin/q2video -s "$dev" "$vol"
}
n=0
until play 2>> ./aplay.log; do
    n=$((n + 1))
    [ $n -ge 3 ] && exit 1
    sleep 1
done

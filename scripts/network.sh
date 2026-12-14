#!/bin/bash
set -euo pipefail
profile="$1"
export ALIGN_NETWORK_PROFILE="$profile"
case "$profile" in
  local) ;;
  lan) tc qdisc replace dev lo root netem delay 10us rate 10gbit limit 100000 ;;
  wan) tc qdisc replace dev lo root netem delay 48ms rate 200mbit limit 100000 ;;
  *) echo "profile must be local, lan, or wan" >&2; exit 2 ;;
esac
mkdir -p /results/network
tc -s qdisc show dev lo > "/results/network/${profile}-qdisc-before.txt"
python3 -m alignbench.network_probe > "/results/network/${profile}-ping.json"
shift
python3 "$@"
tc -s qdisc show dev lo > "/results/network/${profile}-qdisc-after.txt"

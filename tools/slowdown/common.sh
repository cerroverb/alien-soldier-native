# shared by the slowdown probe scripts, the repo, the ROM (ROM=, default the gitignored link in
# the repo root) and the work directory for their outputs (WORK=, default out/slowdown)
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
ROM=${ROM:-"$ROOT/Alien Soldier (J) [!].bin"}
WORK=${WORK:-"$ROOT/out/slowdown"}
mkdir -p "$WORK"
cd "$ROOT"
hold() { printf -- "--hold FFA216=0200 --hold-if FFA284=0074:FFA204=%04X" $((2 * $1)); }

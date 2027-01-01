# builds and runs every comparing program in this folder, in each setting that matters; a good one says "same". Another compiler: CXX=... sh run-all.sh
cd "$(dirname "$0")" || exit 1
out=$(mktemp -d)
run() { p=$1; shift; ${CXX:-c++} -std=c++14 -O1 -w "$@" "$p.cpp" -o "$out/$p" && echo "$p $*: $("$out/$p" | tail -1)" || echo "$p $*: FAILED"; }
run compare-active-sounds; run compare-active-sounds -DAUDIO_REFLECTIONS; run compare-active-sounds -DEXTERNAL_3D_SOUND -DAUDIO_REFLECTIONS -DFIX_BUGS; run compare-active-sounds -DGTA_PS2
run compare-pickup-text; run compare-pickup-text -DFIX_BUGS
run compare-line-tests; run compare-line-tests -DVU_COLLISION; run compare-line-tests -DVU_COLLISION -DFIX_BUGS
for s in "" -DMISSION_REPLAY -DFIX_BUGS -DCOMPATIBLE_SAVES "-DMISSION_REPLAY -DFIX_BUGS -DCOMPATIBLE_SAVES"; do run compare-saved-vehicles $s; done
run compare-pad-read; run compare-pad-read -DGTA_PC_CONTROLS -DFIX_BUGS; run compare-pad-read -DGTA_PS2; run compare-pad-read -DGTA_PS2 -DGTA_PC_CONTROLS
run compare-replay-frame; run compare-replay-frame -DFIX_REPLAY_BUGS
for s in "" -DRW_D3D9 -DLOAD_INI_SETTINGS; do run compare-joypad-and-path $s; done
run compare-driver-of-car; run compare-driver-of-car -DFIX_BUGS
for p in music-search camera-follow-ped quaternion line-of-sight cop-talk police-radio way-around twins save-repair impact lights; do run compare-$p; done

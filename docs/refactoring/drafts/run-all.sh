# builds and runs every program in ../compare, in every way to choose the settings that it names; a good one returns 0 and says "same". Another compiler: CXX=... sh run-all.sh
cd "$(dirname "$0")/../compare" || exit 1
out=$(mktemp -d)
for p in *.cpp; do
	names=$(sed -n 's,^// settings: ,,p' "$p" | tr -d ,)
	ways=$(for x in $names; do printf '%s ' "$x"; done | awk '{ for (m = 0; m < 2^NF; m++) { w = "-DONE_WAY_TO_BUILD"; for (i = 1; i <= NF; i++) if (int(m / 2^(i-1)) % 2) w = w " -D" $i; print w } } END { if (!NR) print "-DONE_WAY_TO_BUILD" }')
	echo "$ways" | while read -r way; do
		${CXX:-c++} -std=c++14 -O1 -w $way "$p" -o "$out/p" && said=$("$out/p" </dev/null) && echo "$p ${way#-DONE_WAY_TO_BUILD}: $(echo "$said" | tail -1)" || echo "$p ${way#-DONE_WAY_TO_BUILD}: FAILED $(echo "$said" | tail -1)"
	done
done

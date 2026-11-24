#!/bin/sh
# E2E regression suite for the gcare parsers.
# Builds all tools and runs each against shipped game data (extracted/).
# Exit 0 = all pass. Run from the repo root:  scripts/e2e.sh [builddir]
set -u
cd "$(dirname "$0")/.."
BUILD="${1:-/tmp/gcbuild}"

cmake -B "$BUILD" -S . > /dev/null 2>&1 || { echo "cmake configure failed"; exit 1; }
cmake --build "$BUILD" > /dev/null 2>&1 || { echo "cmake build failed"; exit 1; }

fail=0
run() {  # run <name> <cmd...>
    name="$1"; shift
    if "$@" > /dev/null 2>&1; then echo "PASS $name"; else echo "FAIL $name"; fail=1; fi
}

M1="extracted/DARKCONS0.sdf/MISSIONS/M1"
MG="extracted/DARKCONS0.sdf/MANAGEMENTDATA"
LC="extracted/DARKCONS0.sdf/LOCALIZATION"

run gc_sdf_tests        "$BUILD/gc"
run vfs_entdb           "$BUILD/vfs_entdb_test" extracted/DARKCONS0.sdf ENTFILES
run entdb_dump          "$BUILD/entdb_dump" extracted/DARKCONS0.sdf/ENTFILES
run weapon_dump         "$BUILD/weapon_dump" "$MG/WEAPONS.TXT"
run mgmt_equipment      "$BUILD/mgmt_dump" "$MG/EQUIPMENT.TXT" EQUIPMENTID,NAME,DESCRIPTION,CHARGES,RECHARGETIME,DURATION,SLOTS,UNIT,ESMODELNAME
run mgmt_atm            "$BUILD/mgmt_dump" extracted/DARKCONS0.sdf/ATTRIBUTEMODIFIERS/ACCURACY.ATM Accuracy,Timer,Stealth,Speed,Armor,Health
run tec_dump            "$BUILD/tec_dump" "$MG/DEFAULT.TEC"
run loc_dump            "$BUILD/loc_dump" "$LC/DIALOGS.LOC"
run prp_dump            "$BUILD/prp_dump" "$M1/M1.PRP"
run sct_dump            "$BUILD/sct_dump" "$M1/M1.SCT"
run scriptrt_dump       "$BUILD/scriptrt_dump" "$M1/M1.SCT"
run mission_dump        "$BUILD/mission_dump" extracted/DARKCONS0.sdf M1
run combat_test         "$BUILD/combat_test" "$MG/WEAPONS.TXT"
run trigger_test        "$BUILD/trigger_test" "$M1/M1.SCT"
run move_test           "$BUILD/move_test" extracted/DARKCONS0.sdf/ENTFILES/WC_AAVEHICLE.ENT
run session_test        "$BUILD/session_test" extracted/DARKCONS0.sdf M1 300
run settings_test       "$BUILD/settings_test"
run squad_test          "$BUILD/squad_test"
bulk_trig() { tot=0; ok=0;
    while IFS= read -r f; do tot=$((tot+1)); "$BUILD/trigger_test" "$f" > /dev/null 2>&1 && ok=$((ok+1)); done <<EOF
$(find extracted -name '*.SCT')
EOF
    echo "bulk triggers .SCT: $ok/$tot"; [ "$ok" = "$tot" ] || fail=1; }
bulk_trig
run script_dump         "$BUILD/script_dump" "$M1/M1.SCT"
run sqd_dump            "$BUILD/sqd_dump" "$M1/M1.SQD"
run env_dump            "$BUILD/env_dump" "$M1/M1.ENV"
run mot_dump            "$BUILD/mot_dump" extracted/graphics.sdf/MODELS/WC_DRONECARRIER/WC_DCARRIER_DROPLET_FIRE.MOT
run pg_dump             "$BUILD/pg_dump" extracted/graphics.sdf/ENTMODELS/BIGFIRE_1.PG
run cut_dump            "$BUILD/cut_dump" extracted/Data0.sdf/MOVIE/MNGM_LOGIN.CUT
run ent_dump            "$BUILD/ent_dump" "extracted/DARKCONS0.sdf/ENTFILES/BUILDING_CC_BARRACK.ENT"

# bulk: every file of a type must parse (empty files count as parse-OK).
# known-bad: LASERPULSE.MOT (headerless variant) and LASERPULSE.PG (mislabeled .MOT)
bulk() { ext="$1"; tool="$2"; ok=0; tot=0;
    while IFS= read -r f; do
        case "$f" in *LASERPULSE.MOT|*LASERPULSE.PG) continue;; esac
        tot=$((tot+1)); "$tool" "$f" > /dev/null 2>&1 && ok=$((ok+1));
    done <<EOF
$(find extracted -name "*.$ext")
EOF
    echo "bulk .$ext: $ok/$tot ($tool)"; [ "$ok" = "$tot" ] || fail=1; }
bulk MOT "$BUILD/mot_dump"
bulk PG  "$BUILD/pg_dump"
bulk CUT "$BUILD/cut_dump"
bulk PRP "$BUILD/prp_dump"
bulk SCT "$BUILD/scriptrt_dump"
bulk SQD "$BUILD/sqd_dump"
bulk ENV "$BUILD/env_dump"
bulk MPD "$BUILD/mpd_dump"
bulk MOD "$BUILD/mod_dump"
bulk2() { e1="$1"; e2="$2"; tool="$3"; ok=0; tot=0;
    while IFS= read -r f; do tot=$((tot+1)); "$tool" "$f" > /dev/null 2>&1 && ok=$((ok+1)); done <<EOF
$(find extracted -name "*.$e1" -o -name "*.$e2")
EOF
    echo "bulk .$e1/.$e2: $ok/$tot"; [ "$ok" = "$tot" ] || fail=1; }
bulk2 OBN OBD "$BUILD/obn_dump"
bulk CAM "$BUILD/campaign_dump"
# all DIALOGS/*.TXT UI layouts
dtot=0; dok=0
while IFS= read -r f; do case "$f" in */DIALOGS/*) case "$f" in *.TXT|*.txt) dtot=$((dtot+1)); "$BUILD/dialog_dump" "$f" > /dev/null 2>&1 && dok=$((dok+1));; esac;; esac; done <<EOF
$(find extracted -path '*/DIALOGS/*')
EOF
echo "bulk DIALOGS: $dok/$dtot"; [ "$dok" = "$dtot" ] || fail=1
# every campaign mission loads fully (all 7 file types)
mtot=0; mok=0
for d in extracted/DARKCONS0.sdf/MISSIONS/M*/; do n=$(basename "$d"); mtot=$((mtot+1)); "$BUILD/mission_dump" extracted/DARKCONS0.sdf "$n" > /dev/null 2>&1 && mok=$((mok+1)); done
echo "bulk missions: $mok/$mtot"; [ "$mok" = "$mtot" ] || fail=1

if [ "$fail" = 0 ]; then echo "ALL E2E PASS"; else echo "SOME E2E FAILED"; fi
exit $fail

#!/bin/sh

ae_logo() {
    GREEN="\e[32m"
    ENDCOLOR="\e[0m"

    echo ""
    echo "${GREEN}       .####.   #### .####. ##### ##   ## ##  ##  ${ENDCOLOR}"
    echo "${GREEN}       ##  ## ##.    ##  ## ##    ### ### ##  ##  ${ENDCOLOR}"
    echo "${GREEN}       ###### '####  ##     ####  ## # ## ##  ##  ${ENDCOLOR}"
    echo "${GREEN}       ##  ##    '## ##  ## ##    ##   ## ##  ##  ${ENDCOLOR}"
    echo "${GREEN}       ##  ## .org#  '####' ##### ##   ##  ####   ${ENDCOLOR}"
    echo "${GREEN}                    A never ending place to work. ${ENDCOLOR}"
}

# The tools find the client and create their folders themselves. Folders given to this
# script are passed on: ae_tools.sh -i <client folder> -o <output folder>
tools=$(cd "$(dirname "$0")" && pwd)
client=""
output=$(pwd)
while [ $# -gt 0 ]; do
    case "$1" in
        -i) client=$2 ;;
        -o) output=$2 ;;
        *) echo "usage: $0 [-i <client folder>] [-o <output folder>]"; exit 1 ;;
    esac
    [ $# -ge 2 ] || { echo "A folder is missing behind $1"; exit 1; }
    shift 2
done

import_maps() {
    "$tools/map_extractor" ${client:+-i "$client"} -o "$output" < /dev/null
}

import_vmaps() {
    "$tools/vmap_extractor" ${client:+-i "$client"} -o "$output" &&
        "$tools/vmap_assembler" -i "$output"
}

import_mmaps() {
    "$tools/mmaps_generator" -i "$output" --silent
}

while true; do
    ae_logo
    echo ""
    echo "  1 - Import Maps."
    echo "  2 - Import Vmaps."
    echo "  3 - Import Mmaps."
    echo "  A - Import everything."
    echo ""
    echo "  X - Exit this tool"
    echo ""
    printf "Enter a char:  "
    read -r option || break

    case "$option" in
        1) import_maps ;;
        2) import_vmaps ;;
        3) import_mmaps ;;
        a|A) import_maps && import_vmaps && import_mmaps ;;
        x|X) break ;;
        *) echo "Please enter a correct character." ;;
    esac

    printf "Press enter to continue..."
    read -r dummy || break
done
echo "Closing.."

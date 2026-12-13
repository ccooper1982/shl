#!/bin/bash

shopt -s dotglob nullglob
count=0

find_file()
{
    local dir="$1"
    local name="$2"
    local p

    for p in "$dir"/*; do
        if [[ -d "$p" ]]; then
            find_file "$p" "$name"
        elif [[ -f "$p" ]]; then
            ((++count))

            if [[ "${p##*/}" == "$name" ]]; then
                printf '%s\n' "$p"
            fi
        fi
    done
}

find_file "$1" "$2"
printf 'Searched %d files\n' "$count"

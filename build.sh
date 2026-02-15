#!/bin/sh

default_flags=(
    "-std=c99"
    "-Wall"
)
debug=(
    "-DBUILD_DEBUG"
    "-g"
    "-fsanitize=address"
    "-fno-omit-frame-pointer"
)
release=(
    "-DBUILD_RELEASE"
    "-O2"
)
flags="${debug[@]} ${default_flags[@]}"

mkdir -p build

clang $flags sha0.c -o build/sha0
clang $flags sha1.c -o build/sha1

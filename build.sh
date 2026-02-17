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
flags="${release[@]} ${default_flags[@]}"

mkdir -p bin

clang $flags sha0.c -o bin/sha0
clang $flags sha1.c -o bin/sha1
clang $flags sha1p.c -o bin/sha1p
clang $flags sha224.c -o bin/sha224
clang $flags sha256.c -o bin/sha256

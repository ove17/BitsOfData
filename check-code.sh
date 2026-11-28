#!/bin/bash

cd "$(dirname "$0")" || exit 1

/opt/homebrew/bin/cppcheck \
    --enable=warning,style,performance,portability \
    --std=c11 \
    --template=gcc \
    -Iinclude -Isrc -Iutils \
    src utils

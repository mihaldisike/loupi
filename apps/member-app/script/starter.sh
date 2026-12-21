#!/bin/sh

CWD="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
echo $CWD
cd $CWD

export GLIBCXX_FORCE_NEW=1

ulimit -n 10000

ulimit -S -c unlimited

until ./diter --ListenOn >> log.log 2>> err.log; do
        echo "crash!" >&2
        sleep 1
done


#!/bin/bash

set -x

CWD="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
cd $CWD
cd ..


scp -Cr pages root@$1:/srv/diterV2/
scp -Cr static root@$1:/srv/diterV2/
scp -Cr template root@$1:/srv/diterV2/


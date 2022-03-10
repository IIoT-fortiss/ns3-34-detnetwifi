# DetNetWiFi-ns3

DetNetWiFi simulation framework with modified code to accomodate TAS model in  ns-3.34/src/tsn

Note: DCE 1.11 does not support Ubuntu 20.04 (https://github.com/direct-code-execution/ns-3-dce/wiki/Roadmap).

## Initial Installation

Follow the instrution from https://www.nsnam.org/docs/dce/manual/html/getting-started.html

git clone https://gitlab.com/nsnam/bake.git

cd bake

export PATH=$PATH:`pwd`/build/bin:`pwd`/build/bin_dce

export PYTHONPATH=`pwd`/build/lib${PYTHONPATH:+:$PYTHONPATH}

export LD_LIBRARY_PATH=`pwd`/build/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}

export DCE_PATH=`pwd`/build/bin_dce:`pwd`/build/sbin

./bake.py configure -e dce-ns3-1.11

./bake.py download

Note: Original code might have error with SIOCGSTAMP while compiling DCE. Follow the suggestion in the terminal to solve this.

## Source code from this Repo

##### Replace both the folders, ns-3-dce and ns-3.34, in bake/source/ with code from this repository and build.

cd bake

./bake.py build -vvv

##### After finish building

place iperf3 executable in source/ns-3-dce/build/bin/

cd source/ns-3-dce/

./waf --run TSNWifi

###### Output are at in files-0/var/log/*/ and files-6/var/log/*/

cat files-0/var/log/*/stdout

Note: ns-3.34 folder can also be a stand-alone ns3, if you don't need DCE.

## Run code in DCE

Running example program in DCE

cd source/ns-3-dce

./waf --run dce-iperf 

## Pushing your own code

./bake.py clean

push only two folders in source/, that is, ns-3.34 and ns-3-dce

## Iperf source code

This is version 3.1, combination of two source code below. 

I. https://github.com/RichardWithnell/iperf/tree/dce
Added compatibility with DCE

II. https://github.com/woody77/iperf/tree/pacing_timer
Added pacing functionality

### Explaination
I. is the main repository, copy only "pacing" functionality from II. 

File changes:
* cjson.c
* iperf_api.c
* iperf_api.h
* iperf.h
* iperf_util.c
* iperf_udp.c
* iperf_tcp.c
* iperf_locale.c

Note: 
* Seaŕch for "pacing" in II and add all the required code to I.
* WIP: Parallel streams, function only with 1 stream now.

### Compiling
./configure CFLAGS="-g -U_FORTIFY_SOURCE -fPIC" LDFLAGS="-pie -rdynamic" --with-pic --disable-shared --disable-static --without-openssl

make 






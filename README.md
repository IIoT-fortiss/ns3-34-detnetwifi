# DetNetWiFi-ns3

DetNetWiFi simulation framework

## Initial Installation

Download all the source code and build (https://www.nsnam.org/docs/dce/manual/html/getting-started.html)

git clone https://gitlab.com/nsnam/bake.git

cd bake

export PATH=$PATH:`pwd`/build/bin:`pwd`/build/bin_dce

export PYTHONPATH=`pwd`/build/lib${PYTHONPATH:+:$PYTHONPATH}

export LD_LIBRARY_PATH=`pwd`/build/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}

export DCE_PATH=`pwd`/build/bin_dce:`pwd`/build/sbin

./bake.py configure -e dce-ns3-1.11

./bake.py download

./bake.py build -vvv

Note: Initial code might have error with SIOCGSTAMP while compiling DCE. Follow the suggestion in the terminal to solve this.

## Source code from this git

1) Move folder detnetwifi-ns3/ns-3-dce/myscripts/tsn/ and detnetwifi-ns3/ns-3-dce/myscripts/TSNWifi/ somewhere else before building again.

cd detnetwifi-ns3

mv -v ns-3-dce/myscripts/tsn/ .

mv -v ns-3-dce/myscripts/TSNWifi/ .

2) Replace both the folders, ns-3-dce and ns-3.34, in bake/source/ with code from this repository and build again.

cd bake

./build.py build -vvv

3) After finish building, put tsn and TSNWifi folder back into source/ns-3-dce/myscript/ and test the TSNWifi.cc

cd source/ns-3-dce/

./waf --run TSNWifi

Note: This step can be done before downloading the original source code.

## Run code in DCE

Running example program in DCE

cd source/ns-3-dce/myscript

./waf --run dce-iperf 

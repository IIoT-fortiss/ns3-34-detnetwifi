# DetNetWiFi-ns3

DetNetWiFi simulation framework with modified code to accomodate TAS model in ns-3-dce/myscript/tsn/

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

Note: Original code might have error with SIOCGSTAMP while compiling DCE. Follow the suggestion in the terminal to solve this.

## Source code from this Repo

##### Move folder detnetwifi-ns3/ns-3-dce/myscripts/tsn/ and detnetwifi-ns3/ns-3-dce/myscripts/TSNWifi/ somewhere else before building again.

cd detnetwifi-ns3

mv -v ns-3-dce/myscripts/tsn/ .

mv -v ns-3-dce/myscripts/TSNWifi/ .

##### Replace both the folders, ns-3-dce and ns-3.34, in bake/source/ with code from this repository and build again.

cd bake

./build.py build -vvv

Note: This step could be done after downloading all the source code with './bake.py download'

##### After finish building,

place iperf3 executable in source/ns-3-dce/build/bin/

put tsn folder and TSNWifi folder back into source/ns-3-dce/myscript/

cd source/ns-3-dce/

./waf --run TSNWifi

###### Output are at files-1/var/log/*/stdout and files-6/var/log/*/stdout

cat files-0/var/log/*/stdout

Note: ns-3.34 folder can also be a stand-alone ns3, if you don't need DCE.

## Run code in DCE

Running example program in DCE

cd source/ns-3-dce/myscript

./waf --run dce-iperf 

## pushing your own code

./bake.py clean

push only two folders in source/, that is, ns-3.34 and ns-3-dce

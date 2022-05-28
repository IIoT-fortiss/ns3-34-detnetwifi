# DetNetWiFi-ns3 framework overview

This repository provides the ns-3 framework being developed in the context of the DetNetWiFi fortiss and Huawei project.

The framework corresponds to an ns-3 set of modules (ns3.34) is currently composed of the following blocks:
* TSN wired region model. The topological modelling of this region is provided as defined in Deliverable D2.1, DetNetWiFi scenarios (https://sharepoint.fortiss.org/projects/detnetwifi/SitePages/Home.aspx?RootFolder=%2Fprojects%2Fdetnetwifi%2FShared%20Documents%2FDeliverables%2FD2%2E1&FolderCTID=0x0120001673D83D77F9B2468C07877B5874478C&View=%7BE1C2D377%2DE91B%2D4EC5%2D80DA%2DF96294C015A4%7D). 
* The topological modelling of this region is provided as defined in Deliverable D2.1 and presented in section 2. Currently, we provide the first scenario DetNetWiFi SC1 (main/ns3-34/scratch/TSNWiFi/DetNetWiFiScenario1.cc), comprising 2 APs and 3 STAs interconnected to 1 wired TSN region.
* The TSN region is composed of multiple TSN end-points interconnected to 2 TSN-enabled switches; a switch interconnects to a TSN WLAN region. 
* The TSN wired region integrates a Time-aware Shaper based on the code of Krummacker et al. (https://www.researchgate.net/publication/348431814_TSN_Simulation_Time-Aware_Shaper_implemented_in_ns-3) which has been adapted to meet the requirements of our scenarios.
* TWT-based time-aware scheduling based on the TSNWiFi project proposal (https://www.researchgate.net/publication/357658083_A_Proposal_for_Time-Aware_Scheduling_in_Wireless_Industrial_IoT_Environments_Video_httpswwwyoutubecomwatchvJ2Hy3X61ts8listPLXX_mIW-3A8tfbDpcMOQWqWyZ7qqG-Ehb).
* Integration of a Timing Model. This block provides individual node clocks, to model synchronisation aspects. On the wired region, each node can therefore synchronise its own local clock to the IEEE 1588 Grandmaster clock residing on one of the switches. Each of the wireless nodes also contains a local clock.
* Fine Time Measurement synchronisation. The framework holds the FTM-PTP synchronisation proposal developed in the context of the project TSNWiFi. The FTM code (synchronisation) has been adapted from the TU Berlin FTM code for localization, available here: https://github.com/tkn-tub/wifi-ftm-ns3.
* Traffic modelling capabilities in accordance with the traffic profile types described in Deliverable D2.1. Currently, we provide support for traffic modelling in ns-3 and the capability to use iPerf (which requires considering Ubuntu 18.04).



# How to Install

- If you want to use iPerf to model traffic, or any other use space command, then you need ns-3 DCE (Direct code execution). DCE requires Ubuntu 18.04 (does not run yet in Ubuntu 20 https://www.google.com/search?client=firefox-b-d&q=ns%2F3+DCE).
- The DetNetWiFiScenario1.cc model is the basis for the development of any scenario with the DetNetWiFi ns-3 framework.
- the code we provide in this repo both for the ns-3 source code and for the ns-3-dce code needs to be installed.

## 1. Install ns-3.34 and ns-3-DCE
The instructions to install ns-3 and ns-3-DCE are derived from: https://www.nsnam.org/docs/dce/manual/html/getting-started.html. As of August 2021, the dce-ns3-1.11 version is recommended for Ubuntu 16.04, and the dev version is expected to shortly migrate away from compatibility with Ubuntu 16.04 towards Ubuntu 20.04.

**NOTE: DCE is only required if you want to use iPerf, and that requires that you use Ubuntu 18.04. Our code DOES NOT require DCE! You can use any traffic generator you want, including ns-3 traffic models.**

For Ubuntu 20.04, please check the steps here: https://karimmd.github.io/post/tutorial/ns3_installation/ to ensure an adequate use of dependencies:

* Update the Ubuntu Repo and Existing Applications

sudo apt update

sudo apt -y upgrade

* Install Core Dependencies for Build and Compilation

sudo apt install build-essential libsqlite3-dev libboost-all-dev libssl-dev git python3-setuptools castxml

* Install Dependencies for NS-3 Python bindings

sudo apt install gir1.2-goocanvas-2.0 gir1.2-gtk-3.0 libgirepository1.0-dev python3-dev python3-gi python3-gi-cairo python3-pip python3-pygraphviz python3-pygccxml

* Install Dependencies for NS-3

sudo apt install g++ pkg-config sqlite3 qt5-default mercurial ipython3 openmpi-bin openmpi-common openmpi-doc libopenmpi-dev autoconf cvs bzr unrar gdb valgrind uncrustify doxygen graphviz imagemagick python3-sphinx dia tcpdump libxml2 libxml2-dev cmake libc6-dev libc6-dev-i386 libclang-6.0-dev llvm-6.0-dev automake

* Install Additional Python Packages
sudo su 
cd
pip3 install kiwi
exit
cd

* Download and Install NS-3 and NetAnim
# download from ns-3 server
wget -c https://www.nsnam.org/releases/ns-allinone-3.33.tar.bz2
# extract tar.bz2
tar -xvjf ns-allinone-3.33.tar.bz2
# go back to home folder
cd

# navigate to ns-3 directory (not the NS-3 all in one)
cd ns-allinone-3.33/ns-3.33/
# Configure the installation
./waf configure --enable-examples 
# Build ns-3 installation
./waf
# to check whether installation was a success
./waf --run hello-simulator

# navigate to netanim dir.
cd ns-allinone-3.33/netanim-3.108/
# configure the build
make clean
# compile the build
qmake NetAnim.pro
# build netanim installation
make
# to execute NetAnim 
./NetAnim


git clone https://gitlab.com/nsnam/bake.git

cd bake

export PATH=$PATH:`pwd`/build/bin:`pwd`/build/bin_dce

export PYTHONPATH=`pwd`/build/lib${PYTHONPATH:+:$PYTHONPATH}

export LD_LIBRARY_PATH=`pwd`/build/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}

export DCE_PATH=`pwd`/build/bin_dce:`pwd`/build/sbin

./bake.py configure -e dce-ns3-1.11

./bake.py download

Note: Original code might have error with SIOCGSTAMP while compiling DCE. Follow the suggestion in the terminal to solve this.

After these steps you have ns-3 ready to run. You can check different tutorials here. https://www.nsnam.org/wiki/Installation#Validating


## 2. Replace ns-3-dce and ns-3.34 with the master branch 

git clone https://git.fortiss.org/iiot/detnetwifi-ns3.git

- Replace both the folders, ns-3-dce and ns-3.34, in bake/source/ with code from this repository and build.

cd bake

./bake.py build -vvv



## 3. Install and Test iPerf with ns-3
- We rely on iPerf to model different types of TSN traffic profiles. The TSN Traffic profiles are provided in deliverable D2.1 (https://sharepoint.fortiss.org/projects/detnetwifi/Shared%20Documents/Deliverables/D2.1/DetNetWiFi_DeliverableD2.1.pdf?d=w069686d7410c480bb1acf3840d1a57e0)
- run first the example for iPerf in ns-3-dce:

cd source/ns-3-dce

./waf --run dce-iperf 

OR

./waf --run iperf-example


## Install the iPerf version provided in the repo

- we rely on iPerf 3 (v3.1), with the following add-ons:

I. https://github.com/RichardWithnell/iperf/tree/dce
Added compatibility with DCE

II. https://github.com/woody77/iperf/tree/pacing_timer
Added pacing functionality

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
* Search for "pacing" in II and add all the required code to I.
* WIP: Parallel streams, function only with 1 stream now.

./configure CFLAGS="-g -U_FORTIFY_SOURCE -fPIC" LDFLAGS="-pie -rdynamic" --with-pic --disable-shared --disable-static --without-openssl

make 

# How to Run
We provide an example, the TSNWiFi example, which is based on the modelling of the DetNetWiFi demonstrator. Currently the model considers 1 TSN wired region and 1 TSN WLAN only.

## 1. Run the TSNWiFi Example
- The TSNWiFi example, available in xx, provides the basic DetNetWiFi scenario, where a basic wired TSN region (with multiple TSN endpoints and 2 enabled TSN switches) interconnects to one TSN WLAN.


cd source/ns-3.34/

./waf --run TSNWifi

Note: ns-3.34 folder can also be a stand-alone ns3, if you don't need DCE.

### How to use iPerf

place iperf3 executable from iperf3-dce/src/iperf3 in source/ns-3-dce/build/bin/

change the code from <SetBinary ("iperf");> to <SetBinary ("iperf3");>

Note: Example of how to use iperf is in "iperf-example" folder, including the iperf command in iperf-setup.cc that correspond to D2. Only PCP 5 and 6, because the rest have variable load and interval, which iperf is not capable.

- Output are at in files-0/var/log/*/ and files-6/var/log/*/

cat files-0/var/log/*/stdout

# Contributing
- rely on a separate branch, featurename-yourinitials

## Setting up your program in DCE

Point to look out for:

* put your program in ns-3-dce/myscript folder.
* wscript is needed for your program, check out the example from other available program.
* include dce-module.h to your program
* when the code was change in ns-3, DCE need to be builded again for the changes to take effect.

## 3. Pushing your own code

./bake.py clean

push only two folders in source/, that is, ns-3.34 and ns-3-dce


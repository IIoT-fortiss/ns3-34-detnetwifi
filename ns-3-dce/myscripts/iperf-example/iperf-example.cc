#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/applications-module.h"
#include "ns3/mobility-module.h"
#include "ns3/csma-module.h"
#include "ns3/internet-module.h"
#include "ns3/ssid.h"
#include "ns3/tsn-module.h"
#include "ns3/traffic-control-module.h"
#include "ns3/ipv4-global-routing-helper.h" 
#include "ns3/bridge-helper.h"
#include "ns3/uinteger.h"
#include "ns3/boolean.h"
#include "ns3/double.h"
#include "ns3/string.h"
#include "ns3/spectrum-wifi-helper.h"
#include "ns3/mobility-helper.h"
#include "ns3/internet-stack-helper.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/udp-client-server-helper.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/wifi-module.h"

#include "ns3/dce-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/netanim-module.h"
#include "ns3/constant-position-mobility-model.h"

#include "iperf-setup.h"

#define NUMBER_OF_SCHEDULE_ENTRYS 100

//	LAN 192.168.5.4			      	LAN 192.168.5.0
//	    				        /--- n4
//	    n0 ---- |Switch0| ---- |Switch1| ------ n5
//	      | 		 	        \--- n6
//	      *
//	   EndSTA       

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("iperf_example");

Time callbackfunc(){
  return Simulator::Now();
}

int 
main (int argc, char *argv[])
{

	int simulationTime = 10;
	bool verbose = true;
	uint32_t nWifi = 3;
	uint32_t nWire = 3;
	uint32_t nSwitch = 2;
	uint32_t nAP = 1;
	int mcs {9};
	std::string dlAckSeqType {"MU-BAR"};
	//double frequency {5}; //whether 2.4, 5 or 6 GHz
	//uint8_t maxChannelWidth = frequency == 2.4 ? 40 : 160;
	int channelWidth = 40;
	int gi = 800;
	bool useExtendedBlockAck {false};

	nWire = nWire == 0 ? 3 : nWire;
	int trafficNo = 1;
	CommandLine cmd;
	cmd.AddValue("nWire", "Number of BBB nodes", nWire);
	cmd.AddValue("nSwitch", "Number of Switch", nSwitch);
	cmd.AddValue("nAP", "Number of Access Point", nAP);
	cmd.AddValue("verbose", "Tell echo applications to log if true", verbose);
	cmd.AddValue ("mcs", "if set, limit testing to a specific MCS (0-11)", mcs);
	cmd.AddValue ("dlAckType", "Ack sequence type for DL OFDMA (NO-OFDMA, ACK-SU-FORMAT, MU-BAR, AGGR-MU-BAR)",
                dlAckSeqType);
	cmd.AddValue ("channelWidth", "Channel Width", channelWidth);
	cmd.AddValue ("gi", "Gaurd Interval", gi);
	cmd.AddValue ("useExtendedBlockAck", "Enable/disable use of extended BACK", useExtendedBlockAck);
	cmd.AddValue("trafficNo", "Which traffic profile to send?", trafficNo);
	cmd.Parse(argc, argv);
	Config::SetDefault ("ns3::WifiDefaultAckManager::DlMuAckSequenceType",
                          EnumValue (WifiAcknowledgment::DL_MU_TF_MU_BAR));
	if (verbose) {
		LogComponentEnable("DceNs3SocketFdFactory", LOG_LEVEL_ALL);
		//LogComponentEnable("DceFd", LOG_LEVEL_ALL);
		LogComponentEnable("Ipv4EndPointDemux", LOG_LEVEL_ALL);
		LogComponentEnable("DceUnixDatagramSocketFd", LOG_LEVEL_ALL);
		LogComponentEnable("DceLocalSocketFd", LOG_LEVEL_ALL);
		LogComponentEnable("UdpL4Protocol", LOG_LEVEL_ALL);
		LogComponentEnable("UdpSocketImpl", LOG_LEVEL_ALL);		
	}
	GlobalValue::Bind ("ChecksumEnabled", BooleanValue (true));
	Time::SetResolution (Time::NS);
	Time sendPeriod,scheduleDuration,simulationDuration;
	simulationDuration = 2*scheduleDuration*NUMBER_OF_SCHEDULE_ENTRYS;
	sendPeriod = MilliSeconds(250);
	CallbackValue timeSource = MakeCallback(&callbackfunc);

	// ======================================================================
	// Create Devices and each connections between devices
	// ----------------------------------------------------------------------
	
	//Create devices	
	NodeContainer wireStaNodeContainer;
	wireStaNodeContainer.Create(nWire);
	NodeContainer switchNodeContainer;
	switchNodeContainer.Create(nSwitch); 
	NodeContainer EndSTANodeContainer;
	EndSTANodeContainer.Create(nAP);

	// Create link between switches
	CsmaHelper csmaX;
	csmaX.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
	csmaX.SetChannelAttribute ("Delay", TimeValue (NanoSeconds (10560)));

	NetDeviceContainer switchFullLink;
	switchFullLink = csmaX.Install (switchNodeContainer);

	// Create container for switch0 and the link to switch1
	NetDeviceContainer switch0Link;
	switch0Link.Add(switchFullLink.Get(0));

	// Create link between switch0 and AP0
	CsmaHelper csmaY;
	csmaY.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
	csmaY.SetChannelAttribute ("Delay", TimeValue (NanoSeconds (6560)));
	NetDeviceContainer switchAPLink;
	switchAPLink = csmaX.Install (NodeContainer(switchNodeContainer.Get (0), EndSTANodeContainer.Get(0)));

	// Create container for the link and devices
	NetDeviceContainer APDevices;
	APDevices.Add(switchAPLink.Get(1)); //link to switch0 and AP0
	switch0Link.Add(switchAPLink.Get(0)); // link to AP0 and switch0

	// Create the csma links, from each terminal to the switch1 
	CsmaHelper csma; 
	csma.SetChannelAttribute ("DataRate", StringValue ("10Mbps"));
	csma.SetChannelAttribute ("Delay", TimeValue (NanoSeconds (560)));
	
	// Create device with link to switch1
	NetDeviceContainer wireDevices;
	NetDeviceContainer switch1Link;
	for (uint32_t i = 0; i < nWire; i++) {
		NetDeviceContainer link = csma.Install(NodeContainer(wireStaNodeContainer.Get (i), switchNodeContainer.Get(1)));
		wireDevices.Add(link.Get (0));
		switch1Link.Add(link.Get (1));
	}
	switch1Link.Add(switchFullLink.Get (1));

	// ======================================================================
	// Install internet stack
	// ----------------------------------------------------------------------
	InternetStackHelper stack;
	stack.Install(wireStaNodeContainer);
	stack.Install(switchNodeContainer);
	stack.Install(EndSTANodeContainer);	


	// ======================================================================
	// Assign address to devices
	// ----------------------------------------------------------------------
	Ipv4AddressHelper address;
	address.SetBase ("192.168.5.0", "255.255.255.0");
	Ipv4InterfaceContainer wireInterfaces;
	wireInterfaces = address.Assign (wireDevices);
	Ipv4InterfaceContainer EndSTAInterfaces;
	EndSTAInterfaces = address.Assign (APDevices);

	
	// ======================================================================
	// Install bridging code on each switch
	// ----------------------------------------------------------------------
	BridgeHelper bridge;
	
	NetDeviceContainer switch0DeviceContainer;
	NetDeviceContainer switch1DeviceContainer;
	
	switch0DeviceContainer = bridge.Install(switchNodeContainer.Get(0), switch0Link);
	switch1DeviceContainer = bridge.Install(switchNodeContainer.Get(1), switch1Link);

	// ======================================================================
	// Iperf Setup
	// ----------------------------------------------------------------------
	int runTime = 2;
	trafficNo = 2;

	Time StartTime = Seconds(2);
	Time StopTime = Seconds(5);
	ClientSetup client;
	ServerSetup server;

	/**
	 * @brief DL WifiSTA0 <--- WireSTA0 
	 * 
	 */
	client.install(wireStaNodeContainer.Get(0), EndSTAInterfaces.Get (0), runTime, trafficNo, StartTime, StopTime);
	server.install(EndSTANodeContainer.Get(0));
	

	// ======================================================================
	Simulator::Schedule (Seconds (0), &Ipv4GlobalRoutingHelper::PopulateRoutingTables);

	FlowMonitorHelper flowmon;
  	Ptr<FlowMonitor> monitor = flowmon.InstallAll();

	Simulator::Stop (Seconds (simulationTime));

	/**
	 * Saving output as .pcap file
	*/
	//csma.EnablePcap ("TSNWifi-wire", APDevices.Get (0), true);
	//csma.EnablePcap ("TSNWifi-wire", wireDevices.Get (0), true);
	//csma.EnablePcap ("TSNWifi-Switch1-AP", switchFullLink.Get (1), true);
	//csma.EnablePcap ("TSNWifi-Switch1-Node0", switch1Link.Get (0), false);
	//csma.EnablePcap ("TSNWifi-Switch1-Switch0", switch1Link.Get (3), true);
	//csma.EnablePcap ("TSNWifi-Switch0-Switch1", switchFullLink.Get (0), false);

	Simulator::Run ();

	// ======================================================================
	// Additional information such as delay, jitter and packet loss etc.
	// ----------------------------------------------------------------------

	uint32_t SentPackets = 0;
	uint32_t ReceivedPackets = 0;
	uint32_t LostPackets = 0;
	int j=0;
	float AvgThroughput = 0;
	Time Jitter;
	Time Delay;

	Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier> (flowmon.GetClassifier ());
	std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats ();

	for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator iter = stats.begin (); iter != stats.end (); ++iter)
	{
		Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow (iter->first);

		NS_LOG_UNCOND("\n----Flow ID:" <<iter->first);
		NS_LOG_UNCOND("Src Addr " <<t.sourceAddress << " Dst Addr "<< t.destinationAddress);
		NS_LOG_UNCOND("Sent Packets=" <<iter->second.txPackets);
		NS_LOG_UNCOND("Received Packets =" <<iter->second.rxPackets);
		//NS_LOG_UNCOND("Lost Packets =" <<iter->second.txPackets-iter->second.rxPackets);
		NS_LOG_UNCOND("Packet delivery ratio =" <<iter->second.rxPackets*100/iter->second.txPackets << "%");
		//NS_LOG_UNCOND("Packet loss ratio =" << (iter->second.txPackets-iter->second.rxPackets)*100/iter->second.txPackets << "%");
		NS_LOG_UNCOND("Packet loss percentage =" << iter->second.txPackets-iter->second.rxPackets << "/" << iter->second.txPackets << "(" << (iter->second.txPackets-iter->second.rxPackets)*100/iter->second.txPackets << "%)");
		NS_LOG_UNCOND("Avg. Delay =" << NanoSeconds(((iter->second.delaySum).GetInteger())/iter->second.rxPackets));
		NS_LOG_UNCOND("Sum. Delay =" << iter->second.delaySum);
		NS_LOG_UNCOND("Avg. Jitter =" << NanoSeconds(((iter->second.jitterSum).GetInteger())/iter->second.rxPackets));
		NS_LOG_UNCOND("Sum. Jitter =" <<iter->second.jitterSum); //
		/**
		 * @brief check how the jitter is computed
		 * 	Time jitter = stats.lastDelay - delay;
			if (jitter > Seconds (0))
				{
					stats.jitterSum += jitter;
					stats.jitterHistogram.AddValue (jitter.GetSeconds ());
				}
		 * 
		 */
		NS_LOG_UNCOND("Throughput =" <<iter->second.rxBytes * 8.0/(iter->second.timeLastRxPacket.GetSeconds()-iter->second.timeFirstTxPacket.GetSeconds())/1024<<"Kbps");

		SentPackets = SentPackets +(iter->second.txPackets);
		ReceivedPackets = ReceivedPackets + (iter->second.rxPackets);
		LostPackets = LostPackets + (iter->second.txPackets-iter->second.rxPackets);
		AvgThroughput = AvgThroughput + (iter->second.rxBytes * 8.0/(iter->second.timeLastRxPacket.GetSeconds()-iter->second.timeFirstTxPacket.GetSeconds())/1024);
		Delay = Delay + (iter->second.delaySum);
		Jitter = Jitter + (iter->second.jitterSum);

		j = j + 1;

	}

	AvgThroughput = AvgThroughput/j;
	NS_LOG_UNCOND("\n--------Total Results of the simulation----------");
	NS_LOG_UNCOND("Total sent packets  =" << SentPackets);
	NS_LOG_UNCOND("Total Received Packets =" << ReceivedPackets);
	NS_LOG_UNCOND("Total Lost Packets =" << LostPackets);
	NS_LOG_UNCOND("Packet Loss ratio =" << ((LostPackets*100)/SentPackets)<< "%");
	NS_LOG_UNCOND("Packet delivery ratio =" << ((ReceivedPackets*100)/SentPackets)<< "%");
	NS_LOG_UNCOND("Average Throughput =" << AvgThroughput<< "Kbps");
	NS_LOG_UNCOND("End to End Delay =" << Delay);
	NS_LOG_UNCOND("End to End Jitter delay =" << Jitter);
	NS_LOG_UNCOND("Total Flow id " << j);

	/**
	 * Saving output as .xml file
	*/
	//monitor->SerializeToXmlFile("manet-routing.xml", true, true);

	Simulator::Destroy ();
	

	return 0;
}


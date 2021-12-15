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
#include "sleep-cycle-application.h"
#include "switch-trace-application.h"
#include "send-action-frame-application.h"

#include "ns3/dce-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/netanim-module.h"
#include "ns3/constant-position-mobility-model.h"
#include "ccnx/misc-tools.h"

#include "iperf3-setup.h"
#include "wifi-setup.h"
#include "BBB-priority.h"
#define NUMBER_OF_SCHEDULE_ENTRYS 100

//	Wifi 192.168.1.0			      			LAN 192.168.5.0
//	    n1 ----\				        			/--- n4
//	    n2 ----- n0 ---- |Switch0| ---- |Switch1| ------ n5
//	    n3 ----/  | 		 	        			\--- n6
//	              *
//		      	 AP       

/**
 * For now 5.3->UDP->1.3 and 5.2->Video->1.2
*/

/**
 * Switches and STA TWT cycle
 * 
 * 				  T=0															T=100ms
 * TAS on Switches |---Prio 5---|-----All closed----|------------Prio 0----------|
 * 							   20ms				  50ms
 * W1			   |------------Resume--------------|-----------Suspend----------|
 * 												  50ms
 * W2			   |------------Suspend-------------|-----------Resume-----------|
 * 											  	  50ms
*/

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("TSNWifi");

int32_t ipv4PacketFilterPrio5(Ptr<QueueDiscItem> item){
  return 5;
}

int32_t ipv4PacketFilterPrio0(Ptr<QueueDiscItem> item){
  return 0;
}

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
	int mcs {11};
	std::string dlAckSeqType {"MU-BAR"};
	//double frequency {5}; //whether 2.4, 5 or 6 GHz
	//uint8_t maxChannelWidth = frequency == 2.4 ? 40 : 160;
	int channelWidth = 20;
	int gi = 800;
	bool useExtendedBlockAck {false};

	nWire = nWire == 0 ? 3 : nWire;
	CommandLine cmd;
	cmd.AddValue("nWire", "Number of BBB nodes", nWire);
	cmd.AddValue("nWifi", "Number of Wifi nodes", nWifi);
	cmd.AddValue("nSwitch", "Number of Switch", nSwitch);
	cmd.AddValue("nAP", "Number of Access Point", nAP);
	cmd.AddValue("verbose", "Tell echo applications to log if true", verbose);
	cmd.AddValue ("mcs", "if set, limit testing to a specific MCS (0-11)", mcs);
	cmd.AddValue ("dlAckType", "Ack sequence type for DL OFDMA (NO-OFDMA, ACK-SU-FORMAT, MU-BAR, AGGR-MU-BAR)",
                dlAckSeqType);
	cmd.AddValue ("channelWidth", "Channel Width", channelWidth);
	cmd.AddValue ("gi", "Gaurd Interval", gi);
	cmd.AddValue ("useExtendedBlockAck", "Enable/disable use of extended BACK", useExtendedBlockAck);
	cmd.Parse(argc, argv);
	Config::SetDefault ("ns3::WifiDefaultAckManager::DlMuAckSequenceType",
                          EnumValue (WifiAcknowledgment::DL_MU_TF_MU_BAR));
	if (verbose) {
		//LogComponentEnable ("VideoStreamClientApplication", LOG_LEVEL_INFO);
  		//LogComponentEnable ("VideoStreamServerApplication", LOG_LEVEL_INFO);
		//LogComponentEnable("UdpClient", LOG_LEVEL_INFO);
		//LogComponentEnable("UdpServer", LOG_LEVEL_INFO);
		LogComponentEnable("SleepCycleApplication", LOG_LEVEL_INFO);
		//LogComponentEnable("DceFd", LOG_LEVEL_FUNCTION);
		LogComponentEnable("DceLocalSocketFd", LOG_LEVEL_INFO);
		//LogComponentEnable("DceUnixStreamSocketFd", LOG_LEVEL_FUNCTION);
		//LogComponentEnable("DceUnixSocketFd", LOG_LEVEL_FUNCTION);
		//LogComponentEnable("Ipv4EndPointDemux", LOG_LEVEL_FUNCTION);
		LogComponentEnable("UdpSocketImpl", LOG_LEVEL_FUNCTION);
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
	NodeContainer wireNodeContainer;
	wireNodeContainer.Create(nWire);
	NodeContainer switchNodeContainer;
	switchNodeContainer.Create(nSwitch); 
	NodeContainer APNodeContainer;
	APNodeContainer.Create(nAP);
	NodeContainer wifiStaNodes;
  	wifiStaNodes.Create (nWifi);

	// Create link between switches
	CsmaHelper csmaX;
	csmaX.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
	csmaX.SetChannelAttribute ("Delay", TimeValue (NanoSeconds (6560)));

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
	switchAPLink = csmaX.Install (NodeContainer(switchNodeContainer.Get (0), APNodeContainer.Get(0)));

	// Create container for the link and devices
	NetDeviceContainer APDevices;
	APDevices.Add(switchAPLink.Get(1)); //link to switch0 and AP0
	switch0Link.Add(switchAPLink.Get(0)); // link to AP0 and switch0

	// Create the csma links, from each terminal to the switch1 
	CsmaHelper csma; 
	csma.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
	csma.SetChannelAttribute ("Delay", TimeValue (NanoSeconds (6560)));
	
	// Create device with link to switch1
	NetDeviceContainer wireDevices;
	NetDeviceContainer switch1Link;
	for (uint32_t i = 0; i < nWire; i++) {
		NetDeviceContainer link = csma.Install(NodeContainer(wireNodeContainer.Get (i), switchNodeContainer.Get(1)));
		wireDevices.Add(link.Get (0));
		switch1Link.Add(link.Get (1));
	}
	switch1Link.Add(switchFullLink.Get (1));

	// ======================================================================
	// Create Wifi helper
	// ----------------------------------------------------------------------
	
	NetDeviceContainer apDevices, staDevices;

	WifiSetup wifi;
	wifi.ConfigureDevices(APNodeContainer, wifiStaNodes);
	apDevices = wifi.GetNetDeviceContainerAP();
	staDevices = wifi.GetNetDeviceContainerSTA();

	// ======================================================================
	// Install internet stack
	// ----------------------------------------------------------------------
	InternetStackHelper stack;
	stack.Install(wireNodeContainer);
	stack.Install(switchNodeContainer);
	//stack.Install(APNodeContainer);	
	//stack.Install(wifiStaNodes);

	// ======================================================================
	// Scheduling the packets
	// ----------------------------------------------------------------------
	TrafficControlHelper tsnHelperBBB1, tsnHelperBBB2, tsnHelperSwitch1, tsnHelperSwitch0;
	NetDeviceListConfig schedulePlanBBB1, schedulePlanBBB2, schedulePlanSwitch1,schedulePlanSwitch0;
	scheduleDuration = Seconds(1);
	
	/*NUMBER_OF_SCHEDULE_ENTRYS = 100, 100ms * 100 = 10secs*/
	for (int i = 0; i < NUMBER_OF_SCHEDULE_ENTRYS; i++)
	{
		/**
		 * Install in switch1 and switch0. 
		*/
		schedulePlanSwitch1.Add(MilliSeconds(20),{0,1,0,0,0,0,0,0});
		schedulePlanSwitch1.Add(MilliSeconds(30),{0,0,0,0,0,1,0,0});
		schedulePlanSwitch1.Add(MilliSeconds(50),{0,1,0,0,0,0,0,0});

		schedulePlanSwitch0.Add(MilliSeconds(20),{0,1,0,0,0,0,0,0});
		schedulePlanSwitch0.Add(MilliSeconds(50),{0,0,0,0,0,0,0,0});
		schedulePlanSwitch0.Add(MilliSeconds(30),{0,0,0,0,0,1,0,0});
	}

	BBBPrio prio5;
	prio5.SetPrio(5);
	prio5.install(wireDevices.Get(nWire-3));
	BBBPrio prio0;
	prio0.SetPrio(0);
	prio0.install(wireDevices.Get(nWire-2));


	tsnHelperSwitch1.SetRootQueueDisc("ns3::TasQueueDisc", 
									"NetDeviceListConfig", NetDeviceListConfigValue(schedulePlanSwitch1), 
									"TimeSource", timeSource,
									"DataRate", StringValue ("5Mbps"));
	tsnHelperSwitch1.AddPacketFilter(0,"ns3::TsnIpv4PacketFilter","Classify",CallbackValue(MakeCallback(&ipv4PacketFilterPrio0)));
	
	tsnHelperSwitch0.SetRootQueueDisc("ns3::TasQueueDisc", 
									"NetDeviceListConfig", NetDeviceListConfigValue(schedulePlanSwitch0), 
									"TimeSource", timeSource,
									"DataRate", StringValue ("5Mbps"));
	tsnHelperSwitch0.AddPacketFilter(0,"ns3::TsnIpv4PacketFilter","Classify",CallbackValue(MakeCallback(&ipv4PacketFilterPrio0)));

	/**
	 * QueueDiscHelper needs to install the queuedisc on the correct netdevice.
	 * switchFullLink.Get(1) = netdevice(on switch1) with the port that is connected to switch0.
	 * switchAPLink.Get(0) = netdevice(on switch0) with the port that is connected to the AP.
	 * 
	 * STA1<------AP<-------Switch0<-------Switch1<-----BBB1
	*/
	QueueDiscContainer a = tsnHelperSwitch1.Install (switchFullLink.Get(1));
	QueueDiscContainer b = tsnHelperSwitch0.Install (switchAPLink.Get(0));

	// ======================================================================
	// Assign address to devices
	// ----------------------------------------------------------------------
	Ipv4AddressHelper address;
	address.SetBase ("192.168.5.0", "255.255.255.0");
	Ipv4InterfaceContainer wireInterfaces;
	wireInterfaces = address.Assign (wireDevices);
	Ipv4InterfaceContainer APInterfaces;
	APInterfaces = address.Assign (APDevices);

	address.SetBase ("192.168.1.0", "255.255.255.0");
	Ipv4InterfaceContainer staInterfaces;
	staInterfaces = address.Assign (staDevices);
	Ipv4InterfaceContainer APWifiInterfaces;
	APWifiInterfaces = address.Assign (apDevices);

	
	// ======================================================================
	// Install bridging code on each switch
	// ----------------------------------------------------------------------
	BridgeHelper bridge;
	
	NetDeviceContainer switch1DeviceContainer;
	NetDeviceContainer switch2DeviceContainer;
	
	switch1DeviceContainer = bridge.Install(switchNodeContainer.Get(0), switch0Link);
	switch2DeviceContainer = bridge.Install(switchNodeContainer.Get(1), switch1Link);

	// ======================================================================
	// Iperf
	// ----------------------------------------------------------------------
	int runTime = 4;
	int trafficNo = 10;
	ClientSetup client;
	client.install(wireNodeContainer.Get(nWire-3), staInterfaces.Get (nWifi-3), runTime, trafficNo);

	ServerSetup server;
	server.install(wifiStaNodes.Get(nWifi-3));
	
	// ======================================================================
	// Sleep Resume cycle application
	// ----------------------------------------------------------------------

	//Node 1
	Ptr<SleepCycleApplication> app_1 = CreateObject<SleepCycleApplication>();
	app_1->SetStaID(3);
    app_1->SetStartTime (Seconds (0.2));
    app_1->SetStopTime (Seconds (simulationTime));
    wifiStaNodes.Get(nWifi-3)->AddApplication (app_1);
	
	//Node2
	Ptr<SleepCycleApplication> app_2 = CreateObject<SleepCycleApplication>();
	app_2->SetStaID(2);
    app_2->SetStartTime (Seconds (0.2));
    app_2->SetStopTime (Seconds (simulationTime));
	//wifiStaNodes.Get(nWifi-2)->AddApplication (app_2);

	// ======================================================================
	// Send action frame application, every parameters in MilliSeconds
	// ----------------------------------------------------------------------

	Ptr<SendActionFrameApplication> action1 = CreateObject<SendActionFrameApplication>();
    action1->SetFrequency(MilliSeconds(100));
	action1->SetStaID(1);
	action1->SetWakeDuration(50);
	action1->SetWakeInterval(100);
	action1->SetWakeTime(0);
    action1->SetStartTime (Seconds (1));
    action1->SetStopTime (Seconds (simulationTime));
	APNodeContainer.Get(0)->AddApplication (action1);

	Ptr<SendActionFrameApplication> action2 = CreateObject<SendActionFrameApplication>();
    action2->SetFrequency(MilliSeconds(100));
	action2->SetStaID(3);
	action2->SetWakeDuration(50);
	action2->SetWakeInterval(100);
	action2->SetWakeTime(50);
    action2->SetStartTime (Seconds (1));
    action2->SetStopTime (Seconds (simulationTime));
	APNodeContainer.Get(0)->AddApplication (action2);

	// ======================================================================
	// Video flow
	// ----------------------------------------------------------------------
	/**
	 * The server will be sending the frames to the client. 
	 * Meaning, STA will be client and BBB will be server.
	*/
/*
	VideoStreamClientHelper videoClient (wireInterfaces.GetAddress(nWire-2), 5000);
    ApplicationContainer clientAppVideo = videoClient.Install (wifiStaNodes.Get(nWifi-2));
    clientAppVideo.Start (Seconds (0.5));
    clientAppVideo.Stop (Seconds (simulationTime));

    VideoStreamServerHelper videoServer (5000);
    videoServer.SetAttribute ("MaxPacketSize", UintegerValue (1440));
    videoServer.SetAttribute ("FrameFile", StringValue ("./scratch/TSNWifi/frameList.txt"));
    //videoServer.SetAttribute ("FrameFile", StringValue ("./scratch/videoStreamer/small.txt"));
	videoServer.SetAttribute ("Interval", TimeValue(Seconds (0.1)) ); //should be able to varies

	/**
	 * @brief check the interval, should be able to varies
	 * 
	 */
/*
    ApplicationContainer serverAppVideo = videoServer.Install (wireNodeContainer.Get(nWire-2));
    serverAppVideo.Start (Seconds (0.5));
    serverAppVideo.Stop (Seconds (simulationTime));
*/
	// ======================================================================
	Simulator::Schedule (Seconds (0), &Ipv4GlobalRoutingHelper::PopulateRoutingTables);

	FlowMonitorHelper flowmon;
  	Ptr<FlowMonitor> monitor = flowmon.InstallAll();

	Simulator::Stop (Seconds (simulationTime));

	/**
	 * Saving output as .pcap file
	*/
	//csma.EnablePcap ("TSNWifi-wire", wireDevices.Get (nWire-3), false);
	//csma.EnablePcap ("TSNWifi-wire", wireDevices.Get (nWire-2), false);
	//wifi.EnablePcap ("TSNWifi-wireless", staDevices.Get (nWifi-3), false);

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
		NS_LOG_UNCOND("Lost Packets =" <<iter->second.txPackets-iter->second.rxPackets);
		NS_LOG_UNCOND("Packet delivery ratio =" <<iter->second.rxPackets*100/iter->second.txPackets << "%");
		NS_LOG_UNCOND("Packet loss ratio =" << (iter->second.txPackets-iter->second.rxPackets)*100/iter->second.txPackets << "%");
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

#include "iperf-setup.h"
#include "ns3/dce-module.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/ipv4.h"
#include "ns3/ipv4-address.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("ClientSetup");

ClientSetup::ClientSetup(){}
ClientSetup::~ClientSetup () {}

void ClientSetup::install (Ptr<Node> ClientNode, std::pair<Ptr<ns3::Ipv4>, uint32_t> returnValue, int runTime, int trafficNo, Time StartTime, Time StopTime)
{
    DceManagerHelper dceManager;
  	dceManager.SetTaskManagerAttribute ("FiberManagerType", StringValue ("UcontextFiberManager"));

    dceManager.Install (ClientNode);

  	Ptr<Ipv4> serverIpv4 = returnValue.first;
  	uint32_t serverIndex = returnValue.second;
	
	DceApplicationHelper dce;
	ApplicationContainer apps;
	std::ostringstream serverIp;

	dce.SetStackSize (1 << 20);

	dce.SetBinary ("iperf");
	dce.ResetArguments ();
	dce.ResetEnvironment ();
	dce.AddArgument ("-c");

	// Extract server IP address
	Ipv4Address serverAddress = serverIpv4->GetAddress (serverIndex, 0).GetLocal ();
	serverAddress.Print (serverIp);

	dce.AddArgument (serverIp.str());
	//dce.AddArgument ("-i");
	//dce.AddArgument ("0.1");
	dce.AddArgument ("--time");
	
	std::ostringstream oss;
	oss << runTime;
	dce.AddArgument (oss.str());

	dce = SetTraffic(dce, trafficNo);

	int nodeId = ClientNode->GetId ();
	UtilsEnsureDirectoryExists (UtilsGetAbsRealFilePath (nodeId, "/tmp"));
	apps = dce.InstallInNode (ClientNode);
	apps.Start (StartTime);
	apps.Stop (StopTime);

}

DceApplicationHelper ClientSetup::SetTraffic(DceApplicationHelper dce, int trafficNo)
{	
	switch(trafficNo){
        case 1: // interval less than 2ms and 30-100byte pro packet, fixed
            dce.AddArgument ("-u");
			dce.AddArgument ("-b");
			dce.AddArgument ("210K");
			dce.AddArgument ("-l");
			dce.AddArgument ("50B");
			//dce.AddArgument ("--max-pacing-rate");
			//dce.AddArgument ("1900");
            break;
        case 2: // interval less than 2-20ms and 50-1000byte pro packet, fixed
            dce.AddArgument ("-u");
			dce.AddArgument ("-b");
			dce.AddArgument ("400K");
			dce.AddArgument ("-l");
			dce.AddArgument ("500B");
			//dce.AddArgument ("--max-pacing-rate");
			//dce.AddArgument ("10000"); //10ms
            break;
        case 3:
            dce.AddArgument ("-u");
			dce.AddArgument ("-b");
			dce.AddArgument ("400K");
			dce.AddArgument ("-l");
			dce.AddArgument ("50B");
			//dce.AddArgument ("--max-pacing-rate");
			//dce.AddArgument ("10000"); //10ms
			dce.AddArgument ("-P");
			dce.AddArgument ("10");
            break;
        default:
            dce.AddArgument ("-u");
			dce.AddArgument ("-l");
			dce.AddArgument ("99b");
			dce.AddArgument ("-b");
			dce.AddArgument ("7.95K");
			//dce.AddArgument ("-k");
			//dce.AddArgument ("80");
            break;
        } 
	dce.AddArgument ("-i");
	dce.AddArgument ("0.1");
	
	return dce;
}

ServerSetup::ServerSetup(){}
ServerSetup::~ServerSetup () {}

void ServerSetup::install (Ptr<Node> ServerNode)
{
    DceManagerHelper dceManager;
  	dceManager.SetTaskManagerAttribute ("FiberManagerType", StringValue ("UcontextFiberManager"));

	dceManager.Install (ServerNode);

	DceApplicationHelper dce;
	ApplicationContainer apps;

	dce.SetStackSize (1 << 20);

	// Launch iperf server on node 1
	dce.SetBinary ("iperf");
	dce.ResetArguments ();
	dce.ResetEnvironment ();
	dce.AddArgument ("-s");
	dce.AddArgument ("-u");
	dce.AddArgument ("-i");
	dce.AddArgument ("0.1");
	
	int nodeId = ServerNode->GetId ();
	UtilsEnsureDirectoryExists (UtilsGetAbsRealFilePath (nodeId, "/tmp"));
	apps = dce.InstallInNode (ServerNode);

	apps.Start (Seconds (0.0));

}

}

#include "iperf3-setup.h"
#include "ns3/dce-module.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/ipv4.h"
#include "ns3/ipv4-address.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("ClientSetup");

ClientSetup::ClientSetup(){}
ClientSetup::~ClientSetup () {}

void ClientSetup::install (Ptr<Node> ClientNode, std::pair<Ptr<ns3::Ipv4>, uint32_t> returnValue, int runTime, int trafficNo)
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

	dce.SetBinary ("iperf3");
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
	//dce.AddArgument ("-d");
	dce = SetTraffic(dce, trafficNo);

	int nodeId = ClientNode->GetId ();
	UtilsEnsureDirectoryExists (UtilsGetAbsRealFilePath (nodeId, "/tmp"));
	apps = dce.InstallInNode (ClientNode);
	apps.Start (Seconds (0.5));
	int simulation = runTime + 3;
	apps.Stop (Seconds (simulation));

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
			dce.AddArgument ("--max-pacing-rate");
			dce.AddArgument ("1900");
            break;
        case 2: // interval less than 2ms and 50byte pro packet, fixed
            dce.AddArgument ("-u");
			dce.AddArgument ("-b");
			dce.AddArgument ("50K");
			dce.AddArgument ("-l");
			dce.AddArgument ("75B");
            break;
        case 3:
            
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
	dce.SetBinary ("iperf3");
	dce.ResetArguments ();
	dce.ResetEnvironment ();
	dce.AddArgument ("-s");
	//dce.AddArgument ("-B 192.168.1.1");
	dce.AddArgument ("-i");
	dce.AddArgument ("0.1");
	
	int nodeId = ServerNode->GetId ();
	UtilsEnsureDirectoryExists (UtilsGetAbsRealFilePath (nodeId, "/tmp"));
	apps = dce.InstallInNode (ServerNode);

	apps.Start (Seconds (0.0));

}

}
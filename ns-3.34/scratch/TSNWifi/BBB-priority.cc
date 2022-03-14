#include "BBB-priority.h"

#include "ns3/tsn-module.h"
#include "ns3/traffic-control-module.h"

#include "ns3/queue-disc-container.h"
namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("BBBPrio");

BBBPrio::BBBPrio(){}
BBBPrio::~BBBPrio () {}

Time callbackfunc(){
  return Simulator::Now();
}
int32_t BBBPrio::ipv4PacketFilterPrio(Ptr<QueueDiscItem> item){
  return m_prio;
}
void BBBPrio::install (Ptr<ns3::NetDevice> node)
{
    TrafficControlHelper tsnHelperBBB;
	NetDeviceListConfig schedulePlanBBB;
	CallbackValue timeSource = MakeCallback(&callbackfunc);
	
	/*NUMBER_OF_SCHEDULE_ENTRYS = 100, 100ms * 100 = 10secs*/
	for (int i = 0; i < 100; i++)
	{
		/**
		 * Use in BBB to tag the packets with all gate opened.
		*/
		schedulePlanBBB.Add(MilliSeconds(1000),{1,1,1,1,1,1,1,1});
	}

    tsnHelperBBB.SetRootQueueDisc("ns3::TasQueueDisc", "NetDeviceListConfig", NetDeviceListConfigValue(schedulePlanBBB), "TimeSource", timeSource,"DataRate", StringValue ("5Mbps"));
	tsnHelperBBB.AddPacketFilter(0,"ns3::TsnIpv4PacketFilter","Classify",CallbackValue(MakeCallback(&BBBPrio::ipv4PacketFilterPrio, this)));

	QueueDiscContainer qdiscsBBB = tsnHelperBBB.Install (node);

}

void BBBPrio::SetPrio (int prio)
{
    m_prio = prio;
}

}
#include "Sta-priority.h"

#include "ns3/tsn-module.h"
#include "ns3/traffic-control-module.h"

#include "ns3/queue-disc-container.h"
namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("StaPrio");

StaPrio::StaPrio(){}
StaPrio::~StaPrio () {}

Time callbackfunc(){
  return Simulator::Now();
}
int32_t StaPrio::ipv4PacketFilterPrio(Ptr<QueueDiscItem> item){
  return m_prio;
}
void StaPrio::install (Ptr<ns3::NetDevice> node)
{
    TrafficControlHelper tsnHelperSta;
	NetDeviceListConfig schedulePlanSta;
	CallbackValue timeSource = MakeCallback(&callbackfunc);
	
	/*NUMBER_OF_SCHEDULE_ENTRYS = 100, 100ms * 100 = 10secs*/
	for (int i = 0; i < 100; i++)
	{
		/**
		 * Use in Sta to tag the packets with all gate opened.
		*/
		schedulePlanSta.Add(MilliSeconds(1000),{1,1,1,1,1,1,1,1});
	}

    tsnHelperSta.SetRootQueueDisc("ns3::TasQueueDisc", "NetDeviceListConfig", NetDeviceListConfigValue(schedulePlanSta), "TimeSource", timeSource,"DataRate", StringValue ("5Mbps"));
	tsnHelperSta.AddPacketFilter(0,"ns3::TsnIpv4PacketFilter","Classify",CallbackValue(MakeCallback(&StaPrio::ipv4PacketFilterPrio, this)));

	QueueDiscContainer qdiscsSta = tsnHelperSta.Install (node);

}

void StaPrio::SetPrio (int prio)
{
    m_prio = prio;
}

}

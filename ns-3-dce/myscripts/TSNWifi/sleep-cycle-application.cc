#include "ns3/mobility-model.h"
#include "ns3/log.h"
#include "ns3/simulator.h"
#include "sleep-cycle-application.h"
#include "ns3/random-variable-stream.h"
#include "ns3/inet-socket-address.h"
#include "ns3/ipv4-address.h"
#include "ns3/mac-rx-middle.h"
#include "ns3/regular-wifi-mac.h"
#include "ns3/mgt-headers.h"

#define RED_CODE "\033[91m"
#define GREEN_CODE "\033[32m"
#define END_CODE "\033[0m"

/**
 * Wifiphy always start with sleep. 
 * If you want the wifiphy to awake at the beginning of the cycle, use waketime = 0. 
 * If you want the wifiphy to sleep at the beginning of the cycle, use waketime != 0.
 * 
 * Example: WakeInterval = 100ms, WakeDuration = 90ms, WakeTime = 10ms
 * 0ms     10ms                 100ms      110ms                     200ms
 * |--------|---------------------|---------|-------------------------|
 *   Sleep          Awake            Sleep            Awake
*/

namespace ns3
{
  NS_LOG_COMPONENT_DEFINE("SleepCycleApplication");
  NS_OBJECT_ENSURE_REGISTERED(SleepCycleApplication);

TypeId SleepCycleApplication::GetTypeId()
{
    static TypeId tid = TypeId("ns3::SleepCycleApplication")
                .SetParent <Application> ()
                .AddConstructor<SleepCycleApplication> ()
                .AddAttribute ("ID", "Id of the station that will have this Service period",
                      UintegerValue (0),
                      MakeUintegerAccessor (&SleepCycleApplication::m_sta_id),
                      MakeTimeChecker()
                      )
                .AddAttribute ("Interval", "Cycle Interval",
                      TimeValue (MilliSeconds(100)),
                      MakeTimeAccessor (&SleepCycleApplication::m_interval_time),
                      MakeTimeChecker()
                      )
                .AddAttribute ("Offset", "Offset of simulation's start time",
                      TimeValue (MilliSeconds(0)),
                      MakeTimeAccessor (&SleepCycleApplication::m_duration_time),
                      MakeTimeChecker()
                      )
                .AddAttribute ("Sleep", "Sleep time in a cycle",
                      TimeValue (MilliSeconds(0)),
                      MakeTimeAccessor (&SleepCycleApplication::m_wake_time),
                      MakeTimeChecker()
                      )
                ;
    return tid;
}

TypeId SleepCycleApplication::GetInstanceTypeId() const
{
    return SleepCycleApplication::GetTypeId();
}

SleepCycleApplication::SleepCycleApplication()
{
    /**Initialized default values*/
    m_sta_id = 0;
    m_interval_time = MilliSeconds (100); //every 100ms
    m_duration_time = Seconds(0);
    m_wake_time = Seconds(0);
}
SleepCycleApplication::~SleepCycleApplication()
{

}
void
SleepCycleApplication::StartApplication()
{
    NS_LOG_FUNCTION (this);
    
    Ptr<Node> n = GetNode ();

    //This loop is for the multiple devices that will have the same sleep cycle.
    for (uint32_t i = 0; i < n->GetNDevices (); i++)
    {
        
        Ptr<NetDevice> dev = n->GetDevice (i);

        if (dev->GetInstanceTypeId () == WifiNetDevice::GetTypeId())
        {
            m_wifiDevice = DynamicCast <WifiNetDevice> (dev);
            break;
        } 
    }
    if (!m_wifiDevice)
    {
        NS_FATAL_ERROR ("There's no WifiNetDevice in your node");
    }
    Ptr<WifiPhy> phy = m_wifiDevice->GetPhy();
    Ptr<WifiMac> mac = m_wifiDevice->GetMac();
    
    if (mac->GetTypeId () == WifiMac::GetTypeId())
    {
        m_wifiMac = DynamicCast <RegularWifiMac> (mac);
    } 
    else
    {
        NS_FATAL_ERROR ("There's no RegularWifiMac in your node");
    }
    //Set callback from mac layer for action frame
    m_wifiMac->SetVSACallback(MakeCallback (&SleepCycleApplication::Receive, this));
          
}

void 
SleepCycleApplication::Receive(Ptr<WifiMacQueueItem> mpdu)
{
    NS_LOG_FUNCTION(this << "At time " << Simulator::Now ().As (Time::S));
    m_activated = true;
    const WifiMacHeader* hdr = &mpdu->GetHeader ();
    Ptr<Packet> packet = mpdu->GetPacket ()->Copy ();
    
    Mac48Address from = hdr->GetAddr2 ();
    MgtTWTReqHeader reqHdr;
    packet->PeekHeader (reqHdr);
    NS_LOG_INFO ("At time " << Simulator::Now ().As (Time::S) << " station " << m_sta_id << " received action frame from: " << from << " For Sta's ID: " << reqHdr.GetStaID() << " WakeTime: " << reqHdr.GetWakeTime() << " WakeDuration: " << reqHdr.GetWakeDuration() << " WakeInterval: " << reqHdr.GetWakeInterval());
    //NS_LOG_INFO ("At time " << Simulator::Now ().As (Time::S) << " From:" << from << " WakeTime: " << waketime << " WakeDuration: " << wakeduration << " WakeInterval: " << wakeinterval);
    
    
    
    if(m_activated == true && m_running == false && m_sta_id == reqHdr.GetStaID()){
        m_running = true;

        uint16_t waketime = reqHdr.GetWakeTime();
        SetWakeTime(MilliSeconds(waketime));
        uint16_t wakeduration = reqHdr.GetWakeDuration();
        SetWakeDuration(MilliSeconds(wakeduration));
        uint16_t wakeinterval = reqHdr.GetWakeInterval();
        SetWakeInterval(MilliSeconds(wakeinterval));
        Time now = Simulator::Now (); //This is in nanosecond
        int64_t time = now.GetMicroSeconds();
        int64_t remain = wakeinterval*1000 - time%(wakeinterval*1000); //remaining time to be full 100 millisecond, wakeinterval=100ms
        
        NS_LOG_INFO("Time " << time << " Wake Interval " << wakeinterval << " Remain " << remain);
        Simulator::Schedule (MicroSeconds(remain), &SleepCycleApplication::SetWifiPhySleep, this);
        Simulator::Schedule (m_wake_time + MicroSeconds(remain), &SleepCycleApplication::SetWifiPhySleepResume, this);
    }
    return; 
}

void
SleepCycleApplication::SetWifiPhySleepResume()
{
    NS_LOG_FUNCTION (this);
    Simulator::Schedule (Seconds(0), &SleepCycleApplication::SetWifiPhyResume, this);
    Simulator::Schedule (m_duration_time, &SleepCycleApplication::SetWifiPhySleep, this);
    Simulator::Schedule (m_interval_time, &SleepCycleApplication::SetWifiPhySleepResume, this);
}

void
SleepCycleApplication::SetWifiPhySleep()
{   
    NS_LOG_FUNCTION (this);
    Ptr<WifiPhy> phy = m_wifiDevice->GetPhy();
    Address myMacAddress = m_wifiDevice->GetAddress();
    if(!phy->IsStateSleep()){
        phy->SetSleepMode();
        NS_LOG_INFO ("At time " << Simulator::Now ().As (Time::S) << " station " << m_sta_id << " with mac address " <<
                    myMacAddress << " WifiPhy Sleep");
    }
}

void
SleepCycleApplication::SetWifiPhyResume()
{
    NS_LOG_FUNCTION (this);

    Time resume_time = m_interval_time - m_wake_time;
    Ptr<WifiPhy> phy = m_wifiDevice->GetPhy();
    Address myMacAddress = m_wifiDevice->GetAddress();
    
    if(phy->IsStateSleep() && resume_time != Seconds(0)){
        phy->ResumeFromSleep();
        
        NS_LOG_INFO ("At time " << Simulator::Now ().As (Time::S) << " station " << m_sta_id << " with mac address " <<
                    myMacAddress << " WifiPhy Resume");
        
    }
}
void 
SleepCycleApplication::SetStaID (uint16_t id)
{
    NS_LOG_FUNCTION (this << id);
    m_sta_id = id;
}
void 
SleepCycleApplication::SetWakeInterval (Time interval)
{
    NS_LOG_FUNCTION (this << interval);
    m_interval_time = interval;
}
void 
SleepCycleApplication::SetWakeDuration (Time duration)
{
    NS_LOG_FUNCTION (this << duration);
    if(duration <= m_interval_time){
        m_duration_time = duration;
    }
    else{
        NS_FATAL_ERROR ("Wake Duration should not exceed Wake Interval");
    }
    
}
void 
SleepCycleApplication::SetWakeTime (Time wake)
{
    NS_LOG_FUNCTION (this << wake);
    m_wake_time = wake;
}


}//end of ns3


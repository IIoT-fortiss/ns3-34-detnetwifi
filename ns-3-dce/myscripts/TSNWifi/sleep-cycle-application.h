#ifndef WAVETEST_CUSTOM_APPLICATION_H
#define WAVETEST_CUSTOM_APPLICATION_H
#include "ns3/application.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-phy.h"
#include <vector>
#include "ns3/regular-wifi-mac.h"
namespace ns3
{


    class SleepCycleApplication : public ns3::Application
    {
        public: 
            
            static TypeId GetTypeId (void);
            virtual TypeId GetInstanceTypeId (void) const;

            SleepCycleApplication();
            ~SleepCycleApplication();

            void SetStaID(uint16_t id);

            /** \brief Change cycle interval
             */ 
            void SetWakeInterval (Time interval);

            
            /** \brief Offset before start implementing sleep and resume. 
             *          Device start with resume.
             */ 
            void SetWakeDuration (Time duration);

            /** \brief Assign sleep time. Wake time will be cycle - sleep time.
             */ 
            void SetWakeTime (Time wake);

            /** \brief Set WifiPhy to sleep and resume
             */
            void SetWifiPhySleepResume();
            void SetWifiPhySleep();
            void SetWifiPhyResume();

            /**
             *  Phasing action frames
            */
            void Receive(Ptr<WifiMacQueueItem> mpdu);
        private:
            /** \brief This is an inherited function. Code that executes once the application starts
             */
            void StartApplication();
            uint16_t m_sta_id;
            Time m_interval_time; /**< One cycle time of sleep and resume */ 
            Time m_duration_time; /**< Offset at the start of simulation */ 
            Time m_wake_time; /**< Sleep time in one m_cycle_time>*/

            bool m_activated = false;
            bool m_running = false;
            
            Ptr<WifiNetDevice> m_wifiDevice; /**< A WifiNetDevice that is attached to this device */  

            Ptr<RegularWifiMac> m_wifiMac;
            
            //You can define more stuff to record statistics, etc.
    };
}

#endif
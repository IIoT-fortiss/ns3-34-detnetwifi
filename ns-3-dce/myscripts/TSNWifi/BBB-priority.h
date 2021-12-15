#ifndef BBB_PRIO_H
#define BBB_PRIO_H

#include "ns3/dce-module.h"
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/ipv4.h"
#include "ns3/ipv4-address.h"

namespace ns3
{
/** \brief This is a "utility class".
 */
  class BBBPrio
  {
    public:
      BBBPrio ();
      virtual ~BBBPrio ();

      void install (Ptr<ns3::NetDevice> node);
      void SetPrio (int32_t prio);
      int32_t ipv4PacketFilterPrio(Ptr<QueueDiscItem> item);
      int32_t m_prio = 0;
  };

}

#endif 
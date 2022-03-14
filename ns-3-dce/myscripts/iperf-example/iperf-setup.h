#ifndef IPERF3_SETUP_H
#define IPERF3_SETUP_H

#include "ns3/dce-module.h"
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/ipv4.h"
#include "ns3/ipv4-address.h"

namespace ns3
{
/** \brief This is a "utility class".
 */
  class ClientSetup
  {
    public:
      ClientSetup ();
      virtual ~ClientSetup ();

      /**
       * @brief install iperf3 client on to node.
       * 
       * @param node node that will be a client
       * @param returnValue value of server's IP and it's correspond index number
       * @param simulationTime simulation time
       * @return int 0 if sucessful
       */

      void install (Ptr<ns3::Node> node, std::pair<Ptr<ns3::Ipv4>, uint32_t> returnValue, int simulationTime, int trafficNo, Time StartTime, Time StopTime);
      DceApplicationHelper SetTraffic(DceApplicationHelper dce, int trafficNo);

      bool m_udp = true;
  };

  class ServerSetup
  {
    public:
      ServerSetup ();
      virtual ~ServerSetup ();

      /**
       * @brief install iperf3 server on to node.
       * 
       * @param ServerNode node that server will be installed
       */
      void install (Ptr<Node> ServerNode);
  };
}

#endif 

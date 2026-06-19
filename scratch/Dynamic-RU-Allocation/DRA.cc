#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/csma-module.h"
#include "ns3/wifi-module.h"
#include "ns3/applications-module.h"
#include "ns3/bridge-module.h"
#include "ns3/traffic-control-module.h"
#include "ns3/flow-monitor-helper.h"
#include "ns3/yans-wifi-helper.h"
#include "ns3/spectrum-wifi-helper.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/mobility-module.h"
#include "ns3/bridge-helper.h"
#include "ns3/udp-client-server-helper.h"
#include "ns3/applications-module.h"
#include "ns3/wifi-phy.h"
#include "ns3/command-line.h"
#include "ns3/config.h"
#include "ns3/log.h"
#include "ns3/ap-wifi-mac.h"
#include "ns3/sta-wifi-mac.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-information-element.h"
#include "ns3/bridge-module.h"
#include "ns3/ipv4-flow-classifier.h"
#include "ns3/flow-monitor.h"
#include "ns3/traffic-control-module.h"
#include "pcp.h"
#include "ns3/drop-tail-queue.h"
#include "ns3/queue-size.h"
#include "ns3/queue-disc.h"
#include "TrafficClass.h"
#include "ns3/on-off-helper.h"
#include "vlan-tag.h"
#include "ns3/ipv4-interface-container.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/internet-stack-helper.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/bridge-net-device.h"
#include "ns3/constant-rate-wifi-manager.h"
#include "ns3/lte-module.h"
#include "ns3/epc-helper.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/internet-apps-module.h"
#include <map>
#include <iomanip> 


using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("wifi5gintegration");

void ConfigureQoSforUEs(ApplicationContainer &apps, uint32_t uePriority, Time start, Time stop) 
{
  	for (uint32_t i = 0; i < apps.GetN(); i++) 
  	{
    		Ptr<Application> app = apps.Get(i);
    		app->SetStartTime(start + Seconds(uePriority));
    		app->SetStopTime(stop - Seconds(uePriority));
  	}
}

void MapWiFiToSwitchQoS(Ptr<Node> switchNode, NetDeviceContainer eth1Devices)
{
    	TrafficControlHelper tch;
    	tch.SetRootQueueDisc("ns3::FqCoDelQueueDisc");

    	for (uint32_t i = 0; i < eth1Devices.GetN(); ++i)
    	{
        	Ptr<NetDevice> device = eth1Devices.Get(i);
        	if (!device)
        	{
            		NS_LOG_ERROR("Null NetDevice in eth1Devices.");
            		continue;
        	}

        	Ptr<Node> node = device->GetNode();
        	if (!node)
        	{
            		NS_LOG_ERROR("Null Node for NetDevice.");
            		continue;
        	}

        	Ptr<TrafficControlLayer> tc = node->GetObject<TrafficControlLayer>();
        	if (!tc)
        	{
            		NS_LOG_ERROR("TrafficControlLayer not found for Node.");
            		continue;
        	}

        	if (tc->GetRootQueueDiscOnDevice(device))
        	{
            		tc->DeleteRootQueueDiscOnDevice(device);
        	}

        	tch.Install(device);
    	}
}


// configuring QoS for application traffic
void ConfigureQoSTraffic(ApplicationContainer &apps, uint8_t dscp, Time start, Time stop)
{
  	for (uint32_t i = 0; i < apps.GetN(); ++i)
  	{
    		Ptr<Application> app = apps.Get(i);
    		app->SetStartTime(start);
    		app->SetStopTime(stop);

    		Ptr<OnOffApplication> onOffApp = DynamicCast<OnOffApplication>(app);
    		if (onOffApp)
    		{
      			Ptr<Socket> socket = onOffApp->GetSocket();
      			if (socket)
      			{
        			socket->SetIpTos(dscp << 2);
      			}
      			else
      			{
        			NS_LOG_ERROR("Socket is null in ConfigureQoSTraffic.");
      			}
    		}
    		else
    		{
      			NS_LOG_ERROR("Application is not an OnOffApplication.");
    		}
  	}
}

void AddPcpTag(Ptr<const Packet> packet)
{
    	Ptr<Packet> newPacket = packet->Copy();
    	VlanTag vlanTag;
    	vlanTag.SetPcp(5);  
    	newPacket->AddPacketTag(vlanTag);
}

std::map<uint32_t, uint32_t> ruAllocations;

std::map<uint32_t, std::vector<uint32_t>> ruSharing;

std::map<uint32_t, std::vector<uint32_t>> sharedRuAllocations;

bool isValidFlow(Ipv4Address src, Ipv4Address dst);

bool isValidFlow(Ipv4Address src, Ipv4Address dst) 
{
	Ipv4Mask mask("255.255.255.0"); 
    	Ipv4Address network1("192.168.1.0");
    	Ipv4Address network2("192.168.2.0");

    	return ((src.CombineMask(mask) == network1 || src.CombineMask(mask) == network2) &&
            (dst.CombineMask(mask) == network1 || dst.CombineMask(mask) == network2));
           
}

void PrintRUSharing(std::map<uint32_t, std::vector<uint32_t>> &ruSharing) 
{
    	std::cout << "\n================ RU Allocation Table ================\n";
    	std::cout << "RU ID    | Flows Allocated                | Status\n";
    	std::cout << "---------------------------------------------------\n";

    	for (const auto &entry : ruSharing) 
	{
        	uint32_t ruId = entry.first;
        	const std::vector<uint32_t> &flows = entry.second;

        	std::cout << std::setw(8) << ruId << " | "; 

        	for (const auto &flowId : flows) 
		{
           		std::cout << flowId << " ";
        	}

        	if (flows.size() > 1) 
		{
            		std::cout << std::setw(10) << "| SHARED";
        	} 
		else 
		{
            		std::cout << std::setw(10) << "| EXCLUSIVE";
        	}

        	std::cout << std::endl;
    	}

    	std::cout << "===================================================\n" << std::endl;
}

// Dynamically allocate RUs based on active flows
void AllocateRusBasedOnFlows(Ptr<Node> apNode, Ptr<FlowMonitor> monitor, Ptr<Ipv4FlowClassifier> classifier, uint32_t totalRus)
{
    
	std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();
    	uint32_t currentRu = 0;
    	uint32_t sharedRus = 0;

    	std::cout << "RU Allocation based on Flows (Time: " << Simulator::Now().GetSeconds() << " s):" << std::endl;

    	ruSharing.clear();
    	ruAllocations.clear();

    	for (const auto &flow : stats) 
	{
        	FlowId flowId = flow.first;
        	auto fiveTuple = classifier->FindFlow(flowId);

        	std::cout << "Debug: Flow ID: " << flowId
                  	  << " Source IP: " << fiveTuple.sourceAddress
                          << " Destination IP: " << fiveTuple.destinationAddress 
		          << " Source Port: " << fiveTuple.sourcePort
                          << " Destination Port: " << fiveTuple.destinationPort
		      	  << std::endl;
        
        	if (flow.second.rxBytes == 0 && flow.second.txBytes == 0)
        	{
            		std::cout << "Skipping inactive flow: Flow ID " << flowId << std::endl;
            		continue;
        	}

		if (!isValidFlow(fiveTuple.sourceAddress, fiveTuple.destinationAddress)) 
		{
    			std::cout << "Ignoring flow with unexpected IP: Flow ID: " << flowId
              		  	  << " (" << fiveTuple.sourceAddress << " -> " << fiveTuple.destinationAddress << ")" << std::endl;
     			continue;
		}
        
        	uint32_t ruIndex = currentRu % totalRus;
        	ruSharing[ruIndex].push_back(flowId);
		ruAllocations[flowId] = ruIndex; 
        
        	if (ruSharing[ruIndex].size() > 1) 
		{
           	 	sharedRus++;
        	}

        	currentRu++;
    	}

    	PrintRUSharing(ruSharing);

    	std::cout << "Shared RUs = " << sharedRus << "/" << totalRus << std::endl;

    
    	Simulator::Schedule(Seconds(1.0), &AllocateRusBasedOnFlows, apNode, monitor, classifier, totalRus);
}

std::map<uint32_t, std::vector<uint32_t>> ruActiveFlows;

int main(int argc, char *argv[]) 
{
  	uint32_t nSta = 6;
  	double simulationTime = 10.0;
  	double timeSlice = 1.0;
  	uint32_t totalRus = 16;

  	CommandLine cmd;
  	cmd.AddValue("nSta", "Number of stations", nSta);
  	cmd.AddValue("simulationTime", "Simulation time in seconds", simulationTime);
  	cmd.AddValue("timeSlice", "Time slice for each station", timeSlice);
  	cmd.Parse(argc, argv);

  	//LogComponentEnable("UdpClient", LOG_LEVEL_INFO);
  	//LogComponentEnable("UdpServer", LOG_LEVEL_INFO);

  	NodeContainer wifiStaNodes;
  	wifiStaNodes.Create(nSta);
  	NodeContainer wifiApNode;
  	wifiApNode.Create(1);

  	// LTE/gNB Configuration
  	NodeContainer gNbNode, ueNodes;
  	gNbNode.Create(1);
  	ueNodes.Add(wifiStaNodes);

  	// 802.11ax OFDMA requires SpectrumWifiPhyHelper (Yans does not support HE MU-PPDU timing)
  	auto spectrumChannel = CreateObject<MultiModelSpectrumChannel>();
  	auto lossModel = CreateObject<LogDistancePropagationLossModel>();
  	spectrumChannel->AddPropagationLossModel(lossModel);
  	SpectrumWifiPhyHelper phy;
  	phy.SetChannel(spectrumChannel);

  	WifiHelper wifi;
  	wifi.SetStandard(WIFI_STANDARD_80211ax);

  	WifiMacHelper mac;
  	Ssid ssid = Ssid("wifi-5g-integration");

    	phy.Set("ChannelSettings", StringValue("{0, 160, BAND_5GHZ, 0}"));

  	mac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid), "QosSupported", BooleanValue(true));
  	mac.SetMultiUserScheduler("ns3::RrMultiUserScheduler",
  	                          "EnableUlOfdma", BooleanValue(false),
  	                          "EnableBsrp", BooleanValue(false));
  	NetDeviceContainer apDevice = wifi.Install(phy, mac, wifiApNode);

  	mac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid), "QosSupported", BooleanValue(true));
  	NetDeviceContainer staDevices = wifi.Install(phy, mac, wifiStaNodes);

  
  	Ptr<WifiNetDevice> wifiNetDevice = DynamicCast<WifiNetDevice>(apDevice.Get(0));
  	if (!wifiNetDevice) 
  	{
		NS_LOG_ERROR("WifiNetDevice not found in apDevice.");
        	return -1;
  	}
  
  	Ptr<ApWifiMac> apWifiMac = DynamicCast<ApWifiMac>(wifiNetDevice->GetMac());
  	if (!apWifiMac) 
  	{
	  	NS_LOG_ERROR("ApWifiMac not found in WifiNetDevice.");
     	  	return -1;  
  	}
  
    	Ptr<QosTxop> sta1DedicatedTxop = apWifiMac->GetQosTxop(AC_BE);
  	if (sta1DedicatedTxop)
  	{
  		sta1DedicatedTxop->SetMinCw(3);
        	sta1DedicatedTxop->SetMaxCw(7);
       		sta1DedicatedTxop->SetTxopLimit(MicroSeconds(1984));
  	}
  
  	else
  	{
    		NS_LOG_ERROR("Failed to get QosTxop for AC_BE.");
  	} 

  	Ptr<QosTxop> sharedTxop = apWifiMac->GetQosTxop(AC_VI);
  	if (sharedTxop)
  	{
  		sharedTxop->SetMinCw(5);
        	sharedTxop->SetMaxCw(10);
        	sharedTxop->SetTxopLimit(MicroSeconds(2048));
  	}  
  	
	else 
  	{
    		NS_LOG_ERROR("Failed to cast to WifiNetDevice.");
  	}

  	// OFDMA/RU allocation is configured via RrMultiUserScheduler set on the AP mac before install.
  	// NStations controls how many STAs are scheduled per DL OFDMA frame.
  	Config::Set("/NodeList/*/DeviceList/*/Mac/MultiUserScheduler/NStations", UintegerValue(nSta));

  	MobilityHelper mobility;
  	mobility.SetPositionAllocator("ns3::GridPositionAllocator",
                                "MinX", DoubleValue(0.0),
                                "MinY", DoubleValue(0.0),
                                "DeltaX", DoubleValue(5.0),
                                "DeltaY", DoubleValue(10.0),
                                "GridWidth", UintegerValue(3),
                                "LayoutType", StringValue("RowFirst"));

  	mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
  	mobility.Install(wifiApNode);
  	mobility.Install(wifiStaNodes);
  	mobility.Install(gNbNode);
	mobility.Install(ueNodes);

  	InternetStackHelper stack;
  	stack.Install(wifiApNode);
  	stack.Install(wifiStaNodes);
  
  	Ipv4AddressHelper address;
  	address.SetBase("192.168.1.0", "255.255.255.0");
  	Ipv4InterfaceContainer apInterface = address.Assign(apDevice);
  	Ipv4InterfaceContainer staInterfaces = address.Assign(staDevices);

    	Ipv4StaticRoutingHelper routingHelper;
    	Ptr<Ipv4StaticRouting> sta0Routing = routingHelper.GetStaticRouting(wifiStaNodes.Get(0)->GetObject<Ipv4>());
    	sta0Routing->AddNetworkRouteTo("192.168.2.0", "255.255.255.0", "192.168.1.1", 1);
    	Ptr<Ipv4StaticRouting> sta1Routing = routingHelper.GetStaticRouting(wifiStaNodes.Get(1)->GetObject<Ipv4>());
    	sta1Routing->AddNetworkRouteTo("192.168.2.0", "255.255.255.0", "192.168.1.1", 1);


  	Ptr<LteHelper> lteHelper = CreateObject<LteHelper>();
  	Ptr<PointToPointEpcHelper> epcHelper = CreateObject<PointToPointEpcHelper>();
  	lteHelper->SetEpcHelper(epcHelper);

  	Ptr<Node> pgw = epcHelper->GetPgwNode();

  	// Point-to-point link setup for LTE core network
  	PointToPointHelper p2p;
  	p2p.SetDeviceAttribute("DataRate", StringValue("100Gbps"));
  	p2p.SetChannelAttribute("Delay", StringValue("1ms"));

  	NetDeviceContainer gNbDevice = lteHelper->InstallEnbDevice(gNbNode);
  	NetDeviceContainer ueDevice = lteHelper->InstallUeDevice(ueNodes);

   	// Setting strict QoS prioritization with dedicated bearers
   	EpsBearer highPriorityBearer(EpsBearer::GBR_CONV_VOICE);
   	EpsBearer lowPriorityBearer(EpsBearer::NGBR_VIDEO_TCP_DEFAULT);

   	Ptr<EpcTft> tft = Create<EpcTft>();
   	EpcTft::PacketFilter pf;
   	pf.localPortStart = 10000;
   	pf.localPortEnd = 10000;
   	tft->Add(pf);

   	for (uint32_t i = 0; i < ueDevice.GetN(); ++i)
   	{
        	if (i == 0) 
		{
            		// High priority bearer to the first UE
            		lteHelper->ActivateDedicatedEpsBearer(ueDevice.Get(i), highPriorityBearer, tft);
        	} 
		else 
		{
            		// low priority bearer to the second UE
            		lteHelper->ActivateDedicatedEpsBearer(ueDevice.Get(i), lowPriorityBearer, tft);
        	}
   	}

  	// LTE QoS settings on the gNB scheduler
  	lteHelper->SetSchedulerType("ns3::RrFfMacScheduler");
  	Config::SetDefault("ns3::RrFfMacScheduler::HarqEnabled", BooleanValue(true));
  	Config::SetDefault("ns3::RrFfMacScheduler::CqiTimerThreshold", UintegerValue(100));
  
  	// Wired network setup with switch and ETH1 device
  	NodeContainer switchNode, eth1Device;
  	switchNode.Create(1);
  	eth1Device.Create(1);

  	CsmaHelper csma;
  	csma.SetChannelAttribute("DataRate", StringValue("100Mbps"));
  	csma.SetChannelAttribute("Delay", TimeValue(NanoSeconds(6560)));

  	NetDeviceContainer wiredDevices;
  	wiredDevices.Add(csma.Install(NodeContainer(wifiApNode.Get(0), switchNode.Get(0), eth1Device.Get(0))));

  	stack.Install(switchNode);
  	stack.Install(eth1Device);

  	//IP addresses for wired network
  	address.SetBase("192.168.2.0", "255.255.255.0");
  	Ipv4InterfaceContainer ethInterfaces = address.Assign(wiredDevices);

  	wifiApNode.Get(0)->GetObject<Ipv4>()->SetAttribute("IpForward", BooleanValue(true));

  	Ipv4StaticRoutingHelper staticRoutingHelper;
  	
      	for (uint32_t i = 0; i < wifiStaNodes.GetN(); i++)
  	{
    		Ptr<Ipv4StaticRouting> staRouting = staticRoutingHelper.GetStaticRouting(wifiStaNodes.Get(i)->GetObject<Ipv4>());
    		staRouting->SetDefaultRoute(apInterface.GetAddress(0), 1);
  	}

  	for (uint32_t i = 0; i < wifiStaNodes.GetN(); ++i)
	{
    		Ptr<Ipv4> ipv4 = wifiStaNodes.Get(i)->GetObject<Ipv4>();
   	 	Ipv4Address addr = ipv4->GetAddress(1, 0).GetLocal(); // Interface 1, index 0
    		std::cout << "STA " << i << " IP Address: " << addr << std::endl;
	}

	Ptr<Ipv4> ipv4 = wifiApNode.Get(0)->GetObject<Ipv4>();
	Ipv4Address apAddr = ipv4->GetAddress(1, 0).GetLocal();
	std::cout << "AP IP Address: " << apAddr << std::endl;


   	Ptr<Ipv4StaticRouting> ethRouting = staticRoutingHelper.GetStaticRouting(eth1Device.Get(0)->GetObject<Ipv4>());
  	ethRouting->AddNetworkRouteTo("192.168.1.0", "255.255.255.0", ethInterfaces.GetAddress(0), 1);
  
  	MapWiFiToSwitchQoS(switchNode.Get(0), wiredDevices);

  
  	for (uint32_t i = 0; i < wiredDevices.GetN(); i++)
  	{
        	wiredDevices.Get(i)->TraceConnectWithoutContext("MacTx", MakeCallback(&AddPcpTag));
  	}

	// Adding OnOff Application for Wi-Fi STA to gNodeB communication
	uint16_t onOffPort = 8000;
	OnOffHelper onOff("ns3::UdpSocketFactory", Address(InetSocketAddress(ethInterfaces.GetAddress(0), onOffPort)));
	onOff.SetAttribute("DataRate", DataRateValue(DataRate("5Mbps"))); // Configure data rate
	onOff.SetAttribute("PacketSize", UintegerValue(1024));           // Packet size in bytes
	onOff.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1]"));
	onOff.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));

	ApplicationContainer onOffApps;

	// Install the OnOff application on Wi-Fi STA nodes to communicate with the gNodeB
	for (uint32_t i = 0; i < wifiStaNodes.GetN(); ++i) 
	{
    		onOffApps.Add(onOff.Install(wifiStaNodes.Get(i)));
	}
	onOffApps.Start(Seconds(3.0));
	onOffApps.Stop(Seconds(simulationTime));

	// Adding a corresponding UDP server at the gNodeB to receive traffic
	UdpServerHelper onOffServer(onOffPort);
	ApplicationContainer onOffServerApps = onOffServer.Install(ueNodes.Get(0));
	onOffServerApps.Start(Seconds(2.5));
	onOffServerApps.Stop(Seconds(simulationTime));
	

  	// Applications
  	uint16_t port = 9;
  	UdpServerHelper server(port);
  	ApplicationContainer serverApp = server.Install(eth1Device.Get(0));
  	serverApp.Start(Seconds(1.0));
  	serverApp.Stop(Seconds(simulationTime));

  	// WiFi STA to eth1Device
  	UdpClientHelper client(ethInterfaces.GetAddress(2), port); 
  	client.SetAttribute("MaxPackets", UintegerValue(1000000));
  	client.SetAttribute("PacketSize", UintegerValue(1024));
  	client.SetAttribute("Interval", TimeValue(MilliSeconds(10)));

  	ApplicationContainer clientApps;
  	for (uint32_t i = 0; i < nSta; i++) 
	{
    		ApplicationContainer clientApp = client.Install(wifiStaNodes.Get(i));
    		clientApp.Start(Seconds(1.0 + i * timeSlice));
    		clientApp.Stop(Seconds(1.0 + (i + 1) * timeSlice));
    		clientApps.Add(clientApp);
  	}

  	//Server on STA node with IP 192.168.1.3
  	uint16_t reversePort = 10;
  	UdpServerHelper reverseServer(reversePort);
  	ApplicationContainer reverseServerApp = reverseServer.Install(wifiStaNodes.Get(1)); // STA with IP 192.168.1.3
  	reverseServerApp.Start(Seconds(2.0));
  	reverseServerApp.Stop(Seconds(simulationTime));

  	// Client on eth1Device to send traffic to 192.168.1.3
  	UdpClientHelper reverseClient(staInterfaces.GetAddress(1), reversePort); // Target 192.168.1.3
  	reverseClient.SetAttribute("MaxPackets", UintegerValue(1000000));
  	reverseClient.SetAttribute("PacketSize", UintegerValue(1024));
  	reverseClient.SetAttribute("Interval", TimeValue(MilliSeconds(10)));

  	ApplicationContainer reverseClientApp = reverseClient.Install(eth1Device.Get(0));
  	reverseClientApp.Start(Seconds(3.0));
  	reverseClientApp.Stop(Seconds(simulationTime));

  	// Server on STA node with IP 192.168.1.2
  	uint16_t secondReversePort = 11;  // New port for traffic to 192.168.1.2
  	UdpServerHelper secondReverseServer(secondReversePort);
  	ApplicationContainer secondReverseServerApp = secondReverseServer.Install(wifiStaNodes.Get(0)); // STA with IP 192.168.1.2
  	secondReverseServerApp.Start(Seconds(2.0));
  	secondReverseServerApp.Stop(Seconds(simulationTime));

  	// eth1Device to send traffic to 192.168.1.2
  	UdpClientHelper secondReverseClient(staInterfaces.GetAddress(0), secondReversePort); // Target 192.168.1.2
  	secondReverseClient.SetAttribute("MaxPackets", UintegerValue(1000000));
  	secondReverseClient.SetAttribute("PacketSize", UintegerValue(1024));
  	secondReverseClient.SetAttribute("Interval", TimeValue(MilliSeconds(10)));

  	ApplicationContainer secondReverseClientApp = secondReverseClient.Install(eth1Device.Get(0));
  	secondReverseClientApp.Start(Seconds(3.0));
  	secondReverseClientApp.Stop(Seconds(simulationTime));

  	// Additional UDP Servers on ETH1 device
	uint16_t additionalPort = 12;  
	for (uint32_t i = 2; i < nSta; i++) 
	{
    		UdpServerHelper server(additionalPort);
    		ApplicationContainer serverApp = server.Install(eth1Device.Get(0));
    		serverApp.Start(Seconds(1.0));
    		serverApp.Stop(Seconds(simulationTime));

    		UdpClientHelper client(ethInterfaces.GetAddress(2), additionalPort);
    		client.SetAttribute("MaxPackets", UintegerValue(1000000));
    		client.SetAttribute("PacketSize", UintegerValue(1024));
    		client.SetAttribute("Interval", TimeValue(MilliSeconds(10)));

    		ApplicationContainer clientApp = client.Install(wifiStaNodes.Get(i));
    		clientApp.Start(Seconds(1.0 + i));
    		clientApp.Stop(Seconds(simulationTime));

    		additionalPort++;
	}

	// Additional UDP Clients for downlink traffic
	for (uint32_t i = 2; i < nSta; i++) 
	{
    		UdpServerHelper reverseServer(additionalPort);
    		ApplicationContainer reverseServerApp = reverseServer.Install(wifiStaNodes.Get(i));
    		reverseServerApp.Start(Seconds(2.0));
    		reverseServerApp.Stop(Seconds(simulationTime));

    		UdpClientHelper reverseClient(staInterfaces.GetAddress(i), additionalPort);
   	 	reverseClient.SetAttribute("MaxPackets", UintegerValue(1000000));
    		reverseClient.SetAttribute("PacketSize", UintegerValue(1024));
    		reverseClient.SetAttribute("Interval", TimeValue(MilliSeconds(10)));

    		ApplicationContainer reverseClientApp = reverseClient.Install(eth1Device.Get(0));
    		reverseClientApp.Start(Seconds(3.0));
    		reverseClientApp.Stop(Seconds(simulationTime));

    		additionalPort++;
	}
  
  	Ptr<Ipv4> apIpv4 = wifiApNode.Get(0)->GetObject<Ipv4>();
	std::cout << "AP IP Address: " << apIpv4->GetAddress(1, 0).GetLocal() << std::endl;

	Ptr<Ipv4> ethIpv4 = eth1Device.Get(0)->GetObject<Ipv4>();
	std::cout << "ETH1 IP Address: " << ethIpv4->GetAddress(1, 0).GetLocal() << std::endl;


	std::cout << "Client Target: " << ethInterfaces.GetAddress(2) << ", Port: " << port << std::endl;
	std::cout << "Reverse Client Target: " << staInterfaces.GetAddress(1) << ", Port: " << reversePort << std::endl;
	std::cout << "Second Reverse Client Target: " << staInterfaces.GetAddress(0) << ", Port: " << secondReversePort << std::endl;


  	Time start = Seconds(2.0);
  	Time stop = Seconds(simulationTime);
  	ConfigureQoSforUEs(clientApps, 1, start, stop);  
  	ConfigureQoSforUEs(clientApps, 2, start, stop);  
	ConfigureQoSTraffic(clientApps, 46, start, stop);  

  	FlowMonitorHelper flowmon;

	Ptr<FlowMonitor> monitor;

	monitor = flowmon.Install(wifiApNode);
	flowmon.Install(wifiStaNodes);
	flowmon.Install(eth1Device);

  	Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());

   	PrintRUSharing(ruSharing);

   	Simulator::Schedule(Seconds(1.0), &AllocateRusBasedOnFlows, wifiApNode.Get(0), monitor, classifier, totalRus);

  	Simulator::Stop(Seconds(simulationTime));
  	Simulator::Run();

  	std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();

  	for (auto &stat : stats) 
	{
	  	Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(stat.first);

    	if (t.sourceAddress == Ipv4Address::GetZero() || t.destinationAddress == Ipv4Address::GetZero()) 
	{
        	std::cerr << "Error: Invalid flow classification for Flow ID: " << stat.first << std::endl;
        	continue;
    	}
   
    	std::cout << "Flow ID: " << stat.first << " (" << t.sourceAddress << " -> " << t.destinationAddress << ")\n";
    	std::cout << "  Tx Bytes:   " << stat.second.txBytes << "\n";
    	std::cout << "  Rx Bytes:   " << stat.second.rxBytes << "\n";
    	std::cout << "  Throughput: " << stat.second.rxBytes * 8.0 / (simulationTime * 1000000.0) << " Mbps\n";
    	std::cout << "  Lost Packets: " << stat.second.lostPackets << "\n";
    	std::cout << "  Delay Sum: " << stat.second.delaySum.GetSeconds() << " s\n";
    	std::cout << "  Jitter Sum: " << stat.second.jitterSum.GetSeconds() << " s\n";
  
    
        if (ruAllocations.find(stat.first) != ruAllocations.end())
        {
            std::cout << "  Allocated RUs: " << ruAllocations[stat.first] << std::endl;
        }
	else 
	{
        	std::cout << "  Warning: No RU allocated for this flow." << std::endl;
    	}

    	for (const auto &entry : sharedRuAllocations)
    	{
        	if (std::find(entry.second.begin(), entry.second.end(), stat.first) != entry.second.end())
        	{
            		std::cout << "  Shared RU: " << entry.first << std::endl;
        	}
    	}
  
  	}	


  	monitor->SerializeToXmlFile("wifi-5g-integration.flowmon", true, true);

  	Simulator::Destroy();
  	return 0;
}
  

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
#include "ns3/olsr-helper.h"
#include "ns3/ipv4-static-routing-helper.h"
#include <iomanip>
#include <iostream>
#include "time-aware-shaper.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("WifiToEthernet");

void RetrieveFlowMonitorStats(FlowMonitorHelper &flowHelper, Ptr<FlowMonitor> &flowMonitor)
{
        // FlowMonitor statistics collects the data after simulation
        NS_LOG_INFO("Retrieving FlowMonitor statistics...");

        flowMonitor->CheckForLostPackets();

        Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowHelper.GetClassifier());
        if (!classifier)
        {
                NS_LOG_ERROR("FlowClassifier is nullptr. Exiting.");
                Simulator::Destroy();
                return;
        }

        std::map<FlowId, FlowMonitor::FlowStats> stats = flowMonitor->GetFlowStats();
       
    	if (stats.empty()) 
	{
        	std::cout << "No flow monitor statistics available. Ensure packets are generated and reach destinations.\n";
        	return;
    	}

	std::map<std::string, uint32_t> flowCounts;

	// Displaying formatted output
    	std::cout << "\nSimulation Results:\n";
    	std::cout << std::setw(10) << "   Flow ID  "
              	  << std::setw(20) << "       Source Address    "
                  << std::setw(20) << "       Destination Address"
                  << std::setw(15) << "       Tx Packets"
                  << std::setw(15) << "       Rx Packets"
                  << std::setw(20) << "       Throughput (Mbps)        "
		  << std::setw(20) << "   End-to-End Delay (s)"
		  << std::setw(15) << "   Avg Jitter (ms)   "
		  << std::setw(15) << "    trafficClass"
          	  << std::setw(10) << "    messageType\n"
		  << std::setw(15) << "    flowType\n";
    	std::cout << std::string(170, '-') << "\n";
	
        for (auto const &stat : stats)
	{
		Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(stat.first);
		double throughput = 0.0; 
		double endToEndDelay = 0.0;
		double avgJitter = 0.0;
		std::string trafficClass = "Unknown";
		std::string messageType = "Unknown";
		std::string flowType = "Unknown";

		// traffic classes defined based on throughput
    		std::map<std::string, std::pair<double, double>> throughputClasses = {
        		{"Emergency (VO)", {0.7, 1.0}},
        		{"Voice (VO)", {0.5, 0.7}},
        		{"Video (VI)", {0.3, 0.5}},
        		{"Best Effort (BE)", {0.1, 0.3}},
        		{"Background (BK)", {0.0, 0.1}}
		};

		if(stat.second.timeLastRxPacket.GetSeconds() > stat.second.timeFirstTxPacket.GetSeconds()) // Throughput
		{       
			throughput = stat.second.rxBytes * 8.0 / (stat.second.timeLastRxPacket.GetSeconds() - stat.second.timeFirstTxPacket.GetSeconds()) / 1024 / 1024;
		}

		if (stat.second.rxPackets > 0) // Latency 
		{
        		endToEndDelay = (stat.second.delaySum.GetSeconds()) / stat.second.rxPackets;
    		}

		if (stat.second.rxPackets > 1) // Jitter 
        	{
            		avgJitter = (stat.second.jitterSum.GetSeconds() / stat.second.rxPackets) * 1000.0; // ms
        	}

	        std::ostringstream oss;
        	oss << t.sourceAddress; 
        	std::string sourceAddress = oss.str();
        	flowCounts[sourceAddress]++;

		for (const auto &entry : throughputClasses)
        	{
            		if (throughput >= entry.second.first && throughput <= entry.second.second)
            		{
                		trafficClass = entry.first;
                		break;
            		}
        	}

		if (throughput > 0.7)
        	{
                	messageType = "CBR";
        	}
        	else if (throughput > 0.3)
        	{
                	messageType = "VBR";
        	}
		else if (throughput > 0.0)  
		{
    			messageType = "Low Throughput";
		}
		else
		{
    			messageType = "No Data"; 
		}


	    	if (throughput <= 0.1)
    		{
        		flowType = "Small Flow";
    		}
    		else if (throughput > 0.1 && throughput <= 0.5)
    		{
        		flowType = "Medium Flow";
    		}
    		else
    		{
        		flowType = "Large Flow";
    		}

    		if (throughput > 0.7)
    		{
        		trafficClass = "Emergency (VO)";
    		}
    		else if (throughput > 0.5)
    		{
        		trafficClass = "Voice (VO)";
    		}
    		else if (throughput > 0.3)
    		{
        		trafficClass = "Video (VI)";
    		}
    		else if (throughput > 0.1)
    		{
        		trafficClass = "Best Effort (BE)";
   	 	}
    		else
    		{
        		trafficClass = "Background (BK)";
    		}

		std::cout << std::setw(10) << stat.first
                  	  << std::setw(20) << t.sourceAddress
                  	  << std::setw(20) << t.destinationAddress
                  	  << std::setw(15) << stat.second.txPackets
                  	  << std::setw(15) << stat.second.rxPackets
                  	  << std::setw(20) << std::fixed << std::setprecision(2) << throughput    
        		  << std::setw(20) << std::fixed << std::setprecision(4) << endToEndDelay
			  << std::setw(15) << std::fixed << std::setprecision(2) << avgJitter
			  << std::setw(15) << trafficClass
			  << std::setw(10) << messageType
			  << std::setw(15) << flowType << "\n";
	}

    	std::cout << "\nFlows Per Source Device:\n";
    	for (const auto &entry : flowCounts)
    	{
        	std::cout << "Source: " << entry.first << " -> Flows: " << entry.second << "\n";
    	}
	
	flowMonitor->SerializeToXmlFile("flowmon-output.xml", true, true);
}

void GenerateTwoWayFlowsPerSTAWithRange(
    	std::vector<uint32_t> &flowsPerSTA,
    	uint32_t xSources,
    	uint32_t yDestinations,
    	NodeContainer &sourceNodes,
    	Ipv4InterfaceContainer &destInterfaces,
    	uint16_t basePort,
    	double startTime,
    	double stopTime,
    	const std::vector<TrafficClass> &trafficClasses,
   	uint32_t minSTAFlows = 10,              // Min flows per STA (for random generation)
    	uint32_t maxSTAFlows = 50               // Max flows per STA (for random generation)
    )
	{
    		NS_LOG_INFO("Generating two-way flows...");

    		if (xSources > sourceNodes.GetN() || yDestinations > destInterfaces.GetN()) {
        	NS_LOG_ERROR("Mismatch between configured xSources/yDestinations and actual nodes/interfaces.");
		NS_LOG_ERROR("xSources: " << xSources << ", sourceNodes: " << sourceNodes.GetN());
        	NS_LOG_ERROR("yDestinations: " << yDestinations << ", destInterfaces: " << destInterfaces.GetN());
        	return;
    
    	}

    	// Generate random flows if flowsPerSTA is empty
    	if (flowsPerSTA.empty()) 
	{
        	Ptr<UniformRandomVariable> random = CreateObject<UniformRandomVariable>();
        	random->SetAttribute("Min", DoubleValue(minSTAFlows));
        	random->SetAttribute("Max", DoubleValue(maxSTAFlows));

        	for (uint32_t i = 0; i < xSources; ++i) 
		{
            		flowsPerSTA.push_back(random->GetInteger());
        	}
    	}

    	std::set<std::tuple<Ipv4Address, Ipv4Address, uint16_t>> existingFlows;

    	for (uint32_t srcIndex = 0; srcIndex < xSources; ++srcIndex) 
	{
        	Ptr<Node> srcNode = sourceNodes.Get(srcIndex);
        	uint32_t numFlows = flowsPerSTA[srcIndex];

        	NS_LOG_INFO("Source STA " << srcNode->GetId() << " will generate " << numFlows << " flows.");
        	
		for (uint32_t flowIndex = 0; flowIndex < numFlows; ++flowIndex) 
		{
            		uint32_t destIndex = flowIndex % yDestinations;
            		Ipv4Address destAddr = destInterfaces.GetAddress(destIndex);
            		uint16_t port = basePort + srcIndex * 1000 + flowIndex;

            		// Upstream Traffic (STA → Destination)
            		NS_LOG_INFO("Upstream Flow " << flowIndex << ": Source " << srcNode->GetId() << " → Destination " << destAddr << " on Port " << port);

            		const TrafficClass &upstreamClass = trafficClasses[flowIndex % trafficClasses.size()];
            		OnOffHelper upstream("ns3::UdpSocketFactory", InetSocketAddress(destAddr, port));
            		upstream.SetAttribute("DataRate", StringValue(upstreamClass.dataRate));
            		upstream.SetAttribute("PacketSize", UintegerValue(upstreamClass.packetSize));
            		ApplicationContainer upstreamApp = upstream.Install(srcNode);
            		upstreamApp.Start(Seconds(startTime));
            		upstreamApp.Stop(Seconds(stopTime));

            		// Downstream Traffic (Destination → STA)
            		NS_LOG_INFO("Downstream Flow " << flowIndex << ": Destination " << destAddr << " → Source " << srcNode->GetId() << " on Port " << port);

            		const TrafficClass &downstreamClass = trafficClasses[flowIndex % trafficClasses.size()];
            		OnOffHelper downstream("ns3::UdpSocketFactory", InetSocketAddress(srcNode->GetObject<Ipv4>()->GetAddress(1, 0).GetLocal(), port));
            		downstream.SetAttribute("DataRate", StringValue(downstreamClass.dataRate));
            		downstream.SetAttribute("PacketSize", UintegerValue(downstreamClass.packetSize));
            		ApplicationContainer downstreamApp = downstream.Install(destInterfaces.Get(destIndex).first->GetNetDevice(0)->GetNode());
            		downstreamApp.Start(Seconds(startTime + 0.1));
            		downstreamApp.Stop(Seconds(stopTime));
        	}
    	}
}

void ValidateFlowsPerSTA(const std::vector<uint32_t> &flowsPerSTA, uint32_t minSTAFlows, uint32_t maxSTAFlows) 
{
    	for (size_t i = 0; i < flowsPerSTA.size(); ++i) 
	{
        	if (flowsPerSTA[i] < minSTAFlows || flowsPerSTA[i] > maxSTAFlows) 
		{
            		NS_LOG_ERROR("Invalid flow count for STA " << i << ": " << flowsPerSTA[i] << " (allowed range: [" << minSTAFlows << ", " << maxSTAFlows << "])");
            		
			Simulator::Destroy();
            		exit(1); 
        	}
    	}
	
    	NS_LOG_INFO("All flow counts are within the valid range.");
}

/*void GenerateTwoWayFlowsForETHWithRange(
    	std::vector<uint32_t> &flowsPerETH,  
    	uint32_t numETHDevices,                   
    	uint32_t numSTAs,                         
	Ipv4InterfaceContainer &ethInterfaces,    
    	NodeContainer &staNodes,                  
    	uint16_t basePort,                        
    	double startTime,                        
    	double stopTime,                          
    	const std::vector<TrafficClass> &trafficClasses, 
    	uint32_t minETHFlows,                        
    	uint32_t maxETHFlows)                        
{
    	NS_LOG_INFO("Generating two-way flows for ETH devices with range validation...");

    	if (numETHDevices > ethInterfaces.GetN() || numSTAs > staNodes.GetN()) 
	{
		NS_LOG_ERROR("Mismatch between configured ETH devices/STAs and available nodes/interfaces.");
		return;
    	}

    	for (uint32_t ethIndex = 0; ethIndex < numETHDevices; ++ethIndex) 
    	{
        	Ptr<Node> ethNode = ethInterfaces.Get(ethIndex).first->GetNetDevice(0)->GetNode();
        	uint32_t numFlows = flowsPerETH[ethIndex];

        	// Validate flow count against range
        	if (numFlows < minETHFlows || numFlows > maxETHFlows) 
		{
            		NS_LOG_ERROR("ETH Device " << ethNode->GetId() << " has an invalid number of flows: " << numFlows << " (Valid range: [" << minETHFlows << ", " << maxETHFlows << "]).");
            		continue;
        	}

        	NS_LOG_INFO("ETH Device " << ethNode->GetId() << " will generate " << numFlows << " flows.");

        	for (uint32_t flowIndex = 0; flowIndex < numFlows; ++flowIndex) 
		{
            		uint32_t staIndex = flowIndex % numSTAs;
            		Ptr<Node> staNode = staNodes.Get(staIndex);
            		Ipv4Address staAddr = staNode->GetObject<Ipv4>()->GetAddress(1, 0).GetLocal();
            		uint16_t port = basePort + ethIndex * 1000 + flowIndex;

            		// Upstream Traffic (ETH → STA)
            		NS_LOG_INFO("Upstream Flow " << flowIndex << ": Source ETH" << ethNode->GetId() << " → Destination STA" << staNode->GetId() << " on Port " << port);
            		const TrafficClass &upstreamClass = trafficClasses[flowIndex % trafficClasses.size()];
            		OnOffHelper upstream("ns3::UdpSocketFactory", InetSocketAddress(staAddr, port));
			upstream.SetAttribute("DataRate", StringValue(upstreamClass.dataRate));
			upstream.SetAttribute("PacketSize", UintegerValue(upstreamClass.packetSize));
			ApplicationContainer upstreamApp = upstream.Install(ethNode);
            		upstreamApp.Start(Seconds(startTime));
            		upstreamApp.Stop(Seconds(stopTime));

            		// Downstream Traffic (STA → ETH)
            		NS_LOG_INFO("Downstream Flow " << flowIndex << ": Source STA" << staNode->GetId()  << " → Destination ETH" << ethNode->GetId() << " on Port " << port);
            		const TrafficClass &downstreamClass = trafficClasses[flowIndex % trafficClasses.size()];
            		OnOffHelper downstream("ns3::UdpSocketFactory", InetSocketAddress(ethInterfaces.GetAddress(ethIndex), port));
            		downstream.SetAttribute("DataRate", StringValue(downstreamClass.dataRate));
            		downstream.SetAttribute("PacketSize", UintegerValue(downstreamClass.packetSize));
            		ApplicationContainer downstreamApp = downstream.Install(staNode);
            		downstreamApp.Start(Seconds(startTime + 0.1));
            		downstreamApp.Stop(Seconds(stopTime));
        	}
    	}
}


void ValidateAndGenerateFlowsForETHs(
    	const std::vector<uint32_t> &flowsPerETH,
    	uint32_t numETHDevices,
    	Ipv4InterfaceContainer &ethInterfaces,
    	uint32_t minETHFlows,
    	uint32_t maxETHFlows) 
{
    	if (flowsPerETH.size() != numETHDevices) 
	{
        	NS_LOG_ERROR("Mismatch between provided flowsPerETH and number of ETH devices.");
        	return;
    	}

    	for (uint32_t i = 0; i < numETHDevices; ++i) 
	{
        	if (flowsPerETH[i] < minETHFlows || flowsPerETH[i] > maxETHFlows) 
		{
            		NS_LOG_ERROR("ETH Device " << i << " has an invalid number of flows: " << flowsPerETH[i] << " (Valid range: [" << minETHFlows << ", " << maxETHFlows << "]).");
            		continue;
		}

        	NS_LOG_INFO("ETH Device " << i << " has " << flowsPerETH[i] << " valid flows.");
    	}
}*/


void SetupNetwork (int argc, char *argv[], FlowMonitorHelper &flowHelper, Ptr<FlowMonitor> &flowMonitor)
{

        //LogComponentEnable("ApWifiMac", LOG_LEVEL_ALL);
        //LogComponentEnable("StaWifiMac", LOG_LEVEL_ALL);
        LogComponentEnable("QosTxop", LOG_LEVEL_ALL);  
        //LogComponentEnable("YansWifiPhy", LOG_LEVEL_INFO);
        //LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
        //LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);
        //LogComponentEnable("OnOffApplication", LOG_LEVEL_INFO);
	//LogComponentEnable("Ipv4L3Protocol", LOG_LEVEL_ALL);
        //LogComponentEnable("QueueDisc", LOG_LEVEL_ALL);
        //LogComponentEnable("CsmaNetDevice", LOG_LEVEL_ALL); 
        //LogComponentEnable("Ipv4StaticRouting", LOG_LEVEL_ALL);
       
        bool verbose = true;
        uint32_t nWifi = 2;
	double simulationTime = 20.0;
	uint32_t xSources = 2; 
    	uint32_t yDestinations = 2;
    	uint16_t basePort = 9000;	
	    
	NodeContainer sourceNodes;       
    	Ipv4InterfaceContainer destInterfaces; 
    
        CommandLine cmd;
        cmd.AddValue ("nWifi", "Number of wifi STA devices", nWifi);
        cmd.AddValue ("verbose", "Tell echo applications to log if true", verbose);
        cmd.Parse (argc, argv);

        if (verbose)
        {
                LogComponentEnable ("UdpEchoClientApplication", LOG_LEVEL_INFO);
                LogComponentEnable ("UdpEchoServerApplication", LOG_LEVEL_INFO);
        }

	// Creating nodes
        NodeContainer wifiStaNodes;
        wifiStaNodes.Create(nWifi); // STA 
        NodeContainer wifiApNode;
    	wifiApNode.Create(1); // AP 
    	NodeContainer switchNode;
    	switchNode.Create(1); // Switch 
    	NodeContainer eth1Node;
    	eth1Node.Create(1); 	// ETH1 device connected to switch
	NodeContainer eth2Node;
	eth2Node.Create(1); // ETH2

	sourceNodes = wifiStaNodes;

	// WiFi channel and PHY layer
    	YansWifiChannelHelper wifiChannel = YansWifiChannelHelper::Default();
    	YansWifiPhyHelper wifiPhy;
    	wifiPhy.SetChannel(wifiChannel.Create());

    	WifiHelper wifi;
    	wifi.SetStandard(WIFI_STANDARD_80211ax);
    	wifi.SetRemoteStationManager("ns3::MinstrelHtWifiManager");

    	WifiMacHelper wifiMac;
    	Ssid ssid = Ssid("ns-3-wifi-ethernet-bridge");

	// WiFi for STA nodes
    	wifiMac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid), "QosSupported", BooleanValue(true));
    	NetDeviceContainer staDevices = wifi.Install(wifiPhy, wifiMac, wifiStaNodes);

    	// WiFi for AP node
    	wifiMac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid), "QosSupported", BooleanValue(true));
    	NetDeviceContainer apWifiDevice = wifi.Install(wifiPhy, wifiMac, wifiApNode);

	// Mobility model for AP and STA nodes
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
    	mobility.Install(eth1Node); 

	// CSMA (Ethernet) channel for AP, switch, ETH1 and ETH2
    	CsmaHelper csma;
    	csma.SetChannelAttribute("DataRate", StringValue("1Gbps"));
    	csma.SetChannelAttribute("Delay", TimeValue(NanoSeconds(6560)));

    	// Connecting AP, switch, ETH1 and ETH2 device to the CSMA Network
    	NetDeviceContainer switchDevices;
    	switchDevices.Add(csma.Install(NodeContainer(wifiApNode.Get(0), switchNode.Get(0), eth1Node.Get(0), eth2Node.Get(0))));

	if (switchDevices.GetN() < 3)
    	{
        	NS_LOG_ERROR("SwitchDevices did not connect all three nodes. Check configuration.");
        	return;
    	}
	
	// Install Internet stack
    	InternetStackHelper stack;
    	stack.Install(wifiStaNodes);
	stack.Install(wifiApNode);
	stack.Install(switchNode);
	stack.Install(eth1Node);
	stack.Install(eth2Node);
	
	//stack.Install(sourceNodes);
	for (uint32_t i = 0; i < destInterfaces.GetN(); ++i) 
	{
    		Ptr<Node> destNode = destInterfaces.Get(i).first->GetNetDevice(destInterfaces.Get(i).second)->GetNode();
    		stack.Install(destNode);
	}

	// IP addresses
    	Ipv4AddressHelper address;

	// WiFi network (Subnet 1)
    	address.SetBase("192.168.1.0", "255.255.255.0");
	Ipv4InterfaceContainer staInterfaces = address.Assign(staDevices);
	Ipv4InterfaceContainer apWifiInterface = address.Assign(apWifiDevice);

	// Ethernet network (Subnet 2)
    	address.SetBase("192.168.2.0", "255.255.255.0");
	Ipv4InterfaceContainer apEthInterface = address.Assign(switchDevices.Get(0));
      	Ipv4InterfaceContainer eth1Interface = address.Assign(switchDevices.Get(2));
	
	Ipv4InterfaceContainer eth2Interface = address.Assign(switchDevices.Get(switchDevices.GetN() - 1));

	
	destInterfaces.Add(eth1Interface); // Adding ETH1 to destination interfaces
	destInterfaces.Add(eth2Interface); // Adding ETH2 to destination interfaces

	if (destInterfaces.GetN() == 0) 
	{
    		NS_LOG_ERROR("destInterfaces is empty. Ensure interfaces are added properly.");
    		return;
	}

	NS_LOG_INFO("Assigned IPs to destInterfaces:");
	for (uint32_t i = 0; i < destInterfaces.GetN(); ++i) 
	{
    		NS_LOG_INFO("Destination Interface " << i << ": " << destInterfaces.GetAddress(i));
	}

	
	if (eth1Interface.GetN() == 0)
	{
    		NS_LOG_ERROR("No IPs assigned to eth1Interface.");
    		return;
	}

	for (uint32_t i = 0; i < eth1Interface.GetN(); ++i)
	{
    		Ipv4Address addr = eth1Interface.GetAddress(i);
    		if (addr == Ipv4Address::GetZero())
    		{
        		NS_LOG_ERROR("Invalid IP address for eth1Interface at index " << i);
    		}
    		else
    		{
        		NS_LOG_INFO("Assigned IP: " << addr);
    		}
	}


	if (eth2Interface.GetN() == 0)
	{
    		NS_LOG_ERROR("No IPs assigned to eth2Interface.");
    		return;
	}

	for (uint32_t i = 0; i < eth2Interface.GetN(); ++i)
	{
    		Ipv4Address addr = eth2Interface.GetAddress(i);
    		if (addr == Ipv4Address::GetZero())
    		{
        		NS_LOG_ERROR("Invalid IP address for eth2Interface at index " << i);
    		}
    		else
    		{
        		NS_LOG_INFO("Assigned IP to ETH2: " << addr);
    		}
	}

	if (destInterfaces.GetN() == 0)
	{
    		NS_LOG_ERROR("destInterfaces is empty. Cannot proceed.");
    		return;
	}

	NS_LOG_INFO("Assigned IPs to destInterfaces:");
    	for (uint32_t i = 0; i < destInterfaces.GetN(); ++i)
    	{
        	NS_LOG_INFO("Node " << i << " IP: " << destInterfaces.GetAddress(i));
    	}

    	// Ensuring Internet stack is installed only once per node
    	Ptr<Node> destNode = eth1Interface.Get(0).first->GetNetDevice(eth1Interface.Get(0).second)->GetNode();
    	if (destNode->GetObject<Ipv4>())
    	{
        	NS_LOG_INFO("Internet stack already installed on node " << destNode->GetId());
    	}
    	else
    	{
        	stack.Install(destNode);
        	NS_LOG_INFO("Installed Internet stack on node " << destNode->GetId());
    	}

    	Ipv4StaticRoutingHelper staticRoutingHelper;
    	Ptr<Ipv4StaticRouting> eth1Routing = staticRoutingHelper.GetStaticRouting(destNode->GetObject<Ipv4>());
    	if (eth1Routing)
    	{
        	eth1Routing->SetDefaultRoute(Ipv4Address("192.168.1.1"), 1);
        	NS_LOG_INFO("Set default route for ETH1 node.");
    	}

	NS_LOG_UNCOND("Assigned IP Addresses:");
	NS_LOG_UNCOND("AP Interface Count: " << apWifiInterface.GetN());
	NS_LOG_UNCOND("STA Interface Count: " << staInterfaces.GetN());
	NS_LOG_UNCOND("AP Ethernet Interface Count: " << apEthInterface.GetN());
	NS_LOG_UNCOND("ETH1 Interface Count: " << eth1Interface.GetN());
	 
	
	if (eth1Interface.GetN() == 0 || apEthInterface.GetN() == 0)
    	{
        	NS_LOG_ERROR("eth1Interface or apEthInterface has no IP addresses assigned. Check the device setup.");
        	return;
   	}

	NS_LOG_INFO("AP IP: " << apWifiInterface.GetAddress(0));

        for (uint32_t i = 0; i < wifiStaNodes.GetN(); i++)
        {
                NS_LOG_INFO("STA " << i << " IP: " << staInterfaces.GetAddress(i));
        }

        NS_LOG_INFO("ETH1 IP: " << eth1Interface.GetAddress(0));

	if (eth1Interface.GetN() > 0 && apEthInterface.GetN() > 0)
	{
    		Ptr<Ipv4> ipv4Ap = wifiApNode.Get(0)->GetObject<Ipv4>();
    		if (ipv4Ap)
		{
			ipv4Ap->SetAttribute("IpForward", BooleanValue(true));
			NS_LOG_INFO("IP forwarding enabled on AP node");
		}
		else
		{
			NS_LOG_ERROR("Failed to retrieve Ipv4 instance for AP node.");
        		return;
    		}

    		Ipv4StaticRoutingHelper staticRoutingHelper;
    		for (uint32_t i = 0; i < wifiStaNodes.GetN(); i++)
    		{
			Ptr<Ipv4StaticRouting> staRouting = staticRoutingHelper.GetStaticRouting(wifiStaNodes.Get(i)->GetObject<Ipv4>());

			if (staRouting && apWifiInterface.GetN() > 0)
        		{
				staRouting->SetDefaultRoute(apWifiInterface.GetAddress(0), 1); // Default route via AP
    				NS_LOG_INFO("Set default route for STA " << i << " to AP");
			}
			else
        		{
            			NS_LOG_ERROR("STA " << i << " does not have a valid Ipv4StaticRouting instance or AP interface is missing.");
        		}
    		}

    		Ptr<Ipv4StaticRouting> eth1Routing = staticRoutingHelper.GetStaticRouting(eth1Node.Get(0)->GetObject<Ipv4>());
    	
		if (eth1Routing && eth1Interface.GetN() > 0)
    		{
        		eth1Routing->SetDefaultRoute(apEthInterface.GetAddress(0), 1);
    			NS_LOG_INFO("Set default route for ETH1 to AP Ethernet interface");
		}
    		else
    		{
        		NS_LOG_ERROR("No default route for ETH1 as eth1Interface has no IP.");
    		
		}
	}

	else
	{
    		NS_LOG_ERROR("AP WiFi or ETH1 interface is missing. Cannot set up routing.");
	}

	if (eth1Interface.GetN() < 1) 
	{
    		NS_LOG_ERROR("eth1Interface was expected to have at least 1 address but has " << eth1Interface.GetN());
    		return;
	}
	

	NS_LOG_INFO("AP IP: " << apWifiInterface.GetAddress(0));
	
	for (uint32_t i = 0; i < wifiStaNodes.GetN(); i++)
	{
    		NS_LOG_INFO("STA " << i << " IP: " << staInterfaces.GetAddress(i));
	}
	
	NS_LOG_INFO("ETH1 IP: " << eth1Interface.GetAddress(0));
	
	uint32_t interfaceIndex = eth2Interface.GetN() - 1;

	NS_LOG_INFO("ETH2 IP: " << eth2Interface.GetAddress(interfaceIndex));

	for (uint32_t i = 0; i < sourceNodes.GetN(); ++i) 
	{
    		Ptr<Node> srcNode = sourceNodes.Get(i);
    		NS_LOG_INFO("Source Node " << srcNode->GetId());
	}
	for (uint32_t i = 0; i < destInterfaces.GetN(); ++i) 
	{
    		Ipv4Address destAddr = destInterfaces.GetAddress(i);
    		NS_LOG_INFO("Destination Address " << destAddr);
	}

	// Traffic Control on switch - configure PCP and ToS
    	TrafficControlHelper tch;
    	tch.SetRootQueueDisc("ns3::TimeAwareShaper", "TrafficClass", UintegerValue(7));
    	QueueDiscContainer queueDiscs = tch.Install(switchDevices.Get(1));

	Ptr<TrafficControlLayer> tcLayer = switchDevices.Get(1)->GetNode()->GetObject<TrafficControlLayer>();

	if (!tcLayer)
	{
    		NS_LOG_ERROR("TrafficControlLayer not found. Check that the Internet stack is properly installed.");
    		return;
	}

	Ptr<QueueDisc> rootQueueDisc = tcLayer->GetRootQueueDiscOnDevice(switchDevices.Get(1));
	if (!rootQueueDisc)
	{
    		NS_LOG_ERROR("Root queue disc is not installed on the switch device.");
    		return;
	}

	if (queueDiscs.GetN() == 0 || !queueDiscs.Get(0))
	{
    		NS_LOG_ERROR("Failed to install TimeAwareShaper QueueDisc.");
    		return;
	}

	// Installed QueueDisc
	Ptr<QueueDisc> queueDisc = queueDiscs.Get(0);
	if (!queueDisc)
	{
    		NS_LOG_ERROR("Failed to install Time-Aware Shaper on switch device. QueueDisc is nullptr.");
    		return;
	}

	// QueueDisc to TimeAwareShaper
	Ptr<TimeAwareShaper> shaper = DynamicCast<TimeAwareShaper>(queueDisc);
	if (!shaper || shaper->GetTrafficClass() == 0)
	{
    		NS_LOG_ERROR("Failed to cast QueueDisc to TimeAwareShaper on switch device.");
    		return;
	}

	// Gate Control List (GCL)
	std::vector<bool> gcl = {true, true, false, false}; 
	Time cycleTime = MilliSeconds(100);               

	// GCL for the shaper
	shaper->SetGateControlList(gcl, cycleTime);

	// Configuring Traffic Class Priorities (PCP to priority mappings)
	shaper->SetTrafficClassPriority(7, 0); // Emergency (Highest priority)
	shaper->SetTrafficClassPriority(6, 1); // Voice
	shaper->SetTrafficClassPriority(5, 2); // Video
	shaper->SetTrafficClassPriority(3, 3); // Best Effort
	shaper->SetTrafficClassPriority(1, 4); // Background (Lowest priority)

	if (!shaper->ValidateConfig())
	{
    		NS_LOG_ERROR("Time-Aware Shaper configuration validation failed. Check GCL or priorities.");
    		return;
	}

	NS_LOG_INFO("Time-Aware Shaper successfully configured with GCL on the switch device.");


	// Declaration of apWifiMac to access the EDCA mechanism
        Ptr<ApWifiMac> apWifiMac = nullptr;

        // Accessing the first device on wifiApNode
        for (uint32_t i = 0; i < wifiApNode.Get(0)->GetNDevices(); ++i)
        {
	
                Ptr<NetDevice> netDevice = wifiApNode.Get(0)->GetDevice(i);

                if (!netDevice)
                {
                        NS_LOG_ERROR("netDevice is nullptr at index " << i << ". Exiting.");
                        continue;
                }

                std::string deviceType = netDevice->GetInstanceTypeId().GetName();
                NS_LOG_INFO("Device at index " << i << " is of type: " << deviceType);

                Ptr<WifiNetDevice> wifiNetDevice = DynamicCast<WifiNetDevice>(netDevice);
                if (!wifiNetDevice)
                {
                        NS_LOG_ERROR("Failed to cast device at index " << i << " to WifiNetDevice. Skipping.");
                        continue;
                }

                apWifiMac = DynamicCast<ApWifiMac>(wifiNetDevice->GetMac());
                if (!apWifiMac)
                {
                        NS_LOG_ERROR("Failed to cast to ApWifiMac at index " << i << ". Skipping.");
                        continue;
                }

                NS_LOG_INFO("Successfully casted to ApWifiMac at device index " << i << "!");
                break;

        }

        if (apWifiMac)
        {
                
		// Access QosTxop objects and configure EDCA parameters for Emergency (AC_Emergency)
		Ptr<QosTxop> emergencyQosTxop = apWifiMac->GetQosTxop (AC_VO); // Map Emergency to Voice for priority
		if (emergencyQosTxop)
		{
    			emergencyQosTxop->SetMinCw(1);               // Minimum Contention Window
    			emergencyQosTxop->SetMaxCw(3);               // Maximum Contention Window
    			emergencyQosTxop->SetAifsn(1);               // Arbitration Interframe Space Number
    			emergencyQosTxop->SetTxopLimit(MicroSeconds(2048)); // TXOP duration limit
		}
		
		// Access QosTxop objects and configure EDCA parameters for Voice (AC_VO)
                Ptr<QosTxop> voQosTxop = apWifiMac->GetQosTxop (AC_VO);
                if (voQosTxop)
                {
			voQosTxop->SetMinCw (3);               // Minimum Contention Window
                        voQosTxop->SetMaxCw (7);               // Maximum Contention Window
                        voQosTxop->SetAifsn (1);               // Arbitration Interframe Space Number
                        voQosTxop->SetTxopLimit (MicroSeconds (1536)); // TXOP duration limit
                }

		// Access QosTxop objects and configure EDCA parameters for Video (AC_VI)
                Ptr<QosTxop> viQosTxop = apWifiMac->GetQosTxop (AC_VI);
                if (viQosTxop)
                {
			viQosTxop->SetMinCw (7);
                        viQosTxop->SetMaxCw (15);
                        viQosTxop->SetAifsn (2);
                        viQosTxop->SetTxopLimit (MicroSeconds (3008));
                }

                // Access QosTxop objects and configure EDCA parameters for Best Effort (AC_BE)
                Ptr<QosTxop> beQosTxop = apWifiMac->GetQosTxop (AC_BE);
                if (beQosTxop)
                {
			beQosTxop->SetMinCw (15);
                        beQosTxop->SetMaxCw (1023);
                        beQosTxop->SetAifsn (3);
                }

                // Access QosTxop objects and configure EDCA parameters for Background (AC_BK)
                Ptr<QosTxop> bkQosTxop = apWifiMac->GetQosTxop (AC_BK);
                if (bkQosTxop)
                {
			bkQosTxop->SetMinCw (15);
                        bkQosTxop->SetMaxCw (1023);
                        bkQosTxop->SetAifsn (3);
                }
	}

        else
        {
                NS_LOG_ERROR("apWifiMac is not initialized, EDCA configuration skipped.");
        }

        // TrafficControlLayer is installed on the node
        TrafficControlHelper tchAp;
        tchAp.SetRootQueueDisc("ns3::FqCoDelQueueDisc");

	for (uint32_t i = 0; i < apWifiDevice.GetN(); ++i)
        {
                Ptr<NetDevice> device = apWifiDevice.Get(i);
                if (!device)
                {
                        NS_LOG_ERROR("Device is nullptr. Skipping.");
                        continue;
                }

                Ptr<TrafficControlLayer> tc = device->GetNode()->GetObject<TrafficControlLayer>();
                if (!tc)
                {
                        NS_LOG_ERROR("TrafficControlLayer not found. Skipping.");
                        continue;
                }

		// Checking if a root queue disc is already installed
    		Ptr<QueueDisc> existingQueueDisc = tc->GetRootQueueDiscOnDevice(device);
    		if (existingQueueDisc)
    		{
        		NS_LOG_ERROR("Root queue disc already installed on device " << i << ". Removing it before installing a new one.");
        		tc->DeleteRootQueueDiscOnDevice(device);
    		}

		// Installing the PrioQueueDisc on the device if none exists
                QueueDiscContainer qdiscs = tchAp.Install(device);
                Ptr<QueueDisc> queueDisc = qdiscs.Get(0);
                if (!queueDisc)
                {
                        NS_LOG_ERROR("QueueDisc is nullptr after installation for device. Exiting.");
                        continue;
                }

		NS_LOG_INFO("FqCoDelQueueDisc installed successfully for device " << i);   	
	}

        ApplicationContainer apps;
	
	std::vector<TrafficClass> trafficClasses = {
    	TrafficClass(std::string("Emergency"), 0xE0, 7, 200000, 64, std::string("200kbps"), 48, 64, "CBR", 0.005), // Emergency traffic, 5ms interarrival
    	TrafficClass(std::string("Voice"), 0xC0, 6, 100000, 128, std::string("100kbps"), 46, 128, "CBR", 0.02),   // Voice traffic
    	TrafficClass(std::string("Video"), 0xA0, 5, 500000, 512, std::string("500kbps"), 34, 512, "VBR", 0.033),   // Video traffic
    	TrafficClass(std::string("Best Effort"), 0x00, 3, 1000000, 1024, std::string("1Mbps"), 0, 1024, "VBR", 0.1), // Best Effort traffic
    	TrafficClass(std::string("Background"), 0x20, 1, 50000, 256, std::string("50kbps"), 10, 256, "CBR", 0.5)   // Background traffic
	
	};



	std::set<std::pair<Ipv4Address, uint16_t>> activeFlows;
	std::set<std::tuple<Ipv4Address, Ipv4Address, uint16_t>> existingFlows;

	double startTime = 1.0; 
	double stopTime = 10.0; 
	
	// User-defined range of flows
	uint32_t minSTAFlows = 10, maxSTAFlows = 50;

    	// User-defined number of flows per STA
    	std::vector<uint32_t> flowsPerSTA = {20, 30};

	// Validate the flow counts
	ValidateFlowsPerSTA(flowsPerSTA, minSTAFlows, maxSTAFlows);
	GenerateTwoWayFlowsPerSTAWithRange(flowsPerSTA, xSources, yDestinations, wifiStaNodes, destInterfaces, basePort, startTime, stopTime, trafficClasses);


	// Define ranges for ETH flows
   	/*uint32_t minETHFlows = 20;
    	uint32_t maxETHFlows = 40;

	// Define flows per ETH device
	std::vector<uint32_t> flowsPerETH = {20, 30};

	// Generate two-way flows for ETH devices with range
	GenerateTwoWayFlowsForETHWithRange(flowsPerETH, 2, 2, destInterfaces, wifiStaNodes, 9000, 1.0, 10.0, trafficClasses, minETHFlows, maxETHFlows);*/


	for (uint32_t i = 0; i < wifiStaNodes.GetN(); ++i)
	{
    		Ptr<Ipv4StaticRouting> staRouting = staticRoutingHelper.GetStaticRouting(wifiStaNodes.Get(i)->GetObject<Ipv4>());
    		if (staRouting)
    		{
        		staRouting->SetDefaultRoute(apWifiInterface.GetAddress(0), 1); // Route via AP
        		NS_LOG_INFO("Set default route for STA " << i << " to AP.");
    		}
	}

	// PCAP tracing for debugging
    	wifiPhy.EnablePcap("wifi-sta", staDevices.Get(0));
	wifiPhy.EnablePcap("wifi-sta", staDevices.Get(1));  
    	wifiPhy.EnablePcap("wifi-ap", apWifiDevice.Get(0));
    	csma.EnablePcap("eth-ap", switchDevices.Get(0), true);
    	csma.EnablePcap("eth-switch", switchDevices.Get(1), true); 
    	csma.EnablePcap("eth-eth1", switchDevices.Get(2), true);
	csma.EnablePcap("traffic", switchDevices.Get(1));
	wifiPhy.EnablePcap("wifi", staDevices.Get(0));
	csma.EnablePcap("eth-eth2", switchDevices.Get(switchDevices.GetN() - 1), true);


	NS_LOG_UNCOND("Number of devices in eth1Interface: " << eth1Interface.GetN());
	NS_LOG_UNCOND("Number of STA nodes in staInterfaces: " << staInterfaces.GetN());

	
}

int main(int argc, char *argv[])
{
       	// Initialize simulation
        Time::SetResolution(Time::NS);
        LogComponentEnable("WifiToEthernet", LOG_LEVEL_INFO);
         	
	// Declare FlowMonitorHelper and FlowMonitor as arguments
    	FlowMonitorHelper flowHelper;

	Ptr<FlowMonitor> flowMonitor;

        // Setup the network
        SetupNetwork(argc, argv, flowHelper, flowMonitor);

	flowMonitor = flowHelper.InstallAll();
        
	// Ensure FlowMonitor is initialized
        if (!flowMonitor)
        {
                NS_LOG_ERROR("FlowMonitor is nullptr. Exiting.");
                Simulator::Destroy();
                return 1;
        }

        Ipv4GlobalRoutingHelper::PopulateRoutingTables();
			
	Simulator::Stop(Seconds(10.0));

        // Run the simulation
        Simulator::Run();

    	// Retrieve FlowMonitor statistics
    	RetrieveFlowMonitorStats(flowHelper, flowMonitor);

    	// Clean up and exit
    	Simulator::Destroy();
	return 0;

}




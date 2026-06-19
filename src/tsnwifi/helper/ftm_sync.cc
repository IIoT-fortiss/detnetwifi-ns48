/**
 * Copyright (C) 2021, 2022 fortiss GmbH
 * @author Sugandh Huthanahally Mohan – huthanahally@fortiss.org
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This file holds the definitions of all the functions required for time synchronization using FTM.
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/perfect-clock-model-impl.h"
#include "ns3/local-clock.h"
#include "ns3/ftm-header.h"
#include "ns3/pointer.h"
#include "ns3/ftm_sync.h"
#include "ns3/wifi-setup.h"
#include <fstream>
#include <iostream>

using namespace ns3;

std::vector<Mac48Address> sync_mac; // vector to track synchronized MACs
std::vector<Mac48Address> done_mac;
std::map<Mac48Address, Mac48Address> init_resp_map;

void sendtime(Ptr<Socket> socket, Ipv4Address &ipv4address, uint32_t port, Ptr<LocalClock> clock_0, Ptr<LocalClock> clock_1)
{
	TimestampTag timestamp;
        Ptr<Packet> packet = Create<Packet>(1024);
        timestamp.SetTimestamp (clock_1->GetLocalTime());
        packet->AddByteTag (timestamp);
	/* Send the time of switch to AP as a byte tag*/
        socket->SendTo (packet, 0, InetSocketAddress (ipv4address, port));
}

void printTimes(Ptr<LocalClock> clock_0, Ptr<LocalClock> clock_3, Ptr<LocalClock> clock_1)
{
        NS_LOG_UNCOND("*****Print AP and STA Time*********");
        NS_LOG_UNCOND(" AP " << clock_0->GetLocalTime().GetPicoSeconds() << " STA " << clock_3->GetLocalTime().GetPicoSeconds() << " diff " << clock_0->GetLocalTime() - clock_3->GetLocalTime() << " Switch " << clock_1->GetLocalTime().GetPicoSeconds());
        NS_LOG_UNCOND("*********************************");

}

void SessionOver (FtmSession session)
{
	NS_LOG_UNCOND("Measured RTT from FTM: " << session.GetMeanRTT ());
	int check = 0;
	Ptr<Node> node_init, node_resp;
	std::ofstream stat_file;

	//Find the initiating node corresponding to the session
	for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
	{
		node_init = NodeList::GetNode (i);
		uint32_t nDevices = node_init->GetNDevices ();
		for (uint32_t j = 0; j < nDevices; ++j)
		{
			Ptr<NetDevice> pThisDev = node_init->GetDevice (j);
			if(pThisDev->GetObject<WifiNetDevice> () != nullptr)
			{
				Ptr<WifiNetDevice>dev=DynamicCast<WifiNetDevice> (pThisDev);
				Ptr<WifiMac> mac = dev->GetMac ();

				if ( session.g_partner_addr == mac->GetAddress())
				{
					check = 1;
					break;
				}
			}
		}
		if(check==1)
			break;
	}

	check=0;

	//Find the responder node corresponding to the session
	for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
	{
		node_resp = NodeList::GetNode (i);
		uint32_t nDevices = node_resp->GetNDevices ();
		for (uint32_t j = 0; j < nDevices; ++j)
		{
			Ptr<NetDevice> pThisDev = node_resp->GetDevice (j);
			if(pThisDev->GetObject<WifiNetDevice> () != nullptr)
			{
				Ptr<WifiNetDevice>dev=DynamicCast<WifiNetDevice> (pThisDev);
				Ptr<WifiMac> mac = dev->GetMac ();

				if ( session.GetResponderAddr() == mac->GetAddress())
				{
					check = 1;
					break;
				}
			}
		}

		if(check==1)
			break;
	}

	// In ns-3.48, FTM_Enabled=true (set via Config::SetDefault) already enables
	// both initiator and responder roles on all WifiMac objects. No separate
	// FTM_Responder attribute is needed (it was removed along with RegularWifiMac).

	//log the rtt values to a txt file to measure performance
	stat_file.open ("HBM_10AP_VAriable1-5STA.txt",std::ios::app);

	// Tracking of synchronized nodes
	if (std::find(sync_mac.begin(), sync_mac.end(), session.g_partner_addr) == sync_mac.end())
	{
		stat_file << "\n";
		sync_mac.push_back(session.g_partner_addr);

		std::cout<< "ftm_sync [" << Simulator::Now().GetPicoSeconds() << "]  " <<  session.GetResponderAddr() << "(M)(Resp) - (Init)(S)" << session.g_partner_addr << " sync_diff " << ((node_resp->GetObject<LocalClock>()->GetLocalTime()) - (node_init->GetObject<LocalClock>()->GetLocalTime()))  << "  " << ((node_resp->GetObject<LocalClock>()->GetLocalTime().GetPicoSeconds()) - (node_init->GetObject<LocalClock>()->GetLocalTime().GetPicoSeconds()))<<std::endl;

		stat_file << (node_resp->GetObject<LocalClock>()->GetLocalTime()).GetSeconds() - (node_init->GetObject<LocalClock>()->GetLocalTime()).GetSeconds();

	}

	stat_file.close();
	//std::cout<<"sync_mac.size() " << sync_mac.size()<<std::endl;

}

void OffsetManager (Ptr<FtmSession::FtmDialog> dialog, FtmSession session)
{
        Time offset;
       
        /* offset calculation using the ftm timestamps t1,t2,t3 and t4*/	
	if (dialog->t2 > dialog->t1)
        {
                offset = PicoSeconds((dialog->t2 - dialog->t1));
        }
        else
        {
                offset = PicoSeconds((dialog->t1 - dialog->t2));
        }
     
        Ptr<PerfectClockModelImpl> clockImpl = CreateObject<PerfectClockModelImpl> ();
        clockImpl->SetAttribute ("Offset", TimeValue (offset));
        clockImpl->SetAttribute ("Frequency", DoubleValue (session.GetSTATSClock()->GetFrequency()));

	
	/*Set the clock of STA */
	session.GetSTATSClock()->SetAttribute ("ClockModel", PointerValue (clockImpl));
	session.GetSTATSClock()->SetClock (clockImpl);
        
	//NS_LOG_UNCOND("After TS clock3 " << session.GetSTATSClock()->GetLocalTime());
}

void PropagationDelayManager (FtmSession session)
{
	Time rtt_time;
	//int check = 0;
	Ptr<Node> node_resp;
	Ptr<PerfectClockModelImpl> Impl = CreateObject<PerfectClockModelImpl> ();

	Impl->SetAttribute ("Offset", TimeValue(PicoSeconds(session.GetMeanRTT ()/2)));
	Impl->SetAttribute ("Frequency", DoubleValue (session.GetSTATSClock()->GetFrequency()));
        
	/* This part of code is not stable. Setting of local clocks sometimes result in improper values
	 * The below part is kind of a workaround to set the clock when propagation delay is available.*/	
	int64_t before = session.GetSTATSClock()->GetLocalTime().GetPicoSeconds();
        session.GetSTATSClock()->SetClock (Impl);
        int64_t after = session.GetSTATSClock()->GetLocalTime().GetPicoSeconds();

        Impl->SetAttribute ("Offset", TimeValue(PicoSeconds(before - after + session.GetMeanRTT ())));
	Impl->SetAttribute ("Frequency", DoubleValue (session.GetSTATSClock()->GetFrequency()));
        session.GetSTATSClock()->SetClock (Impl);
        
	//NS_LOG_UNCOND("After After PD adding clock3 " << session.GetSTATSClock()->GetLocalTime().GetPicoSeconds());
	
}

void ReceivePacket (Ptr<Socket> socket)
{
	Ptr<Packet> packet;
	Address from;
	Ptr<Node> node;
	Ptr<LocalClock> clk_AP;
        Time off;
        TimestampTag timestamp;
	
	/* Search for the clock of AP from list of nodes */
	for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
	{
		node = NodeList::GetNode (i);
		if(socket == node->GetObject<Socket>())
		{
			clk_AP = node->GetObject<LocalClock>();
		}
	}

	while ((packet = socket->RecvFrom (from))) 
	{
		if (InetSocketAddress::IsMatchingType (from)) 
		{
			//NS_LOG_UNCOND ("Received " << packet->GetSize () << " bytes from " <<
			//               InetSocketAddress::ConvertFrom (from).GetIpv4 ());
		}
		if (packet->FindFirstMatchingByteTag (timestamp)) 
		{
			Time tx = timestamp.GetTimestamp ();
			off = timestamp.GetTimestamp () - clk_AP->GetLocalTime();
			//NS_LOG_UNCOND (" received ts " << timestamp.GetTimestamp ().GetPicoSeconds() << " clock0 " << clock0->GetLocalTime().GetPicoSeconds() << " offset " << timestamp.GetTimestamp () - clock0->GetLocalTime() << " clock1 " << clock1->GetLocalTime().GetPicoSeconds());

		}
	}

	Ptr<PerfectClockModelImpl> clockImpl = CreateObject<PerfectClockModelImpl> ();
	/* Set the clock of AP after receiving timestamp as bytetag from switch*/
	clockImpl->SetAttribute ("Offset", TimeValue (off));
	clk_AP->SetClock (clockImpl);
}

void GenerateTraffic (Ptr<WifiNetDevice> ap, Ptr<WifiNetDevice> sta, Address recvAddr, FtmParams ftm_params, Ptr<LocalClock> clock_0, Ptr<LocalClock> clock_3)
{

	Ptr<WifiMac> sta_mac = sta->GetMac();

	Mac48Address to = Mac48Address::ConvertFrom (recvAddr);
	
	Ptr<FtmSession> session = sta_mac->NewFtmSession(to,clock_0);

	if (session == nullptr)
	{
               return;

	}

	//create the wired error model
	//Ptr<WiredFtmErrorModel> wired_error = CreateObject<WiredFtmErrorModel> ();
	//wired_error->SetChannelBandwidth(WiredFtmErrorModel::Channel_20_MHz);
	Ptr<WirelessFtmErrorModel::FtmMap> map;
	map = CreateObject<WirelessFtmErrorModel::FtmMap> ();
	map->LoadMap ("src/wifi/ftm_map/10x10.map");

	//create wireless error model
	//map has to be created prior
	Ptr<WirelessFtmErrorModel> wireless_error = CreateObject<WirelessFtmErrorModel> ();
	wireless_error->SetFtmMap(map);
	wireless_error->SetNode(sta->GetNode());
	wireless_error->SetChannelBandwidth(WiredFtmErrorModel::Channel_20_MHz);

	//using wired error model in this case
	session->SetFtmErrorModel(wireless_error);

	session->SetFtmParams(ftm_params);
	session->SetSessionOverCallback(MakeCallback(&SessionOver));/* Session Over Callback */
	session->SetOffsetCorrectionCallback(MakeCallback(&OffsetManager)); /* Offset Management callback */
	session->SetPropgationDelayCallback(MakeCallback(&PropagationDelayManager)); /* Propagation delay manager callback */
	session->SetSTATSClock(clock_3); /* Set the local clock of STA to the FTM Session */
	session->SessionBegin(); /* Begin FTM Session */
}

void BeaconCheck_sta(std::string context, Mac48Address from, Mac48Address to)
{

	int check = 0;
	Ptr<Node> node_init, node_resp;
	Ptr<WifiNetDevice>init_dev ;
	Ptr<WifiNetDevice>resp_dev ;
	static int count=0;

	//Return if the beacon is for Master AP
	if ( to == "00:00:00:00:00:01")
		return;

	//Check the MAC if its already synchronized 
	if (std::find(done_mac.begin(), done_mac.end(), to) == done_mac.end())
	{
		done_mac.push_back(to);
	}
	else
	{
		return;
	}

	//Find the corresponding initiator from the nodelist
	for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
	{
		node_init = NodeList::GetNode (i);
		uint32_t nDevices = node_init->GetNDevices ();
		for (uint32_t j = 0; j < nDevices; ++j)
		{
			Ptr<NetDevice> pThisDev = node_init->GetDevice (j);
			if(pThisDev->GetObject<WifiNetDevice> () != nullptr)
			{
				init_dev =DynamicCast<WifiNetDevice> (pThisDev);
				Ptr<WifiMac> mac = init_dev->GetMac ();

				if ( to == mac->GetAddress())
				{
					check = 1;
					break;
				}
			}
		}

		if(check==1)
			break;
	}

	check=0;
	
	//Find the corresponding responder from the nodelist
	for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
	{
		node_resp = NodeList::GetNode (i);
		uint32_t nDevices = node_resp->GetNDevices ();
		for (uint32_t j = 0; j < nDevices; ++j)
		{
			Ptr<NetDevice> pThisDev = node_resp->GetDevice (j);
			if(pThisDev->GetObject<WifiNetDevice> () != nullptr)
			{
				resp_dev =DynamicCast<WifiNetDevice> (pThisDev);
				Ptr<WifiMac> mac = resp_dev->GetMac ();

				if ( from == mac->GetAddress())
				{
					check = 1;
					break;
				}
			}
		}

		if(check==1)
			break;
	}
	
	//set the default FTM params through the attribute system
	FtmParams ftm_params;
	ftm_params.SetNumberOfBurstsExponent(1); //2 bursts
	ftm_params.SetBurstDuration(7); //8 ms burst duration, this needs to be larger due to long processing delay until transmission

	ftm_params.SetMinDeltaFtm(10); //1000 us between frames
	ftm_params.SetPartialTsfNoPref(true);
	ftm_params.SetAsap(true);
	ftm_params.SetFtmsPerBurst(2);
	ftm_params.SetBurstPeriod(10); //1000 ms between burst periods

	//count = count + 1;
	/* Scheduling of FTM session */
	Simulator::ScheduleNow (&GenerateTraffic, resp_dev, init_dev, resp_dev->GetAddress(), ftm_params, node_resp->GetObject<LocalClock>(), node_init->GetObject<LocalClock>());
	count = count + 1;

}

void BeaconCheck(std::string context, Mac48Address from, Mac48Address to)
{

	int check = 0;
	Ptr<Node> node_init, node_resp;
	Ptr<WifiNetDevice>init_dev ;
	Ptr<WifiNetDevice>resp_dev ;
	static int count=0;

	//Return if the beacon is for Master AP
	if ( to == "00:00:00:00:00:01")
		return;

	//Check the MAC if its already synchronized
	if (std::find(done_mac.begin(), done_mac.end(), to) == done_mac.end())
	{
		done_mac.push_back(to);
	}
	else
	{
		return;
	}

	//Maintain initiator and responder map
	auto it = init_resp_map.find(to);

	if(it == init_resp_map.end())
	{
		init_resp_map.insert(std::make_pair(to, from));
	}
	else if ( it->second == from)
	{
		//NS_LOG_UNCOND("Next iter of sync");
	}
	else
	{
		return;
	}

	//Find the corresponding initiator from the nodelist
	for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
	{
		node_init = NodeList::GetNode (i);
		uint32_t nDevices = node_init->GetNDevices ();
		for (uint32_t j = 0; j < nDevices; ++j)
		{
			Ptr<NetDevice> pThisDev = node_init->GetDevice (j);
			if(pThisDev->GetObject<WifiNetDevice> () != nullptr)
			{
				init_dev =DynamicCast<WifiNetDevice> (pThisDev);
				Ptr<WifiMac> mac = init_dev->GetMac ();

				if ( to == mac->GetAddress())
				{
					check = 1;
					break;
				}
			}
		}
		if(check==1)
			break;
	}

	check=0;

	//Find the corresponding responder from the nodelist
	for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
	{
		node_resp = NodeList::GetNode (i);
		uint32_t nDevices = node_resp->GetNDevices ();
		for (uint32_t j = 0; j < nDevices; ++j)
		{
			Ptr<NetDevice> pThisDev = node_resp->GetDevice (j);
			if(pThisDev->GetObject<WifiNetDevice> () != nullptr)
			{
				resp_dev =DynamicCast<WifiNetDevice> (pThisDev);
				Ptr<WifiMac> mac = resp_dev->GetMac ();

				if ( from == mac->GetAddress())
				{
					check = 1;
					break;
				}
			}
		}

		if(check==1)
			break;
	}
	
	//set the default FTM params through the attribute system
	FtmParams ftm_params;
	ftm_params.SetNumberOfBurstsExponent(1); //2 bursts
	ftm_params.SetBurstDuration(7); //8 ms burst duration, this needs to be larger due to long processing delay until transmission

	ftm_params.SetMinDeltaFtm(10); //1000 us between frames
	ftm_params.SetPartialTsfNoPref(true);
	ftm_params.SetAsap(true);
	ftm_params.SetFtmsPerBurst(2);
	ftm_params.SetBurstPeriod(10); //1000 ms between burst periods

	//count = count + 1;
	/* Scheduling of FTM session */
	Simulator::ScheduleNow (&GenerateTraffic, resp_dev, init_dev, resp_dev->GetAddress(), ftm_params, node_resp->GetObject<LocalClock>(), node_init->GetObject<LocalClock>());
	count = count + 1;

}



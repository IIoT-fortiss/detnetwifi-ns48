/**
 * Copyright (C) 2021, 2022 fortiss GmbH
 * @author Sugandh Huthanahally Mohan – huthanahally@fortiss.org
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This file holds the definitions of all the functions required for selection of best FTM responder.
 */

#include "ns3/perfect-clock-model-impl.h"
#include "ns3/local-clock.h"
#include "ns3/ftm-header.h"
#include "ns3/ftm_sync.h"
#include "ns3/wifi-setup.h"
#include <fstream>
#include <iostream>

//Min Max values for normalizing score variables
#define MIN_RATE 6
#define MAX_RATE 96
#define MIN_CW 20
#define MAX_CW 160
#define MIN_nSTA 1
#define MAX_nSTA 64
#define MAX_FTMs 128
#define MIN_FTMs 1
#define MIN_DIST 0
#define MAX_DIST 300
#define MIN_SERVING 1
#define MAX_SERVING 64 


using namespace ns3;

std::map<Mac48Address, uint32_t[9]> rate_map;  //Map for the supported rates
std::map<Mac48Address, int> nFTMs_map;         //Map for the number of FTMs supported
std::map<Mac48Address, double> ap_rank;        //Ranked APs
std::map<Mac48Address, int> n_ftm_session_map; //Session Maps
std::map<Mac48Address, Mac48Address> s_init_resp_map; //Initiator-Responder Map

void SessionOver_selection (FtmSession session)
{
	std::cout << "RTT: " << session.GetMeanRTT () << " time " << Simulator::Now().GetSeconds() << " Init " << session.g_partner_addr << " resp " << session.GetResponderAddr() << std::endl;

	// Remove the session from the MAP once session over
	std::map<Mac48Address, int>::iterator it = n_ftm_session_map.find(session.GetResponderAddr());
	if (it != n_ftm_session_map.end())
	{
		if(it->second !=0 )
		{
			it->second = it->second - 1;
		}
	}
}

Mac48Address select_ftm_responder(Ptr<WifiNetDevice> sta_device)
{
	//Variables to hold score
	double  numberFTMs=0; 
	double distance=0.0;
	double channel_width=0;
	double nSTAs=0;
	double serving_req=0;


	//Loop through all the available FTM responders to assign score based on their capability
	for (std::map<Mac48Address, uint32_t[9]>::iterator it = rate_map.begin(); it != rate_map.end(); ++it)
	{
		//Check if already session exists between an AP and STA
		for (std::map<Mac48Address, Mac48Address>::iterator itx = s_init_resp_map.begin(); itx != s_init_resp_map.end(); ++itx)
		{
			if(itx->first == sta_device->GetMac()->GetAddress())
			{
				if(itx->second == it->first)
				{
					break;
				}
			}

		}
		
		uint32_t* rates = it->second;
		uint32_t max_rate = rates[0];
		
		//Find the max supported rate by an AP
		for(int i=0; i<9; i++)
		{
			if(rates[i] > max_rate)
			{
				max_rate = rates[i];
			}
		}

		Ptr<Node> node;
		int check = 0;

		//Find the channel width and number of associated STAs
		for (uint32_t i = 0; i < NodeList::GetNNodes (); i++)
		{
			node = NodeList::GetNode (i);
			uint32_t nDevices = node->GetNDevices ();
			for (uint32_t j = 0; j < nDevices; ++j)
			{
				Ptr<NetDevice> pThisDev = node->GetDevice (j);
				if(pThisDev->GetObject<WifiNetDevice> () != nullptr)
				{
					Ptr<WifiNetDevice>dev =DynamicCast<WifiNetDevice> (pThisDev);
					Ptr<WifiMac> mac = dev->GetMac ();
					if ( it->first == mac->GetAddress())
					{
						Ptr<ApWifiMac> apWifiMac = mac ->GetObject<ApWifiMac> ();
						channel_width = dev->GetPhy()->GetChannelWidth();
						nSTAs = (uint32_t)apWifiMac->GetStaList(0).size();

						check=1;
						break;
					}
				}
			}
			if(check==1)
				break;
		}

		//Find the position of AP relative to the STA
		Ptr<MobilityModel> mobility_ap = node->GetObject<MobilityModel> ();
		Vector pos_ap = mobility_ap->GetPosition ();

		Ptr<MobilityModel> mobility_sta = sta_device->GetNode()->GetObject<MobilityModel> ();
		Vector pos_sta = mobility_sta->GetPosition ();

		distance = sqrt( ((pos_sta.x - pos_ap.x)*(pos_sta.x - pos_ap.x)) + ((pos_sta.y - pos_ap.y)*(pos_sta.y - pos_ap.y)) );

		//Find the number of FTMs supported by the AP
		for (std::map<Mac48Address, int>::iterator it1 = nFTMs_map.begin(); it1 != nFTMs_map.end(); ++it1)
		{
			if(it1->first == it->first)
			{
				numberFTMs = it1->second;
			}
		}
		//Find the number of serving FTM sessions
		for (std::map<Mac48Address, int>::iterator it3 = n_ftm_session_map.begin(); it3 != n_ftm_session_map.end(); ++it3)
		{
			if(it3->first == it->first)
			{
				serving_req = it3->second;
			}
		}

		//Normalize the values
		max_rate = max_rate/1000000;
		max_rate = (max_rate - MIN_RATE)/(MAX_RATE - MIN_RATE);
		channel_width = (channel_width - MIN_CW)/(MAX_CW- MIN_CW);
		nSTAs = (nSTAs - MIN_nSTA)/(MAX_nSTA - MIN_nSTA);
		numberFTMs = (numberFTMs - MIN_FTMs)/(MAX_FTMs- MIN_FTMs);
		distance = (distance - MIN_DIST)/(MAX_DIST - MIN_DIST);
		serving_req = (serving_req- MIN_SERVING)/(MAX_SERVING- MIN_SERVING);

		//score the AP
		double score = (max_rate*0.1) + (channel_width*0.1) + ((1-nSTAs)*0.5) + (numberFTMs*0.1)  + ((1-serving_req)*0.4) + ((1-distance)*0.1);
		std::cout << std::fixed;

		ap_rank.insert(std::make_pair(it->first, score));
	}

	//Find the AP with highest score
	double highest = 0;
	Mac48Address c_mac;
	for (std::map<Mac48Address, double>::iterator it2 = ap_rank.begin(); it2 != ap_rank.end(); ++it2)
	{
		if(it2->second > highest)
		{
			highest = it2->second;
			c_mac = it2->first;
		}

	}

	ap_rank.clear();

	return c_mac;
}

void GenerateTraffic_selection (Ptr<WifiNetDevice> sta)
{
	std::cout << " In GenerateTraffic"  << Simulator::Now().GetSeconds() << " from "<< sta->GetMac()->GetAddress() << std::endl;
	Ptr<WifiMac> sta_mac = sta->GetMac();

	Mac48Address to =select_ftm_responder(sta);

	// The below part is for performance evaluation. Can be ignored.
	std::ofstream f_ap1, f_ap2, f_ap3, f_ap4, f_ap5;

	if(to == "00:00:00:00:00:01")
	{
		f_ap1.open ("f_AP1.txt",std::ios::app);
		f_ap1 << "\n";
		f_ap1 << "n" << Simulator::Now().GetSeconds() << "i " << to;

	}
	if(to == "00:00:00:00:00:02")
	{
		f_ap2.open ("f_AP2.txt",std::ios::app);
		f_ap2 << "\n";
		f_ap2 << "n" << Simulator::Now().GetSeconds() << "i " << to;

	}
	if(to == "00:00:00:00:00:03")
	{
		f_ap3.open ("f_AP3.txt",std::ios::app);
		f_ap3 << "\n";
		f_ap3 << "n" << Simulator::Now().GetSeconds() << "i " << to;

	}

	if(to == "00:00:00:00:00:04")
	{
		f_ap4.open ("f_AP4.txt",std::ios::app);
		f_ap4 << "\n";
		f_ap4 << "n" << Simulator::Now().GetSeconds() << "i " << to;

	}

	if(to == "00:00:00:00:00:05")
	{
		f_ap5.open ("f_AP5.txt",std::ios::app);
		f_ap5 << "\n";
		f_ap5 << "n" <<Simulator::Now().GetSeconds() << "i " << to;

	}
	Ptr<FtmSession> session = sta_mac->NewFtmSession(to);
	if (session == nullptr)
	{
		return;
	}

	std::cout << " In GenerateTraffic "  << Simulator::Now().GetSeconds() << " from "<< sta->GetMac()->GetAddress() <<" to " << to << std::endl;


	//Create an entry for responder and initiator
	s_init_resp_map.insert(std::make_pair(sta->GetMac()->GetAddress(), to));

	//Map the FTM session with the MAC
	std::map<Mac48Address, int>::iterator it = n_ftm_session_map.find(to);if (it != n_ftm_session_map.end())
	{
		if(it->second != 0 && it->second > 0)
		{
			it->second=it->second+1;
		}
		else if(it->second == 0)
		{
			it->second = 1;
		}
		else
		{
			it->second = 0;
		}
	}
	else
	{
		n_ftm_session_map.insert(std::make_pair(to, 1));
	}

	Ptr<WirelessFtmErrorModel::FtmMap> map;
	map = CreateObject<WirelessFtmErrorModel::FtmMap> ();
	map->LoadMap ("src/wifi/ftm_map/10x10.map");

	//create wireless error model
	//map has to be created prior
	Ptr<WirelessFtmErrorModel> wireless_error = CreateObject<WirelessFtmErrorModel> ();
	wireless_error->SetFtmMap(map);
	wireless_error->SetNode(sta->GetNode());
	wireless_error->SetChannelBandwidth(WiredFtmErrorModel::Channel_20_MHz);
	session->SetFtmErrorModel(wireless_error);

	//create the parameter for this session and set them
	FtmParams ftm_params;
	ftm_params.SetStatusIndication(FtmParams::RESERVED);
	ftm_params.SetStatusIndicationValue(0);
	ftm_params.SetNumberOfBurstsExponent(1); //128 bursts
	ftm_params.SetBurstDuration(6); //4 ms burst duration, this needs to be larger due to long processing delay until transmission
	ftm_params.SetMinDeltaFtm(2); //100 us between frames
	ftm_params.SetPartialTsfNoPref(true);
	ftm_params.SetAsap(true);
	ftm_params.SetFtmsPerBurst(2);
	ftm_params.SetBurstPeriod(1); //100 ms between burst periods

	session->SetFtmParams(ftm_params);
	session->SetSessionOverCallback(MakeCallback(&SessionOver_selection));
	session->SessionBegin();
}

void start_process(Ptr<WifiNetDevice> wifi_ap[], Ptr<WifiNetDevice> wifi_sta[], Ptr<NetDevice> ap[])
{
	std::cout << "kasbkas " << wifi_ap[1]->GetMac ()->GetAddress() << std::endl;

	//(example) scheduling all the STA for generating FTM requests
	for(int m=0; m<50; m++)
	{
		for(int k=5; k<100; k=k+5)
		{
			Simulator::ScheduleWithContext (0,Seconds (k), &GenerateTraffic_selection, wifi_sta[m]);
		}
	}

}

void beacon_callback(std::string context, Mac48Address addr, MgtBeaconHeader beacon, Ptr<Packet> pkt)
{
	// Beacon parsing disabled — FTMsTag and GetSupportedRates/GetNRates were
	// removed from ns-3.48. Rate info collection is skipped.
	(void)context; (void)addr; (void)beacon; (void)pkt;
}


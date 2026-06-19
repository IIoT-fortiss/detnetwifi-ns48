/**
* Copyright (C) 2021, 2022 fortiss GmbH
* @author Sugandh Huthanahally Mohan – huthanahally@fortiss.org
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License version 2 as
* published by the Free Software Foundation;
*

* This file holds the declarations of all the functions required for FTM responder selection procedure.
*/

#include "ns3/wifi-module.h"
#include "ns3/perfect-clock-model-impl.h"
#include "ns3/local-clock.h"
#include "ns3/ftm-header.h"
#include "ns3/mgt-headers.h"
#include "ns3/ftm-error-model.h"
#include "ns3/ftm_sync.h"

using namespace ns3;

/**
* start_process Start the process of selecting the best FTM responder
*
* \param wifi_ap the AP wifi net devices
* \param wifi_sta the STA wifi net devices
* \param ap the AP Net devices
*/
void start_process(Ptr<WifiNetDevice> wifi_ap[], Ptr<WifiNetDevice> wifi_sta[], Ptr<NetDevice> ap[]);

/**
* GenerateTraffic_selection start the FTM process by STA to a suitable FTM responder
*
* \param sta STA wifi net device
*/
void GenerateTraffic_selection (Ptr<WifiNetDevice> sta);

/**
* select_ftm_responder select the best FTM responder
*
* \param sta_device STA wifi net device
*
* \return MAC Address of the best responder
*/
Mac48Address select_ftm_responder(Ptr<WifiNetDevice> sta_device);

/**
* SessionOver_selection Session Over callback for the best chosen responder
*
* \param session session id  
*/
void SessionOver_selection (FtmSession session);

/**
* beacon_callback Callback when a beacon received to gather the data required for the selection procedure
*
* \param addr MACAddress from which beacon originated
* \param beacon Beacon Header
* \param pkt packet of the beacon
*/
void beacon_callback(std::string context, Mac48Address addr, MgtBeaconHeader beacon, Ptr<Packet> pkt);

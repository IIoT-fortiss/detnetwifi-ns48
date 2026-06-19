#ifndef TRAFFICCLASS_H
#define TRAFFICCLASS_H

#include <string>

struct TrafficClass 
{
	std::string name;
	uint8_t tos;       // Type of Service (ToS)
	uint8_t pcp;       // Priority Code Point (PCP)
	uint32_t bandwidth; // Bandwidth allocation in kbps
	uint32_t maxSize;  // Maximum size in bytes
	std::string dataRate;  // DataRate as a string
	uint8_t dscp; // DSCP field
	uint32_t packetSize;   // Packet size in bytes
	std::string messageType;       // "CBR" or "VBR"
    	double interarrivalTime;       // Interarrival time in seconds

	TrafficClass(const std::string& n, uint8_t t, uint8_t p, uint32_t b, uint32_t m, const std::string& d, uint8_t ds, uint32_t ps, const std::string& mt, double it)
		: name(n), tos(t), pcp(p), bandwidth(b), maxSize(m), dataRate(d), dscp(ds), packetSize(ps), messageType(mt), interarrivalTime(it) {}

};

#endif // TRAFFICCLASS_H
       



















































































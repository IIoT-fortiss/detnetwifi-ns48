#include "ns3/header.h"

class PcpHeader : public ns3::Header
{
public:
	PcpHeader() : m_pcp(0) {}

	void SetPcp(uint32_t pcp)
	{
		m_pcp = pcp;
	}

	uint32_t GetPcp() const
	{
		return m_pcp;
	}

	static ns3::TypeId GetTypeId()
	{
		static ns3::TypeId tid = ns3::TypeId("PcpHeader")
						.SetParent<ns3::Header>()
						.SetGroupName("TrafficControl");
		return tid;
	}

	virtual ns3::TypeId GetInstanceTypeId() const
	{
		return GetTypeId();
	}

	virtual void Serialize(ns3::Buffer::Iterator start) const
	{
		start.WriteU32(m_pcp);
	}

	virtual uint32_t Deserialize(ns3::Buffer::Iterator start)
	{
		m_pcp = start.ReadU32();
		return GetSerializedSize();
	}

	virtual uint32_t GetSerializedSize() const
	{
		return 4; // 4 bytes for storing the PCP value
	}
	
	virtual void Print(std::ostream &os) const
	{
		os << "PCP: " << m_pcp;
	}
	
private:
	uint32_t m_pcp;

};


































































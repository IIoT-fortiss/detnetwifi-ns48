#include "ns3/tag.h"
#include "ns3/uinteger.h"
#include "ns3/log.h"

using namespace ns3;

class VlanTag : public Tag
{
	public:
		static TypeId GetTypeId(void)
		{
			static TypeId tid = TypeId("ns3::VlanTag")
				.SetParent<Tag>()
				.SetGroupName("Network")
				.AddConstructor<VlanTag>();
			return tid;
		}

		TypeId GetInstanceTypeId(void) const override
		{
			return GetTypeId();
		}

		uint32_t GetSerializedSize(void) const override
		{
			return 2; // VLAN ID and PCP can fit in 2 bytes
		}
		
		void Serialize(TagBuffer i) const override
		{
			i.WriteU16((m_vlanId << 3) | m_pcp); // Serialize VLAN ID and PCP together
		}

		void Deserialize(TagBuffer i) override
		{
			uint16_t data = i.ReadU16();
			m_vlanId = data >> 3;
			m_pcp = data & 0x7;
		}

	  	void Print(std::ostream &os) const override
		{
			os << "VLAN ID=" << m_vlanId << ", PCP=" << static_cast<uint32_t>(m_pcp);
		}

		void SetVlanId(uint16_t vlanId)
		{
			m_vlanId = vlanId;
		}

		uint16_t GetVlanId(void) const
		{
			return m_vlanId;
		}

		void SetPcp(uint8_t pcp)
		{
			m_pcp = pcp;
		}

		uint8_t GetPcp(void) const
		{
			return m_pcp;
		}
		
	private:
		uint16_t m_vlanId;
		uint8_t m_pcp;

};
















































































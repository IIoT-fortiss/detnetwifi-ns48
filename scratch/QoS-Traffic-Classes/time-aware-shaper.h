#ifndef TIME_AWARE_SHAPER_H
#define TIME_AWARE_SHAPER_H

#include "ns3/queue-disc.h"
#include "ns3/packet.h"
#include "ns3/event-id.h"
#include "ns3/nstime.h"
#include <vector>
#include <map>

namespace ns3 {

class TimeAwareShaper : public QueueDisc
{
public:
    static TypeId GetTypeId(void);

    TimeAwareShaper();
    virtual ~TimeAwareShaper();

    void SetGateControlList(std::vector<bool> gcl, Time cycleTime);
    void SetTrafficClassPriority(uint32_t pcp, uint8_t priority);
    bool ValidateConfig();

    uint32_t GetTrafficClass() const { return m_trafficClass; }

protected:
    virtual bool DoEnqueue(Ptr<QueueDiscItem> item) override;
    virtual Ptr<QueueDiscItem> DoDequeue(void) override;
    virtual Ptr<const QueueDiscItem> DoPeek(void) override;
    virtual bool CheckConfig(void) override;
    virtual void InitializeParams(void) override;

private:
    enum DropReason
    {
        OVERLIMIT_DROP = 1,
        UNSUPPORTED_DROP = 2
    };

    std::vector<bool> m_gcl;
    Time m_cycleTime;
    EventId m_cycleEvent;
    uint32_t m_currentSlot;
    uint32_t m_trafficClass;

    std::map<uint32_t, uint8_t> m_trafficClassPriority;

    void CycleEvent();
};

} // namespace ns3

#endif // TIME_AWARE_SHAPER_H

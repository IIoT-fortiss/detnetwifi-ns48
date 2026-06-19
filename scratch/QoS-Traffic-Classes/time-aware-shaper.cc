#include "time-aware-shaper.h"
#include "ns3/log.h"
#include "ns3/simulator.h"
#include "ns3/packet.h"
#include "ns3/queue.h"
#include "ns3/queue-disc.h"
#include "ns3/drop-tail-queue.h"
#include "ns3/uinteger.h"

namespace ns3 {

NS_LOG_COMPONENT_DEFINE("TimeAwareShaper");
NS_OBJECT_ENSURE_REGISTERED(TimeAwareShaper);

TypeId TimeAwareShaper::GetTypeId(void)
{
    static TypeId tid = TypeId("ns3::TimeAwareShaper")
        .SetParent<QueueDisc>()
        .SetGroupName("TrafficControl")
        .AddConstructor<TimeAwareShaper>()
        .AddAttribute("TrafficClass",
                      "Traffic class priority level for this shaper.",
                      UintegerValue(0),
                      MakeUintegerAccessor(&TimeAwareShaper::m_trafficClass),
                      MakeUintegerChecker<uint32_t>());
    return tid;
}

TimeAwareShaper::TimeAwareShaper()
    : m_cycleTime(MilliSeconds(100)),
      m_currentSlot(0),
      m_trafficClass(0)
{
    NS_LOG_FUNCTION(this);
}

TimeAwareShaper::~TimeAwareShaper()
{
    NS_LOG_FUNCTION(this);
}

void TimeAwareShaper::SetGateControlList(std::vector<bool> gcl, Time cycleTime)
{
    NS_LOG_FUNCTION(this);
    NS_ASSERT(!gcl.empty());

    m_gcl = gcl;
    m_cycleTime = cycleTime;

    if (!m_gcl.empty())
    {
        m_cycleEvent = Simulator::Schedule(m_cycleTime / m_gcl.size(), &TimeAwareShaper::CycleEvent, this);
    }
}

void TimeAwareShaper::SetTrafficClassPriority(uint32_t pcp, uint8_t priority)
{
    NS_LOG_FUNCTION(this << pcp << priority);
    m_trafficClassPriority[pcp] = priority;
}

bool TimeAwareShaper::DoEnqueue(Ptr<QueueDiscItem> item)
{
    NS_LOG_FUNCTION(this);

    if (!m_gcl.empty() && !m_gcl[m_currentSlot])
    {
        NS_LOG_INFO("Gate closed, dropping packet.");
        DropBeforeEnqueue(item, "GateClosed");
        return false;
    }

    if (GetInternalQueue(0)->Enqueue(item))
    {
        NS_LOG_INFO("Packet enqueued successfully.");
        return true;
    }

    DropBeforeEnqueue(item, "OverLimit");
    return false;
}

Ptr<QueueDiscItem> TimeAwareShaper::DoDequeue(void)
{
    NS_LOG_FUNCTION(this);

    if (m_gcl.empty() || !m_gcl[m_currentSlot])
    {
        NS_LOG_INFO("Gate closed, no packet dequeued.");
        return nullptr;
    }

    return GetInternalQueue(0)->Dequeue();
}

Ptr<const QueueDiscItem> TimeAwareShaper::DoPeek(void)
{
    NS_LOG_FUNCTION(this);
    return GetInternalQueue(0)->Peek();
}

bool TimeAwareShaper::CheckConfig(void)
{
    NS_LOG_FUNCTION(this);
    if (GetNInternalQueues() == 0)
    {
        AddInternalQueue(CreateObjectWithAttributes<DropTailQueue<QueueDiscItem>>(
            "MaxSize", QueueSizeValue(QueueSize("1000p"))));
    }
    return !m_gcl.empty();
}

void TimeAwareShaper::InitializeParams(void)
{
    NS_LOG_FUNCTION(this);
    m_currentSlot = 0;
}

void TimeAwareShaper::CycleEvent()
{
    NS_LOG_FUNCTION(this);

    if (!m_gcl.empty())
    {
        m_currentSlot = (m_currentSlot + 1) % m_gcl.size();
        m_cycleEvent = Simulator::Schedule(m_cycleTime / m_gcl.size(), &TimeAwareShaper::CycleEvent, this);
    }
}

bool TimeAwareShaper::ValidateConfig()
{
    return !m_gcl.empty();
}

} // namespace ns3

#include "Engine/Animation/timeline.h"
#include <algorithm>


void Timeline::Add(const std::string& name, float duration, UpdateFunc onUpdate, EventFunc onEnter)
{
    Section section;
    section.Name = name;
    section.Start = GetTotalDuration();
    section.Duration = std::max(duration, 0.0f);
    section.OnUpdate = std::move(onUpdate);
    section.OnEnter = std::move(onEnter);

    m_Sections.push_back(std::move(section));
}


float Timeline::GetTotalDuration() const
{
    if (m_Sections.empty())
        return 0.0f;

    const Section& last = m_Sections.back();
    return last.Start + last.Duration;
}


float Timeline::LocalT(const Section& section) const
{
    if (section.Duration <= 0.0f) return 1.0f; //終了とみなす

    return std::clamp((m_Time - section.Start) / section.Duration, 0.0f, 1.0f);
}


void Timeline::Update(float deltaTime)
{
    if (m_Finished || m_Sections.empty()) return;

    m_Time += deltaTime;

    while (true)
    {
        Section& section = m_Sections[m_Current];

        if (!m_Entered)
        {
            m_Entered = true;
            if (section.OnEnter) section.OnEnter();
        }

        const float end = section.Start + section.Duration;

        if (m_Time < end)
        {
            //この区間の途中
            if (section.OnUpdate) section.OnUpdate(LocalT(section));
            return;
        }

        //この区間を最後の状態で終わらせてから、次へ
        if (section.OnUpdate) section.OnUpdate(1.0f);

        if (m_Current + 1 >= static_cast<int>(m_Sections.size()))
        {
            m_Finished = true;
            if (m_OnFinished) m_OnFinished();
            return;
        }

        m_Current++;
        m_Entered = false;
    }
}


void Timeline::Seek(float time)
{
    if (m_Sections.empty())
        return;

    m_Time = std::clamp(time, 0.0f, GetTotalDuration());
    m_Finished = false;
    m_Entered = false;

    //時刻が入る区間を探す（最後の区間の終わりちょうどなら最後の区間）
    m_Current = static_cast<int>(m_Sections.size()) - 1;
    for (int i = 0; i < static_cast<int>(m_Sections.size()); i++)
    {
        const Section& section = m_Sections[i];
        if (m_Time < section.Start + section.Duration)
        {
            m_Current = i;
            break;
        }
    }
}


void Timeline::SkipTo(const std::string& name)
{
    for (const Section& section : m_Sections)
    {
        if (section.Name == name)
        {
            Seek(section.Start);
            return;
        }
    }
}


const Timeline::Section* Timeline::GetCurrentSection() const
{
    if (m_Sections.empty())
        return nullptr;

    return &m_Sections[m_Current];
}

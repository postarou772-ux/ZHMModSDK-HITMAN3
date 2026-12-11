#include "HealthBoost.h"

#include "Hooks.h"
#include "Logging.h"

#include <algorithm>
#include <cmath>

#include <Glacier/ZGameLoopManager.h>
#include <Glacier/ZHitman5.h>
#include <Glacier/SGameUpdateEvent.h>

#include <IconsMaterialDesign.h>

HealthBoost::~HealthBoost() {
    const ZMemberDelegate<HealthBoost, void(const SGameUpdateEvent&)> s_Delegate(this, &HealthBoost::OnFrameUpdate);
    Globals::GameLoopManager->UnregisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);
}

void HealthBoost::Init() {
    m_Enabled = GetSettingBool("general", "enabled", true);
    m_BonusPercent = GetSettingDouble("general", "bonus_percent", 400.0);
}

void HealthBoost::OnEngineInitialized() {
    const ZMemberDelegate<HealthBoost, void(const SGameUpdateEvent&)> s_Delegate(this, &HealthBoost::OnFrameUpdate);
    Globals::GameLoopManager->RegisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);
}

void HealthBoost::SaveSettings() {
    SetSettingBool("general", "enabled", m_Enabled);
    SetSettingDouble("general", "bonus_percent", m_BonusPercent);
}

void HealthBoost::OnFrameUpdate(const SGameUpdateEvent& p_UpdateEvent) {
    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman || !s_LocalHitman.m_pInterfaceRef) {
        m_LastHealth = nullptr;
        return;
    }

    ZHM5Health* s_Health = s_LocalHitman.m_pInterfaceRef->m_pHealth;

    if (!s_Health) {
        m_LastHealth = nullptr;
        return;
    }

    const float s_CurrentMax = s_Health->m_fMaxHitPoints.Get();

    // 新しいミッション/シーンで体力オブジェクトが変わった、
    // またはゲーム側が最大体力を書き換えた場合は、元の値を取り直す。
    const bool s_NeedsRebase = s_Health != m_LastHealth || std::fabs(s_CurrentMax - m_AppliedMaxHp) > 0.01f;

    if (s_NeedsRebase) {
        if (s_CurrentMax <= 0.f) {
            return;
        }

        m_LastHealth = s_Health;
        m_BaseMaxHp = s_CurrentMax;
        m_AppliedMaxHp = s_CurrentMax;
        m_Dirty = true;
    }

    if (m_Dirty) {
        ApplyBoost(s_Health);
        m_Dirty = false;
    }
}

void HealthBoost::ApplyBoost(ZHM5Health* p_Health) {
    const float s_OldMax = p_Health->m_fMaxHitPoints.Get();
    const float s_OldHp = p_Health->m_fHitPoints.Get();

    const double s_Multiplier = m_Enabled ? (1.0 + std::max(0.0, m_BonusPercent) / 100.0) : 1.0;
    const float s_NewMax = static_cast<float>(m_BaseMaxHp * s_Multiplier);

    if (s_OldMax <= 0.f || s_NewMax <= 0.f) {
        return;
    }

    // 現在の体力は「最大体力に対する割合」を保ったまま新しい最大値に合わせる。
    const float s_Ratio = std::clamp(s_OldHp / s_OldMax, 0.f, 1.f);
    const float s_NewHp = s_NewMax * s_Ratio;

    p_Health->m_fMaxHitPoints.Set(s_NewMax);
    p_Health->m_fHitPoints.Set(s_NewHp);

    m_AppliedMaxHp = s_NewMax;

    Logger::Debug("[HealthBoost] MaxHP {} -> {} (HP {} -> {})", s_OldMax, s_NewMax, s_OldHp, s_NewHp);
}

void HealthBoost::OnDrawMenu() {
    if (ImGui::Button(ICON_MD_FAVORITE " HEALTH BOOST")) {
        m_ShowWindow = !m_ShowWindow;
    }
}

void HealthBoost::OnDrawUI(const bool p_HasFocus) {
    if (!p_HasFocus || !m_ShowWindow) {
        return;
    }

    ImGui::PushFont(SDK()->GetImGuiBlackFont());
    const auto s_Expanded = ImGui::Begin(ICON_MD_FAVORITE " Health Boost", &m_ShowWindow);
    ImGui::PushFont(SDK()->GetImGuiRegularFont());

    if (s_Expanded) {
        bool s_Changed = false;

        s_Changed |= ImGui::Checkbox("Enabled", &m_Enabled);

        float s_Percent = static_cast<float>(m_BonusPercent);
        if (ImGui::SliderFloat("Bonus (%)", &s_Percent, 0.f, 2000.f, "%.0f%%")) {
            m_BonusPercent = s_Percent;
            s_Changed = true;
        }

        ImGui::TextDisabled("+400%% = max health x5");

        if (m_BaseMaxHp > 0.f) {
            ImGui::Text("Base max HP: %.1f  /  Applied: %.1f", m_BaseMaxHp, m_AppliedMaxHp);
        }

        if (s_Changed) {
            m_Dirty = true;
            SaveSettings();
        }
    }

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopFont();
}

DEFINE_ZHM_PLUGIN(HealthBoost);

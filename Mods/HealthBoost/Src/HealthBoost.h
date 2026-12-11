#pragma once

#include "IPluginInterface.h"

#include <Glacier/ZEntity.h>

class ZHM5Health;
struct SGameUpdateEvent;

class HealthBoost : public IPluginInterface {
public:
    HealthBoost() = default;
    ~HealthBoost() override;

    void Init() override;
    void OnEngineInitialized() override;
    void OnDrawMenu() override;
    void OnDrawUI(bool p_HasFocus) override;

private:
    void OnFrameUpdate(const SGameUpdateEvent& p_UpdateEvent);
    void ApplyBoost(ZHM5Health* p_Health);
    void SaveSettings();

private:
    // 設定 (INI: [general] enabled / bonus_percent)
    bool m_Enabled = true;
    double m_BonusPercent = 400.0; // +400% = 最大体力が元の5倍

    bool m_ShowWindow = false;
    bool m_Dirty = true;

    // 現在ブーストをかけている体力オブジェクトと、その元の最大体力
    ZHM5Health* m_LastHealth = nullptr;
    float m_BaseMaxHp = 0.f;
    float m_AppliedMaxHp = 0.f;
};

DECLARE_ZHM_PLUGIN(HealthBoost)

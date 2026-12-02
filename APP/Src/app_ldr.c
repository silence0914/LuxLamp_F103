//
// Created by wangm on 2026/12/2.
//
// app_dimmer.c —— 光敏 ADC 码 → 物理量的纯换算实现。
//
// 表与插值逻辑复制自 tool/Src/tool_convert.c（该文件保持不动）。
// 换光敏型号时只需重算下面 s_ldr_tab 这一张表，换算函数本身不用改。
//

#include "../Inc/app_ldr.h"

#include <stdbool.h>

/* ==================================================================
 * 光敏电阻 LDR：ADC 码 → 相对照度 / lux
 *
 *   R_LDR = Rfix · n / (4095 − n)          （光敏在 GND 侧）
 *   Lux   = 10 · (R10 / R_LDR)^(1/γ)       R10 = 10kΩ，γ = 0.7（GL5528）
 *
 * 表按 ADC 码从大到小排列（暗 → 亮）。
 * pct 的刻度是"每 20% 一个数量级"，所以相邻点之间线性插值相当于在对数域里插，
 * 低光照段的灵敏度不会被线性映射吃掉。
 * ================================================================== */

typedef struct {
    uint16_t adc;   /* ADC 码 */
    uint32_t lux10; /* 照度 ×10（0 表示全黑） */
    uint8_t pct;    /* 相对照度百分比 0~100 */
} AppLdrPoint;

static const AppLdrPoint s_ldr_tab[] = {
    /*    ADC      lux×10    pct */
    {4054, 0, 0},      /* 全黑，R>1M */
    {3938, 1, 0},      /* ≲0.1 lux */
    {3414, 10, 20},    /* 1 lux     R≈50k  */
    {2863, 30, 29},    /* 3 lux     R≈23k  */
    {2048, 100, 40},   /* 10 lux    R=10k  */
    {1297, 300, 50},   /* 30 lux    R≈4.6k */
    {681, 1000, 60},   /* 100 lux   R≈2.0k */
    {346, 3000, 70},   /* 300 lux   R≈0.9k */
    {157, 10000, 80},  /* 1000 lux  R≈0.4k */
    {74, 30000, 90},   /* 3000 lux  R≈0.18k */
    {32, 100000, 100}, /* 10000 lux R≈80Ω  */
};

#define LDR_TAB_N   (sizeof(s_ldr_tab) / sizeof(s_ldr_tab[0]))

/* 把"光敏接在 VCC 侧"的码值翻转到 GND 侧的等效码值。
 * 两电阻上的电压和恒为 VCC，所以两个码值互补：n + n' = 4095。 */
static uint16_t adc_normalize(uint16_t adc, bool on_low_side) {
    return on_low_side ? adc : (uint16_t) (APP_LDR_ADC_FULL_SCALE - adc);
}

/* 一次遍历同时算出 pct 和 lux10，两条曲线共用同一个区间查找 */
static void ldr_interpolate(uint16_t n, uint32_t* out_pct, uint32_t* out_lux10) {
    if (n >= s_ldr_tab[0].adc) {
        /* 比全黑还黑 */
        *out_pct = s_ldr_tab[0].pct;
        *out_lux10 = s_ldr_tab[0].lux10;
        return;
    }
    if (n <= s_ldr_tab[LDR_TAB_N - 1u].adc) {
        /* 比表的量程上限还亮 */
        *out_pct = s_ldr_tab[LDR_TAB_N - 1u].pct;
        *out_lux10 = s_ldr_tab[LDR_TAB_N - 1u].lux10;
        return;
    }

    for (uint32_t i = 1; i < LDR_TAB_N; i++) {
        if (n >= s_ldr_tab[i].adc) {
            const AppLdrPoint* hi = &s_ldr_tab[i - 1u]; /* 更暗：adc 大、pct 小 */
            const AppLdrPoint* lo = &s_ldr_tab[i];      /* 更亮：adc 小、pct 大 */

            const int32_t den = (int32_t) hi->adc - (int32_t) lo->adc;
            const int32_t num = (int32_t) hi->adc - (int32_t) n; /* 0 ~ den */

            *out_pct = (uint32_t) ((int32_t) lo->pct
                + (den - num) * ((int32_t) hi->pct - (int32_t) lo->pct) / den);
            *out_lux10 = (uint32_t) ((int32_t) lo->lux10
                + (den - num) * ((int32_t) hi->lux10 - (int32_t) lo->lux10) / den);
            return;
        }
    }

    *out_pct = s_ldr_tab[LDR_TAB_N - 1u].pct;
    *out_lux10 = s_ldr_tab[LDR_TAB_N - 1u].lux10;
}

/* ==================================================================
 * 对外接口
 * ================================================================== */

uint32_t APP_Ldr_AdcToMillivolt(uint16_t adc) {
    /* mV = adc · 3300 / 4095，+4095/2 实现四舍五入 */
    return ((uint32_t) adc * APP_LDR_ADC_VREF_MV + APP_LDR_ADC_FULL_SCALE / 2u)
            / APP_LDR_ADC_FULL_SCALE;
}

uint32_t APP_Ldr_AdcToLdrOhm(uint16_t adc) {
    const uint16_t n = adc_normalize(adc, APP_LDR_ON_LOW_SIDE);

    /* 两端饱和：0 欧姆 / 无限大，直接返回边界值避免除零 */
    if (n == 0u) {
        return 0u;
    }
    if (n >= APP_LDR_ADC_FULL_SCALE) {
        return UINT32_MAX;
    }

    /* R_LDR = Rfix · n / (4095 − n) */
    return (uint32_t) (((uint64_t) APP_LDR_LDR_RFIX_OHM * n)
        / (APP_LDR_ADC_FULL_SCALE - n));
}

uint32_t APP_Ldr_AdcToLightPercent(uint16_t adc) {
    uint32_t pct = 0, lux10 = 0;
    ldr_interpolate(adc_normalize(adc, APP_LDR_ON_LOW_SIDE), &pct, &lux10);
    return pct;
}

uint32_t APP_Ldr_AdcToLux10(uint16_t adc) {
    uint32_t pct = 0, lux10 = 0;
    ldr_interpolate(adc_normalize(adc, APP_LDR_ON_LOW_SIDE), &pct, &lux10);
    return lux10;
}

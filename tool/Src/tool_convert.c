//
// app_convert.c —— ADC 码 → 物理量 的纯换算实现（无状态、不依赖 HAL）
//
// 只依赖 stdint / stdbool / stdio，拿到 PC 上用 gcc 也能单独编译，
// 方便先把表格算对再上板。
//

#include "../Inc/tool_convert.h"

#include <stdio.h>

/* ==================================================================
 * 一、热敏电阻 NTC：ADC 码 → 温度
 *
 *   1/T = 1/T0 + (1/B)·ln(R/R0)
 *   T0 = 298.15K(25°C)，R0 = 10kΩ，B = 3950（NTC-10K-3950 最常见）
 *   R_NTC = Rfix · n / (4095 − n)          （传感器在 GND 侧）
 *
 * 离线把上面两条算成表，运行时只做"查段 + 线性插值"，不碰 ln。
 * 表按 ADC 码从大到小排列（冷 → 热）。换 B 值 / 换 R0 就重算这张表。
 * ================================================================== */

typedef struct {
    uint16_t adc; /* ADC 码 */
    int16_t t10;  /* 温度 ×10，单位 0.1°C，-100 表示 -10.0°C */
} NtcPoint;

static const NtcPoint s_ntc_tab[] = {
    /*    ADC    温度×10 */
    {3495, -100}, /* -10.0 °C  R≈58.3k */
    {3156, 0},    /*   0.0 °C  R≈33.6k */
    {2738, 100},  /*  10.0 °C  R≈20.2k */
    {2278, 200},  /*  20.0 °C  R≈12.5k */
    {2048, 250},  /*  25.0 °C  R=10.0k */
    {1825, 300},  /*  30.0 °C  R≈8.04k */
    {1419, 400},  /*  40.0 °C  R≈5.30k */
    {1081, 500},  /*  50.0 °C  R≈3.59k */
    {815, 600},   /*  60.0 °C  R≈2.49k */
};

#define NTC_TAB_N   (sizeof(s_ntc_tab) / sizeof(s_ntc_tab[0]))

/* ==================================================================
 * 二、光敏电阻 LDR：ADC 码 → 相对照度 / lux
 *
 *   R_LDR = Rfix · n / (4095 − n)          （传感器在 GND 侧）
 *   Lux   = 10 · (R10 / R_LDR)^(1/γ)       R10 = 10kΩ，γ = 0.7 (GL5528)
 *
 * pct 定义的刻度是"每 20% 一个数量级"，所以插值相当于在对数域里插：
 *   0.1 lux → 0%，1 lux → 20%，10 lux → 40%，100 lux → 60%，
 *   1000 lux → 80%，10000 lux → 100%
 * 这样低光照段的灵敏度不会被线性映射吃掉。
 * ================================================================== */

typedef struct {
    uint16_t adc;   /* ADC 码 */
    uint32_t lux10; /* 照度 ×10（0 表示全黑） */
    uint8_t pct;    /* 相对照度百分比 0~100 */
} LdrPoint;

static const LdrPoint s_ldr_tab[] = {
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

/* ==================================================================
 * 三、公共工具
 * ================================================================== */

/* 把"传感器接在 VCC 侧"的码值翻转到 GND 侧的等效码值。
 * 两电阻上的电压和恒为 VCC，所以两个码值互补：n + n' = 4095。 */
static uint16_t adc_normalize(uint16_t adc, bool on_low_side) {
    return on_low_side ? adc : (uint16_t) (CONV_ADC_FULL_SCALE - adc);
}

/* ==================================================================
 * 四、对外接口
 * ================================================================== */

uint32_t Conv_AdcToMillivolt(uint16_t adc) {
    /* mV = adc · 3300 / 4095，+4095/2 实现四舍五入 */
    return ((uint32_t) adc * CONV_ADC_VREF_MV + CONV_ADC_FULL_SCALE / 2u)
           / CONV_ADC_FULL_SCALE;
}

uint32_t Conv_AdcToResistanceOhm(uint16_t adc, bool on_low_side) {
    const uint16_t n = adc_normalize(adc, on_low_side);

    /* 两端饱和：0 欧姆 / 无限大，直接返回边界值避免除零 */
    if (n == 0u) {
        return 0u;
    }
    if (n >= CONV_ADC_FULL_SCALE) {
        return UINT32_MAX;
    }

    /* Rs = Rfix · n / (4095 − n) */
    return (uint32_t) (((uint64_t) CONV_DIV_RFIX_OHM * n)
                       / (CONV_ADC_FULL_SCALE - n));
}

int32_t Conv_AdcToTemperature10(uint16_t adc) {
    const uint16_t n = adc_normalize(adc, CONV_NTC_ON_LOW_SIDE);

    /* 两端饱和直接夹紧，避免除零 */
    if (n >= s_ntc_tab[0].adc) {
        return s_ntc_tab[0].t10;
    }
    if (n <= s_ntc_tab[NTC_TAB_N - 1u].adc) {
        return s_ntc_tab[NTC_TAB_N - 1u].t10;
    }

    for (uint32_t i = 1; i < NTC_TAB_N; i++) {
        if (n >= s_ntc_tab[i].adc) {
            /* hi = 码值较大的点（更冷），lo = 码值较小的点（更热） */
            const NtcPoint* hi = &s_ntc_tab[i - 1u];
            const NtcPoint* lo = &s_ntc_tab[i];

            const int32_t den = (int32_t) hi->adc - (int32_t) lo->adc;
            const int32_t num = (int32_t) hi->adc - (int32_t) n; /* 0 ~ den */

            /* 从 lo 出发向上插值：n == hi->adc 时结果正好是 hi->t10 */
            return (int32_t) lo->t10
                    + (den - num) * ((int32_t) hi->t10 - (int32_t) lo->t10) / den;
        }
    }
    return s_ntc_tab[NTC_TAB_N - 1u].t10;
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
            const LdrPoint* hi = &s_ldr_tab[i - 1u]; /* 更暗：adc 大、pct 小 */
            const LdrPoint* lo = &s_ldr_tab[i];      /* 更亮：adc 小、pct 大 */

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

uint32_t Conv_AdcToLightPercent(uint16_t adc) {
    uint32_t pct = 0, lux10 = 0;
    ldr_interpolate(adc_normalize(adc, CONV_LDR_ON_LOW_SIDE), &pct, &lux10);
    return pct;
}

uint32_t Conv_AdcToLux10(uint16_t adc) {
    uint32_t pct = 0, lux10 = 0;
    ldr_interpolate(adc_normalize(adc, CONV_LDR_ON_LOW_SIDE), &pct, &lux10);
    return lux10;
}

const char* Conv_Temp10ToStr(int32_t t10, char* buf, uint32_t buf_size) {
    const int32_t magnitude = (t10 < 0) ? -t10 : t10;

    /* 不用 %f：整数部分 + 小数点 + 一位小数 */
    snprintf(buf, buf_size, "%s%ld.%ld",
             (t10 < 0) ? "-" : "",
             (long) (magnitude / 10),
             (long) (magnitude % 10));
    return buf;
}

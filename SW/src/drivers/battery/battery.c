/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : battery.c
 *  Rôle    : Mesure de la batterie
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#define VOLTAGE_DIVIDER 1U


#include "battery.h"
#include <zephyr/drivers/adc.h>
#include <errno.h>

#ifdef CONFIG_ADC_EMUL
#include <zephyr/drivers/adc/adc_emul.h>
#endif

static const struct adc_dt_spec vbat_adc =
	ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0);


int battery_init(void)
{

    if (!adc_is_ready_dt(&vbat_adc)) {

        return -ENODEV; 

    }

    int ret = adc_channel_setup_dt(&vbat_adc);

    if (ret < 0) {
	    
        return ret;
    }

    adc_channel_setup_dt(&vbat_adc);

    #ifdef CONFIG_ADC_EMUL
        adc_emul_const_value_set(vbat_adc.dev, vbat_adc.channel_id, 2500);
    #endif

    return 0;
}

int battery_read_mv(int32_t *mv)
{
    int16_t raw;
    struct adc_sequence seq = {
        .buffer = &raw,
        .buffer_size = sizeof(raw),
    };
    int ret;

    ret = adc_sequence_init_dt(&vbat_adc, &seq);
    if (ret < 0) {
        return ret;
    }

    ret = adc_read_dt(&vbat_adc, &seq);
    if (ret < 0) {
        return ret;
    }

    *mv = raw * VOLTAGE_DIVIDER;

    return adc_raw_to_millivolts_dt(&vbat_adc, mv);
}



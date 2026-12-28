/**
 * @file
 * @brief  Driver batterie
 *
 * configure le canal ADC défini dans le devicetree et convertit la mesure en millivolts,
 * avec le facteur du pont diviseur.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "driver_init.h"
#include "battery.h"
#include <zephyr/drivers/adc.h>
#include <errno.h>

#define VBAT_DIV_NUM 127
#define VBAT_DIV_DEN 27

static const struct adc_dt_spec vbat_adc = ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0);

int battery_init(void) {

    if (!adc_is_ready_dt(&vbat_adc)) {

        return -ENODEV;
    }

    int ret = adc_channel_setup_dt(&vbat_adc);

    if (ret < 0) {

        return ret;
    }

    return 0;
}

int battery_read_mv(int32_t *mv) {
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

    *mv = raw;

    ret = adc_raw_to_millivolts_dt(&vbat_adc, mv);
    if (ret < 0) {
        return ret;
    }

    *mv = *mv * VBAT_DIV_NUM / VBAT_DIV_DEN;

    return 0;
}

LEGUILY_DRIVER_DEFINE(battery, battery_init, NULL);

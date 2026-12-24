/**
 * @file
 * @brief  Constantes du protocole UART du robot LE-Guily
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef LEGUILY_PROTOCOL_H /* protection contre la double inclusion */
#define LEGUILY_PROTOCOL_H

#include <stdint.h>

#ifdef __cplusplus /* vrai seulement quand un compilateur C++ lit ce fichier */
extern "C" {
#endif

#define LEGUILY_START_OF_FRAME            0xAA
#define LEGUILY_BASE_ID                   0x00
#define LEGUILY_HEADER_SIZE               4U
#define LEGUILY_MAX_LENGTH_PAYLOAD        32U
#define LEGUILY_CRC_SIZE                  1U
#define LEGUILY_LENGTH_FRAME              (LEGUILY_MAX_LENGTH_PAYLOAD + LEGUILY_CRC_SIZE + LEGUILY_HEADER_SIZE)
#define LEGUILY_BROADCAST_ID              0xFF
#define LEGUILY_PROTOCOL_VERSION          1U
#define LEGUILY_MAX_NAME_LENGTH           16U
#define LEGUILY_HEARTBEAT_PERIOD_MS       200U
#define LEGUILY_TIMEOUT_MS                1000U
#define LEGUILY_TIMEOUT_GRANT_MS          500U
#define LEGUILY_REQUEST_PERIOD_MS         100U
#define LEGUILY_RENEW_MARGIN_MS           150U
#define LEGUILY_REQUEST_SLOW_PERIOD_MS    5000U
#define LEGUILY_PAYLOAD_SIZE_SENSOR_VALUE 5U
#define LEGUILY_PAYLOAD_SIZE_MOTION_CMD   8U
#define LEGUILY_BAUDRATE                  115200U

#define LEGUILY_PAYLOAD_SIZE_GRANT        3U
#define LEGUILY_PAYLOAD_SIZE_DENY         1U
#define LEGUILY_PAYLOAD_SIZE_REVOKE       1U
#define LEGUILY_PAYLOAD_SIZE_ROBOT_STATE  10U
#define LEGUILY_PAYLOAD_SIZE_ACTUATOR_CMD 5U
#define LEGUILY_PAYLOAD_SIZE_HEARTBEAT    0U

typedef enum leguily_type_message {

    LEGUILY_MSG_HEARTBEAT = 0x01,
    LEGUILY_MSG_SENSOR_VALUE = 0x02,
    LEGUILY_MSG_MOTION_CMD = 0x03,
    LEGUILY_MSG_ACTUATOR_CMD = 0x04,
    LEGUILY_MSG_ROBOT_STATE = 0x05,
    LEGUILY_MSG_ERROR = 0x06,
    LEGUILY_MSG_ACTION_REQUEST = 0x07,
    LEGUILY_MSG_ACTION_GRANT = 0x08,
    LEGUILY_MSG_ACTION_DENY = 0x09,
    LEGUILY_MSG_ACTION_REVOKE = 0x0A,
    LEGUILY_MSG_MODULE_INFO = 0x0B

} leguily_type_message_t;

typedef enum leguily_impact_class {

    LEGUILY_CLASS_SENSOR = 0,
    LEGUILY_CLASS_LIGHT_ACTUATOR = 1,
    LEGUILY_CLASS_MOVING_MASS = 2,
    LEGUILY_CLASS_MOTION = 3

} leguily_impact_class_t;

typedef enum leguily_reason_code {

    LEGUILY_REASON_NONE = 0x00,
    LEGUILY_REASON_TILT = 0x01,
    LEGUILY_REASON_SPEED = 0x02,
    LEGUILY_REASON_BATTERY = 0x03,
    LEGUILY_REASON_UNKNOWN_MODULE = 0x04,
    LEGUILY_REASON_POWER_OFF = 0x05

} leguily_reason_code_t;

typedef enum leguily_error_code {

    LEGUILY_ERROR_UNKNOWN_TYPE = 0x01,
    LEGUILY_ERROR_BAD_LENGTH = 0x02,
    LEGUILY_ERROR_FORBIDDEN_MESSAGE = 0x03

} leguily_error_code_t;

#ifdef __cplusplus
}
#endif

#endif /* LEGUILY_PROTOCOL_H */

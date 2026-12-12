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

#define LEGUILY_START_OF_FRAME     0xAA
#define LEGUILY_BASE_ID            0x00
#define LEGUILY_HEADER_SIZE        4U
#define LEGUILY_MAX_LENGTH_PAYLOAD 32U
#define LEGUILY_CRC_SIZE           1U
#define LEGUILY_LENGTH_FRAME       (LEGUILY_MAX_LENGTH_PAYLOAD + LEGUILY_CRC_SIZE + LEGUILY_HEADER_SIZE)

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

#ifdef __cplusplus
}
#endif

#endif /* LEGUILY_PROTOCOL_H */

/**
 * @file
 * @brief  Priorités des threads Zephyr et taille de leur pile (plus le nombre est petit, plus le thread est prioritaire).
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef PRIORITIES_H
#define PRIORITIES_H

#define PRIORITY_CONTROL        0
#define PRIORITY_SAFETY         1
#define PRIORITY_MODULE_MANAGER 2
#define PRIORITY_TELEMETRY      3
#define PRIORITY_RECORDER       4
#define PRIORITY_USER           5

#define STACK_SIZE 1024

#endif /* PRIORITIES_H */

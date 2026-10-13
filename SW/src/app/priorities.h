/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : priorities.h
 *  Rôle    : header de priorité
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#define PRIORITY_CONTROL         0
#define PRIORITY_SAFETY          1
#define PRIORITY_MODULE_MANAGER  2
#define PRIORITY_TELEMETRY       3

#define STACK_SIZE 1024
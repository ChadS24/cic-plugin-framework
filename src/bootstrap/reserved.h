/*
 * IDs reservados de packaging/flash/CFW.xml (provisionales hasta Tarea 2).
 * Mantener sincronizado con el XML; check_xml en build.py lo verifica.
 */
#ifndef CICFW_BOOTSTRAP_RESERVED_H
#define CICFW_BOOTSTRAP_RESERVED_H

#define CF_ACTION_OPEN       101u /* botón Abrir: lo atiende el bootstrap */
#define CF_MODEL_STATUS      102u /* texto de estado/fallback */
#define CF_ACTION_FIRST      110u /* raAction reservadas para el runtime */
#define CF_ACTION_COUNT      8u
#define CF_DATA_LOCATION     230u /* raDataRequestModel vehicle.location (Tarea 2) */

#endif

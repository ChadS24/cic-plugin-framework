/*
 * IDs reservados de packaging/flash/CFW.xml (provisionales hasta Tarea 2).
 * build.py (check_xml) verifica que el XML coincide con este archivo, incluida la
 * tabla CF_DATA_TYPES (id -> modelType de raDataRequestModel).
 */
#ifndef CICFW_BOOTSTRAP_RESERVED_H
#define CICFW_BOOTSTRAP_RESERVED_H

#define CF_ACTION_OPEN       101u /* botÃ³n Abrir: lo atiende el bootstrap */
#define CF_MODEL_STATUS      102u /* texto de estado/fallback */
#define CF_MODEL_APPLIST     103u /* raListModel: filas que rellena el runtime */
#define CF_STATE_APPS         10u /* hmiState Apps: su foco abre el runtime */
#define CF_EVENT_FOCUS         1u /* tipo de evento de componente: foco */
#define CF_ACTION_LIST       111u /* acción de la lista (1ª reservada tras Prueba) */
#define CF_ACTION_FIRST      110u /* raAction reservadas para el runtime */
#define CF_ACTION_COUNT      8u
#define CF_DATA_FIRST        230u /* raDataRequestModel: addDataUpdateHandler opcional */
#define CF_DATA_COUNT        14u

/*
 * CF_DATA_TYPES: id modelType [fuente]
 *   xml = usado en XML BMW extraÃ­do (PIM/TerminalUIApp/AAP); bin = solo string en HmiMain
 *   230 vehicle.location       xml
 *   231 vehicle.speed          xml
 *   232 vehicle.parkingbrake   xml
 *   233 vehicle.speedlock      xml
 *   234 vehicle.acceleration   bin
 *   235 vehicle.mileage_in_km  bin
 *   236 vehicle.tankrange      bin
 *   237 vehicle.vin            bin
 *   238 mmi.language           xml
 *   239 mmi.units              xml
 *   240 mmi.timezone           xml
 *   241 DateTime               xml
 *   242 office.messagescount   xml
 *   243 office.tts             xml
 */

#endif

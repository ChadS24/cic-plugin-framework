# Suscripciones HMI para modulos nativos

El runtime acepta CicFwDataModuleV1. Inicializar base.struct_size con sizeof(CicFwDataModuleV1), combinar las constantes CICFW_DATA_* en data_mask y devolver &descriptor.base desde cicfw_module_query. Los 14 bits corresponden en orden a los modelos 230 a 243 de CFW.xml. Solicitar solo los necesarios.

CICFW_MOD_EV_DATA_UPDATE entrega el ID y un Parcel prestado mientras el modulo esta cargado, incluso sin foco. Copiar en el callback con host->parcel_bytes y comprobar la longitud devuelta, que puede superar la capacidad de destino. No retener el puntero. Solicitar refresh si se necesita actualizar la pantalla. No hay garantia de frecuencia, repeticion del valor inicial ni disponibilidad en todas las variantes. El idioma conserva la entrega al modulo activo.

La activacion requiere el bootstrap que registra los modelos 230 a 243 y las funciones nativas post y activateDataUpdate. El runtime anterior ignora la mascara.

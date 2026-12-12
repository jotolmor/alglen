// Alglen UI - identificadores de comandos y controles (solo #define: lo usa tambien el .rc)
#pragma once

#define ID_ARCHIVO_NUEVO        1001
#define ID_ARCHIVO_ABRIR        1002
#define ID_ARCHIVO_GUARDAR      1003
#define ID_ARCHIVO_GUARDARCOMO  1004
#define ID_ARCHIVO_SALIR        1005
#define ID_ARCHIVO_CERRAR       1006   // cerrar la pestana activa
#define ID_ARCHIVO_CERRARTODAS  1007
#define ID_PESTANA_CERRAROTRAS  1008   // menu contextual de la pestana
#define ID_ARCHIVO_REABRIR      1009   // reabrir la ultima pestana cerrada (Ctrl+Mayus+T)

#define ID_EDITAR_DESHACER      1101
#define ID_EDITAR_REHACER       1102
#define ID_EDITAR_CORTAR        1103
#define ID_EDITAR_COPIAR        1104
#define ID_EDITAR_PEGAR         1105
#define ID_EDITAR_TODO          1106
#define ID_EDITAR_AUTOCOMPLETAR 1107
#define ID_EDITAR_BUSCAR        1108
#define ID_EDITAR_SIGUIENTE     1109
#define ID_EDITAR_ANTERIOR      1110
#define ID_EDITAR_REEMPLAZAR    1111

#define ID_EJECUTAR_EJECUTAR    1201
#define ID_EJECUTAR_PASO        1202
#define ID_EJECUTAR_DETENER     1203
#define ID_EJECUTAR_REINICIAR   1204

#define ID_DIAGRAMA_ACERCAR     1301
#define ID_DIAGRAMA_ALEJAR      1302
#define ID_DIAGRAMA_AJUSTAR     1303
#define ID_DIAGRAMA_PNG         1304
#define ID_DIAGRAMA_SVG         1305

#define ID_EXPORTAR_CPP         1401
#define ID_EXPORTAR_PYTHON      1402

#define ID_VER_TEMA_OSCURO      1501
#define ID_VER_RECORDAR         1502   // casilla "Recordar pestanas al salir" (v0.5)

#define ID_PESTANA_SIGUIENTE    1701
#define ID_PESTANA_ANTERIOR     1702
#define ID_PESTANA_1            1711   // 1711..1719 = Ctrl+1..Ctrl+9

#define ID_AYUDA_MANUAL         1601
#define ID_AYUDA_FRASES         1602
#define ID_AYUDA_ACERCA         1603

// Controles hijos
#define ID_CTL_EDITOR           2001
#define ID_CTL_DIAGRAMA         2002
#define ID_CTL_CONSOLA          2003
#define ID_CTL_VARIABLES        2004
#define ID_CTL_BARRA            2005
#define ID_CTL_ESTADO           2006
#define ID_CTL_PESTANAS         2007

// Controles del dialogo Buscar y reemplazar
#define ID_BUS_TEXTO            3001
#define ID_BUS_REEMPLAZO        3002
#define ID_BUS_MAYUSCULAS       3003
#define ID_BUS_PALABRA          3004
#define ID_BUS_ANTERIOR         3005
#define ID_BUS_SIGUIENTE        3006
#define ID_BUS_REEMPLAZAR       3007
#define ID_BUS_REEMPLAZAR_TODO  3008
#define ID_BUS_RESULTADO        3009

// Edicion desde el diagrama (v0.4)
#define ID_DIAG_EDITAR          1801
#define ID_DIAG_ELIMINAR        1802
#define ID_DIAG_SUBIR           1803
#define ID_DIAG_BAJAR           1804
#define ID_DIAG_COPIAR          1805
#define ID_DIAG_DESELECCIONAR   1806
#define ID_DIAG_INS_BASE        4000   // 4000 + 1000*posicion (0 antes, 1 despues, 2 dentro) + indice en la lista ofrecida

// Controles del dialogo "Editar frase"
#define ID_FRA_TEXTO            3101
#define ID_FRA_ERROR            3102
#define ID_FRA_FORZAR           3103

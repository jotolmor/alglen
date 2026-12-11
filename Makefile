# Alglen - compilar con:  mingw32-make <objetivo>   (PATH debe incluir C:\msys64\ucrt64\bin y C:\msys64\usr\bin)
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O1 -g
BIN      = build

# Fuentes de cada modulo del motor (los agentes SOLO agregan/editan lo suyo)
SRC_PARSER    = motor/lexer.cpp motor/parser.cpp motor/catalogo.cpp
SRC_INTERP    = motor/interprete.cpp
SRC_DIAGRAMA  = motor/diagrama.cpp
SRC_EXPORTAR  = motor/exportar.cpp
SRC_EDICION    = motor/edicion.cpp
SRC_MOTOR     = $(SRC_PARSER) $(SRC_INTERP) $(SRC_DIAGRAMA) $(SRC_EXPORTAR) $(SRC_EDICION)

$(BIN):
	mkdir -p $(BIN)

# --- pruebas por modulo (cada agente corre la suya sin depender de los demas) ---
prueba-contratos: | $(BIN)
	$(CXX) $(CXXFLAGS) -o $(BIN)/t_contratos.exe pruebas/principal.cpp pruebas/t_contratos.cpp
	$(BIN)/t_contratos.exe

prueba-parser: | $(BIN)
	$(CXX) $(CXXFLAGS) -o $(BIN)/t_parser.exe pruebas/principal.cpp pruebas/t_parser.cpp $(SRC_PARSER)
	$(BIN)/t_parser.exe

prueba-interprete: | $(BIN)
	$(CXX) $(CXXFLAGS) -o $(BIN)/t_interprete.exe pruebas/principal.cpp pruebas/t_interprete.cpp $(SRC_INTERP)
	$(BIN)/t_interprete.exe

prueba-diagrama: | $(BIN)
	$(CXX) $(CXXFLAGS) -o $(BIN)/t_diagrama.exe pruebas/principal.cpp pruebas/t_diagrama.cpp $(SRC_DIAGRAMA)
	$(BIN)/t_diagrama.exe

prueba-exportar: | $(BIN)
	$(CXX) $(CXXFLAGS) -o $(BIN)/t_exportar.exe pruebas/principal.cpp pruebas/t_exportar.cpp $(SRC_EXPORTAR) $(SRC_PARSER)
	$(BIN)/t_exportar.exe

prueba-edicion: | $(BIN)
	$(CXX) $(CXXFLAGS) -o $(BIN)/t_edicion.exe pruebas/principal.cpp pruebas/t_edicion.cpp $(SRC_EDICION) $(SRC_PARSER) $(SRC_DIAGRAMA)
	$(BIN)/t_edicion.exe

# --- integracion (despues de unir todo): todas las pruebas + ejemplos ---
pruebas: | $(BIN)
	$(CXX) $(CXXFLAGS) -o $(BIN)/todas.exe pruebas/principal.cpp $(wildcard pruebas/t_*.cpp) $(SRC_MOTOR)
	$(BIN)/todas.exe

# --- aplicacion ---
alglen: | $(BIN)
	windres ui/recursos.rc -O coff -o $(BIN)/recursos.o
	$(CXX) $(CXXFLAGS) -mwindows -municode -o $(BIN)/alglen.exe $(wildcard ui/*.cpp) $(SRC_MOTOR) $(BIN)/recursos.o -static -lgdiplus -lgdi32 -luser32 -lcomdlg32 -lcomctl32 -lshell32 -lole32

.PHONY: prueba-contratos prueba-parser prueba-interprete prueba-diagrama prueba-exportar prueba-edicion pruebas alglen

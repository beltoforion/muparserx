/*
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
                                       Copyright (C) 2026, Ingo Berg
                                       All rights reserved.

  Redistribution and use in source and binary forms, with or without
  modification, are permitted provided that the following conditions are met:

   * Redistributions of source code must retain the above copyright notice,
     this list of conditions and the following disclaimer.
   * Redistributions in binary form must reproduce the above copyright notice,
     this list of conditions and the following disclaimer in the documentation
     and/or other materials provided with the distribution.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
  ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
  IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
  INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
  NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
  PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
  WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
  POSSIBILITY OF SUCH DAMAGE.
*/
#include "muparserx/ErrorMessages.h"

namespace mup
{

//-----------------------------------------------------------------------------------------------
static constexpr ErrorMessage g_english[] = {
    {ecUNEXPECTED_OPERATOR, "Unexpected operator \"$IDENT$\" found at position $POS$."},
    {ecUNASSIGNABLE_TOKEN, "Undefined token \"$IDENT$\" found at position $POS$."},
    {ecUNEXPECTED_EOF, "Unexpected end of expression found at position $POS$."},
    {ecUNEXPECTED_COMMA, "Unexpected comma found at position $POS$."},
    {ecUNEXPECTED_VAL, "Unexpected value \"$IDENT$\" found at position $POS$."},
    {ecUNEXPECTED_VAR, "Unexpected variable \"$IDENT$\" found at position $POS$."},
    {ecUNEXPECTED_PARENS, "Unexpected parenthesis \"$IDENT$\" found at position $POS$."},
    {ecUNEXPECTED_STR, "Unexpected string token found at position $POS$."},
    {ecUNEXPECTED_CONDITIONAL, "The \"$IDENT$\" operator must be preceded by a closing bracket."},
    {ecUNEXPECTED_NEWLINE, "Unexpected newline or semicolon."},
    {ecSTRING_EXPECTED, "String function called with a non-string type of argument."},
    {ecVAL_EXPECTED, "Numerical function called with a non-value type of argument."},
    {ecMISSING_PARENS, "Missing parenthesis."},
    {ecMISSING_ELSE_CLAUSE, "If-then-else operator is missing an else clause."},
    {ecMISPLACED_COLON, "Misplaced colon at position $POS$."},
    {ecUNEXPECTED_FUN, "Unexpected function \"$IDENT$\" found at position $POS$."},
    {ecUNTERMINATED_STRING, "Unterminated string starting at position $POS$."},
    {ecTOO_MANY_PARAMS, "Too many parameters passed to function \"$IDENT$\"."},
    {ecTOO_FEW_PARAMS, "Too few parameters passed to function \"$IDENT$\"."},
    {ecTYPE_CONFLICT, "Value \"$IDENT$\" is of type '$TYPE1$'. There is no implicit conversion to type '$TYPE2$'."},
    {ecTYPE_CONFLICT_FUN,
     "Argument $ARG$ of function/operator \"$IDENT$\" is of type '$TYPE1$' whereas type '$TYPE2$' was expected."},
    {ecTYPE_CONFLICT_IDX,
     "Index to \"$IDENT$\" must be a non-negative integer value. '$TYPE1$' is not an acceptable type."},
    {ecINVALID_TYPE, "Invalid argument type."},
    {ecINVALID_TYPECAST, "Value type conversion from type '$TYPE1$' to '$TYPE2$' is not supported!"},
    {ecARRAY_SIZE_MISMATCH, "Array size mismatch."},
    {ecNOT_AN_ARRAY, "Using the index operator on the scalar variable \"$IDENT$\" is not allowed."},
    {ecUNEXPECTED_SQR_BRACKET, "Unexpected \"[]\"."},
    {ecUNEXPECTED_CURLY_BRACKET, "Unexpected \"{}\"."},
    {ecINVALID_NAME, "Invalid function, variable or constant name."},
    {ecBUILTIN_OVERLOAD, "Binary operator identifier conflicts with a built-in operator."},
    {ecINVALID_FUN_PTR, "Invalid pointer to callback function."},
    {ecINVALID_VAR_PTR, "Invalid pointer to variable."},
    {ecINVALID_PARAMETER, "Parameter $ARG$ of function \"$IDENT$\" is invalid."},
    {ecINVALID_NUMBER_OF_PARAMETERS, "Invalid number of function arguments."},
    {ecNAME_CONFLICT, "Name conflict."},
    {ecOPT_PRI, "Invalid value for operator priority (must be greater or equal to zero)."},
    {ecASSIGNMENT_TO_VALUE, "Assignment operator \"$IDENT$\" can't be used in this context."},
    {ecDOMAIN_ERROR, "The value passed as argument to function/operator \"$IDENT$\" is not part of its domain."},
    {ecDIV_BY_ZERO, "Division by zero occurred."},
    {ecGENERIC, "Parser error."},
    {ecINDEX_OUT_OF_BOUNDS, "Index to variable \"$IDENT$\" is out of bounds."},
    {ecINDEX_DIMENSION, "Index operator dimension error."},
    {ecMISSING_SQR_BRACKET, "Missing \"]\"."},
    {ecMISSING_CURLY_BRACKET, "Missing \"}\"."},
    {ecEVAL, "Can't evaluate function/operator \"$IDENT$\": $HINT$"},
    {ecOVERFLOW, "Possible arithmetic overflow occurred in function/operator \"$IDENT$\"."},
    {ecMATRIX_DIMENSION_MISMATCH, "Matrix dimension error."},
    {ecUNKNOWN_ESCAPE_SEQUENCE, "Unknown escape sequence."},
    {ecVARIABLE_DEFINED, "Variable \"$IDENT$\" is already defined."},
    {ecCONSTANT_DEFINED, "Constant \"$IDENT$\" is already defined."},
    {ecFUNOPRT_DEFINED, "Function/operator \"$IDENT$\" is already defined."},
    {ecINTERNAL_ERROR, "Internal error."},
    {ecMULTI_ASSIGN, "The right-hand side of \"[...]=\" must be a function call returning enough values."},
    {ecSINGULAR_MATRIX, "The matrix is singular or close to singular."},
    {ecSTRING_NO_NUMBER, "The string is not a number."},
    {ecFORMAT_WIDTH, "Width and precision are limited to 999."},
    {ecFORMAT_CONVERSION, "Invalid conversion in the format string."},
    {ecFORMAT_TOO_FEW_VALUES, "There are more conversions than values."},
    {ecFORMAT_TOO_MANY_VALUES, "There are more values than conversions."},
    {ecBINARY_OVERFLOW, "Binary to integer conversion error (overflow)."},
    {ecMATRIX_TOO_LARGE, "The matrix is too large."},
    {ecEXPRESSION_TOO_LONG, "Expression longer than $ARG$ bytes!"},
    {ecNOT_PRINTABLE, "Non-printable characters found in expression!"},
    {ecINVALID_INDEX_BASE, "The first index must be either 0 or 1."},
    {ecVARIABLE_WITHOUT_VALUE, "Variable \"$IDENT$\" has no value."},
    {ecBACKEND_UNSUPPORTED, "The backend does not support this expression$HINT$."},
    {ecGPU_DRIVER, "GPU driver error ($IDENT$)."},
    {ecGPU_COMPILER, "Compilation for the GPU failed ($IDENT$)."},
    {ecGPU_ARCH, "The compiler does not support this GPU."},
    {ecEMPTY_PROGRAM, "The program is empty."},
    {ecCOLUMN_COUNT, "Wrong number of input columns."},
    {ecUNKNOWN_COLUMN, "Unknown column '$IDENT$'."},
    {ecDUPLICATE_COLUMN, "Duplicate column '$IDENT$'."},
    {ecCOLUMN_SIZE, "Wrong length of column '$IDENT$'."},
    {ecGPU_TOO_LARGE, "The batch is too large."},
    {ecBACKEND_BATCH_ONLY, "The backend calculates only batches, this was a single point."},
    {ecBACKEND_NO_NUMBER, "A variable or an intermediate result is not a real number."},
    {ecBACKEND_NO_OPTIMIZER, "The optimizer is turned off."},
    {ecOUT_OF_MEMORY, "Out of memory."},
};

static_assert(IsComplete(g_english));

//-----------------------------------------------------------------------------------------------
static constexpr ErrorMessage g_german[] = {
    {ecUNEXPECTED_OPERATOR, "Unerwarteter Operator \"$IDENT$\" an Position $POS$."},
    {ecUNASSIGNABLE_TOKEN, "Unbekanntes Token \"$IDENT$\" an Position $POS$ gefunden."},
    {ecUNEXPECTED_EOF, "Unerwartetes Formelende an Position $POS$."},
    {ecUNEXPECTED_COMMA, "Unerwartetes Komma an Position $POS$."},
    {ecUNEXPECTED_VAL, "Unerwarteter Wert \"$IDENT$\" an Position $POS$ gefunden."},
    {ecUNEXPECTED_VAR, "Unerwartete Variable \"$IDENT$\" an Position $POS$ gefunden."},
    {ecUNEXPECTED_PARENS, "Unerwartete Klammer \"$IDENT$\" an Position $POS$ gefunden."},
    {ecUNEXPECTED_STR, "Unerwarteter Text an Position $POS$ gefunden."},
    {ecUNEXPECTED_CONDITIONAL, "Der Operator \"$IDENT$\" muss stets auf eine schließende Klammer folgen."},
    {ecUNEXPECTED_NEWLINE, "Unerwarteter Zeilenumbruch oder unerwartetes Semikolon."},
    {ecSTRING_EXPECTED, "Es wurde eine Zeichenkette als Funktionseingabewert erwartet."},
    {ecVAL_EXPECTED, "Numerische Funktionen können nicht mit nichtnumerischen Parametern aufgerufen werden."},
    {ecMISSING_PARENS, "Fehlende Klammer."},
    {ecMISSING_ELSE_CLAUSE, "\"If-then-else\"-Operator ohne \"else\"-Zweig verwendet."},
    {ecMISPLACED_COLON, "Doppelpunkt an unerwarteter Position $POS$ gefunden."},
    {ecUNEXPECTED_FUN, "Unerwartete Funktion \"$IDENT$\" an Position $POS$ gefunden."},
    {ecUNTERMINATED_STRING, "Die Zeichenkette an Position $POS$ wird nicht beendet."},
    {ecTOO_MANY_PARAMS, "Der Funktion \"$IDENT$\" wurden zu viele Argumente übergeben."},
    {ecTOO_FEW_PARAMS, "Der Funktion \"$IDENT$\" wurden nicht genug Argumente übergeben."},
    {ecTYPE_CONFLICT, "Der Wert \"$IDENT$\" ist vom Typ '$TYPE1$' und es gibt keine passende Typkonversion in den "
                      "erwarteten Typ '$TYPE2$'."},
    {ecTYPE_CONFLICT_FUN, "Das Argument $ARG$ der Funktion oder des Operators \"$IDENT$\" ist vom Typ '$TYPE1$', "
                          "erwartet wurde Typ '$TYPE2$'."},
    {ecTYPE_CONFLICT_IDX, "Der Index der Variable \"$IDENT$\" muss eine nicht negative ganze Zahl sein. Der übergebene "
                          "Indexwert ist vom Typ '$TYPE1$'."},
    {ecINVALID_TYPE, "Ungültiger Funktionsargumenttyp."},
    {ecINVALID_TYPECAST, "Umwandlungen vom Typ '$TYPE1$' in den Typ '$TYPE2$' werden nicht unterstützt!"},
    {ecARRAY_SIZE_MISMATCH, "Feldgrößen stimmen nicht überein."},
    {ecNOT_AN_ARRAY, "Der Indexoperator kann nicht auf die Skalarvariable \"$IDENT$\" angewandt werden."},
    {ecUNEXPECTED_SQR_BRACKET, "Eckige Klammern sind an dieser Position nicht erlaubt."},
    {ecUNEXPECTED_CURLY_BRACKET, "Geschweifte Klammern sind an dieser Position nicht erlaubt."},
    {ecINVALID_NAME, "Ungültiger Funktions-, Variablen- oder Konstantenbezeichner."},
    {ecBUILTIN_OVERLOAD,
     "Die Überladung für diesen Binäroperator steht im Widerspruch zu intern vorhandenen Operatoren."},
    {ecINVALID_FUN_PTR, "Ungültiger Zeiger auf eine Callback-Funktion."},
    {ecINVALID_VAR_PTR, "Ungültiger Variablenzeiger."},
    {ecINVALID_PARAMETER, "Der Parameter $ARG$ der Funktion \"$IDENT$\" ist ungültig."},
    {ecINVALID_NUMBER_OF_PARAMETERS, "Unzulässige Anzahl an Funktionsparametern."},
    {ecNAME_CONFLICT, "Namenskonflikt."},
    {ecOPT_PRI, "Ungültige Operatorpriorität (muss größer oder gleich null sein)."},
    {ecASSIGNMENT_TO_VALUE, "Der Zuweisungsoperator \"$IDENT$\" kann in diesem Zusammenhang nicht verwendet werden."},
    {ecDOMAIN_ERROR, "Der Parameter der Funktion \"$IDENT$\" hat einen Wert, der nicht Teil des Definitionsbereiches "
                     "der Funktion ist."},
    {ecDIV_BY_ZERO, "Division durch null."},
    {ecGENERIC, "Allgemeiner Parserfehler."},
    {ecINDEX_OUT_OF_BOUNDS, "Indexüberschreitung bei Variablenzugriff auf \"$IDENT$\"."},
    {ecINDEX_DIMENSION, "Der Index hat die falsche Anzahl an Dimensionen."},
    {ecMISSING_SQR_BRACKET, "Fehlendes \"]\"."},
    {ecMISSING_CURLY_BRACKET, "Fehlendes \"}\"."},
    {ecEVAL, "Die Funktion bzw. der Operator \"$IDENT$\" kann nicht berechnet werden: $HINT$"},
    {ecOVERFLOW, "Ein arithmetischer Überlauf wurde in Funktion/Operator \"$IDENT$\" entdeckt."},
    {ecMATRIX_DIMENSION_MISMATCH,
     "Die Matrixdimensionen stimmen nicht überein, die Operation \"$IDENT$\" kann nicht ausgeführt werden."},
    {ecUNKNOWN_ESCAPE_SEQUENCE, "Unbekannte Escape-Sequenz."},
    {ecVARIABLE_DEFINED, "Die Variable \"$IDENT$\" ist bereits definiert."},
    {ecCONSTANT_DEFINED, "Die Konstante \"$IDENT$\" ist bereits definiert."},
    {ecFUNOPRT_DEFINED, "Ein Element mit der Bezeichnung \"$IDENT$\" ist bereits definiert."},
    {ecINTERNAL_ERROR, "Interner Fehler."},
    {ecMULTI_ASSIGN, "Rechts von \"[...]=\" muss ein Funktionsaufruf stehen, der genug Werte liefert."},
    {ecSINGULAR_MATRIX, "Die Matrix ist singulär oder fast singulär."},
    {ecSTRING_NO_NUMBER, "Die Zeichenkette ist keine Zahl."},
    {ecFORMAT_WIDTH, "Breite und Genauigkeit sind auf 999 begrenzt."},
    {ecFORMAT_CONVERSION, "Ungültige Formatanweisung in der Zeichenkette."},
    {ecFORMAT_TOO_FEW_VALUES, "Es gibt mehr Formatanweisungen als Werte."},
    {ecFORMAT_TOO_MANY_VALUES, "Es gibt mehr Werte als Formatanweisungen."},
    {ecBINARY_OVERFLOW, "Die Binärzahl ist zu groß."},
    {ecMATRIX_TOO_LARGE, "Die Matrix ist zu groß."},
    {ecEXPRESSION_TOO_LONG, "Die Formel ist länger als $ARG$ Bytes."},
    {ecNOT_PRINTABLE, "Die Formel enthält keine druckbaren Zeichen."},
    {ecINVALID_INDEX_BASE, "Der erste Index muss 0 oder 1 sein."},
    {ecVARIABLE_WITHOUT_VALUE, "Die Variable \"$IDENT$\" hat keinen Wert."},
    {ecBACKEND_UNSUPPORTED, "Das Backend unterstützt diesen Ausdruck nicht$HINT$."},
    {ecGPU_DRIVER, "Fehler des GPU-Treibers ($IDENT$)."},
    {ecGPU_COMPILER, "Kompilierung für die GPU fehlgeschlagen ($IDENT$)."},
    {ecGPU_ARCH, "Der Compiler unterstützt diese GPU nicht."},
    {ecEMPTY_PROGRAM, "Das Programm ist leer."},
    {ecCOLUMN_COUNT, "Falsche Anzahl an Eingabespalten."},
    {ecUNKNOWN_COLUMN, "Unbekannte Spalte '$IDENT$'."},
    {ecDUPLICATE_COLUMN, "Doppelte Spalte '$IDENT$'."},
    {ecCOLUMN_SIZE, "Falsche Länge der Spalte '$IDENT$'."},
    {ecGPU_TOO_LARGE, "Der Stapel ist zu groß."},
    {ecBACKEND_BATCH_ONLY, "Das Backend berechnet nur Stapel, dies war ein einzelner Punkt."},
    {ecBACKEND_NO_NUMBER, "Eine Variable oder ein Zwischenergebnis ist keine reelle Zahl."},
    {ecBACKEND_NO_OPTIMIZER, "Die Optimierung ist ausgeschaltet."},
    {ecOUT_OF_MEMORY, "Nicht genug Speicher."},
};

static_assert(IsComplete(g_german));

//-----------------------------------------------------------------------------------------------
static constexpr ErrorMessage g_spanish[] = {
    {ecUNEXPECTED_OPERATOR, "Operador inesperado \"$IDENT$\" en la posición $POS$."},
    {ecUNASSIGNABLE_TOKEN, "Símbolo desconocido \"$IDENT$\" en la posición $POS$."},
    {ecUNEXPECTED_EOF, "Fin inesperado de la expresión en la posición $POS$."},
    {ecUNEXPECTED_COMMA, "Coma inesperada en la posición $POS$."},
    {ecUNEXPECTED_VAL, "Valor inesperado \"$IDENT$\" en la posición $POS$."},
    {ecUNEXPECTED_VAR, "Variable inesperada \"$IDENT$\" en la posición $POS$."},
    {ecUNEXPECTED_PARENS, "Paréntesis inesperado \"$IDENT$\" en la posición $POS$."},
    {ecUNEXPECTED_STR, "Cadena de texto inesperada en la posición $POS$."},
    {ecUNEXPECTED_CONDITIONAL, "El operador \"$IDENT$\" debe ir precedido de un paréntesis de cierre."},
    {ecUNEXPECTED_NEWLINE, "Salto de línea o punto y coma inesperado."},
    {ecSTRING_EXPECTED, "Se esperaba una cadena de texto como argumento de la función."},
    {ecVAL_EXPECTED, "Las funciones numéricas no admiten argumentos no numéricos."},
    {ecMISSING_PARENS, "Falta un paréntesis."},
    {ecMISSING_ELSE_CLAUSE, "Al operador \"if-then-else\" le falta la rama \"else\"."},
    {ecMISPLACED_COLON, "Dos puntos mal colocados en la posición $POS$."},
    {ecUNEXPECTED_FUN, "Función inesperada \"$IDENT$\" en la posición $POS$."},
    {ecUNTERMINATED_STRING, "La cadena de texto que empieza en la posición $POS$ no está cerrada."},
    {ecTOO_MANY_PARAMS, "Demasiados argumentos para la función \"$IDENT$\"."},
    {ecTOO_FEW_PARAMS, "Faltan argumentos para la función \"$IDENT$\"."},
    {ecTYPE_CONFLICT,
     "El valor \"$IDENT$\" es de tipo '$TYPE1$'. No existe una conversión implícita al tipo '$TYPE2$'."},
    {ecTYPE_CONFLICT_FUN, "El argumento $ARG$ de la función o del operador \"$IDENT$\" es de tipo '$TYPE1$', pero se "
                          "esperaba el tipo '$TYPE2$'."},
    {ecTYPE_CONFLICT_IDX,
     "El índice de \"$IDENT$\" debe ser un número entero no negativo. El tipo '$TYPE1$' no es válido."},
    {ecINVALID_TYPE, "Tipo de argumento no válido."},
    {ecINVALID_TYPECAST, "No se admite la conversión del tipo '$TYPE1$' al tipo '$TYPE2$'."},
    {ecARRAY_SIZE_MISMATCH, "Los tamaños de las matrices no coinciden."},
    {ecNOT_AN_ARRAY, "El operador de índice no se puede aplicar a la variable escalar \"$IDENT$\"."},
    {ecUNEXPECTED_SQR_BRACKET, "Uso inesperado de \"[]\"."},
    {ecUNEXPECTED_CURLY_BRACKET, "Uso inesperado de \"{}\"."},
    {ecINVALID_NAME, "Nombre de función, variable o constante no válido."},
    {ecBUILTIN_OVERLOAD, "El identificador del operador binario entra en conflicto con un operador integrado."},
    {ecINVALID_FUN_PTR, "Puntero no válido a una función de devolución de llamada."},
    {ecINVALID_VAR_PTR, "Puntero no válido a una variable."},
    {ecINVALID_PARAMETER, "El parámetro $ARG$ de la función \"$IDENT$\" no es válido."},
    {ecINVALID_NUMBER_OF_PARAMETERS, "Número de argumentos de función no válido."},
    {ecNAME_CONFLICT, "Conflicto de nombres."},
    {ecOPT_PRI, "Prioridad de operador no válida (debe ser mayor o igual que cero)."},
    {ecASSIGNMENT_TO_VALUE, "El operador de asignación \"$IDENT$\" no se puede usar en este contexto."},
    {ecDOMAIN_ERROR, "El argumento de la función o del operador \"$IDENT$\" está fuera de su dominio."},
    {ecDIV_BY_ZERO, "División por cero."},
    {ecGENERIC, "Error del analizador."},
    {ecINDEX_OUT_OF_BOUNDS, "El índice de la variable \"$IDENT$\" está fuera de los límites."},
    {ecINDEX_DIMENSION, "El índice tiene un número incorrecto de dimensiones."},
    {ecMISSING_SQR_BRACKET, "Falta \"]\"."},
    {ecMISSING_CURLY_BRACKET, "Falta \"}\"."},
    {ecEVAL, "No se puede evaluar la función o el operador \"$IDENT$\": $HINT$"},
    {ecOVERFLOW, "Posible desbordamiento aritmético en la función o el operador \"$IDENT$\"."},
    {ecMATRIX_DIMENSION_MISMATCH, "Las dimensiones de las matrices no coinciden."},
    {ecUNKNOWN_ESCAPE_SEQUENCE, "Secuencia de escape desconocida."},
    {ecVARIABLE_DEFINED, "La variable \"$IDENT$\" ya está definida."},
    {ecCONSTANT_DEFINED, "La constante \"$IDENT$\" ya está definida."},
    {ecFUNOPRT_DEFINED, "La función o el operador \"$IDENT$\" ya está definido."},
    {ecINTERNAL_ERROR, "Error interno."},
    {ecMULTI_ASSIGN,
     "A la derecha de \"[...]=\" debe haber una llamada a una función que devuelva suficientes valores."},
    {ecSINGULAR_MATRIX, "La matriz es singular o casi singular."},
    {ecSTRING_NO_NUMBER, "La cadena de texto no es un número."},
    {ecFORMAT_WIDTH, "El ancho y la precisión están limitados a 999."},
    {ecFORMAT_CONVERSION, "Especificador de conversión no válido en la cadena de formato."},
    {ecFORMAT_TOO_FEW_VALUES, "Hay más especificadores de conversión que valores."},
    {ecFORMAT_TOO_MANY_VALUES, "Hay más valores que especificadores de conversión."},
    {ecBINARY_OVERFLOW, "El número binario es demasiado grande."},
    {ecMATRIX_TOO_LARGE, "La matriz es demasiado grande."},
    {ecEXPRESSION_TOO_LONG, "La expresión es demasiado larga (máximo $ARG$ bytes)."},
    {ecNOT_PRINTABLE, "La expresión no contiene caracteres imprimibles."},
    {ecINVALID_INDEX_BASE, "El primer índice debe ser 0 o 1."},
    {ecVARIABLE_WITHOUT_VALUE, "La variable \"$IDENT$\" no tiene valor."},
    {ecBACKEND_UNSUPPORTED, "El backend no admite esta expresión$HINT$."},
    {ecGPU_DRIVER, "Error del controlador de la GPU ($IDENT$)."},
    {ecGPU_COMPILER, "La compilación para la GPU falló ($IDENT$)."},
    {ecGPU_ARCH, "El compilador no admite esta GPU."},
    {ecEMPTY_PROGRAM, "El programa está vacío."},
    {ecCOLUMN_COUNT, "Número incorrecto de columnas de entrada."},
    {ecUNKNOWN_COLUMN, "Columna desconocida '$IDENT$'."},
    {ecDUPLICATE_COLUMN, "Columna duplicada '$IDENT$'."},
    {ecCOLUMN_SIZE, "Longitud incorrecta de la columna '$IDENT$'."},
    {ecGPU_TOO_LARGE, "El lote es demasiado grande."},
    {ecBACKEND_BATCH_ONLY, "El backend solo calcula lotes, este era un único punto."},
    {ecBACKEND_NO_NUMBER, "Una variable o un resultado intermedio no es un número real."},
    {ecBACKEND_NO_OPTIMIZER, "El optimizador está desactivado."},
    {ecOUT_OF_MEMORY, "Memoria insuficiente."},
};

static_assert(IsComplete(g_spanish));

//-----------------------------------------------------------------------------------------------
std::span<const ErrorMessage> messagesEnglish() { return g_english; }

//-----------------------------------------------------------------------------------------------
std::span<const ErrorMessage> messagesGerman() { return g_german; }

//-----------------------------------------------------------------------------------------------
std::span<const ErrorMessage> messagesSpanish() { return g_spanish; }

} // namespace mup

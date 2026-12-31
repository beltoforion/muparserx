#include "muparserx/ParserMessageProvider.h"
#include <cassert>
#include "muparserx/Error.h"


MUP_NAMESPACE_START

  //-------------------------------------------------------------------------------------------------
  //
  // class ParserMessageProviderBase - Base class for message providers
  //
  //-------------------------------------------------------------------------------------------------

  ParserMessageProviderBase::ParserMessageProviderBase()
  {}

  //-----------------------------------------------------------------------------------------------
  ParserMessageProviderBase::~ParserMessageProviderBase()
  {}

  //-----------------------------------------------------------------------------------------------
  void ParserMessageProviderBase::Init()
  {
    InitErrorMessages();
    for (int i=0; i<(int)ecCOUNT; ++i)
    {
      if (GetErrorMsg((EErrorCodes)i).empty())
        throw std::runtime_error("Incomplete translation (at least one error code missing)");
    }
  }

  //---------------------------------------------------------------------------------------------
  std::string ParserMessageProviderBase::GetErrorMsg(EErrorCodes eError) const
  {
    auto item = m_vErrMsg.find(eError);
    return item != m_vErrMsg.end() ? item->second : std::string();
  }

  //-----------------------------------------------------------------------------------------------
  //
  // class ParserMessageProviderEnglish - English Parser Messages (default)
  //
  //-----------------------------------------------------------------------------------------------

  ParserMessageProviderEnglish::ParserMessageProviderEnglish()
    :ParserMessageProviderBase()
  {}

  //-----------------------------------------------------------------------------------------------
  void ParserMessageProviderEnglish::InitErrorMessages()
  {
    m_vErrMsg[ecUNASSIGNABLE_TOKEN]       = "Undefined token \"$IDENT$\" found at position $POS$.";
    m_vErrMsg[ecINTERNAL_ERROR]           = "Internal error.";
    m_vErrMsg[ecUNKNOWN_ESCAPE_SEQUENCE]  = "Unknown escape sequence.";
    m_vErrMsg[ecINVALID_NAME]             = "Invalid function, variable or constant name.";
    m_vErrMsg[ecINVALID_FUN_PTR]          = "Invalid pointer to callback function.";
    m_vErrMsg[ecINVALID_VAR_PTR]          = "Invalid pointer to variable.";
    m_vErrMsg[ecUNEXPECTED_OPERATOR]      = "Unexpected operator \"$IDENT$\" found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_EOF]           = "Unexpected end of expression found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_COMMA]         = "Unexpected comma found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_PARENS]        = "Unexpected parenthesis \"$IDENT$\" found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_FUN]           = "Unexpected function \"$IDENT$\" found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_VAL]           = "Unexpected value \"$IDENT$\" found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_VAR]           = "Unexpected variable \"$IDENT$\" found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_STR]           = "Unexpected string token found at position $POS$.";
    m_vErrMsg[ecUNEXPECTED_CONDITIONAL]   = "The \"$IDENT$\" operator must be preceded by a closing bracket.";
    m_vErrMsg[ecUNEXPECTED_NEWLINE]       = "Unexpected newline.";
    m_vErrMsg[ecMISSING_PARENS]           = "Missing parenthesis.";
    m_vErrMsg[ecMISSING_ELSE_CLAUSE]      = "If-then-else operator is missing an else clause.";
    m_vErrMsg[ecMISPLACED_COLON]          = "Misplaced colon at position $POS$.";
    m_vErrMsg[ecTOO_MANY_PARAMS]          = "Too many parameters passed to function \"$IDENT$\".";
    m_vErrMsg[ecTOO_FEW_PARAMS]           = "Too few parameters passed to function \"$IDENT$\".";
    m_vErrMsg[ecDIV_BY_ZERO]              = "Division by zero occurred.";
    m_vErrMsg[ecDOMAIN_ERROR]             = "The value passed as argument to function/operator \"$IDENT$\" is not part of its domain.";
    m_vErrMsg[ecNAME_CONFLICT]            = "Name conflict.";
    m_vErrMsg[ecOPT_PRI]                  = "Invalid value for operator priority (must be greater or equal to zero).";
    m_vErrMsg[ecBUILTIN_OVERLOAD]         = "Binary operator identifier conflicts with a built in operator.";
    m_vErrMsg[ecUNTERMINATED_STRING]      = "Unterminated string starting at position $POS$.";
    m_vErrMsg[ecSTRING_EXPECTED]          = "String function called with a non string type of argument.";
    m_vErrMsg[ecVAL_EXPECTED]             = "Numerical function called with a non value type of argument.";
    m_vErrMsg[ecTYPE_CONFLICT]            = "Value \"$IDENT$\" is of type '$TYPE1$'. There is no implicit conversion to type '$TYPE2$'.";
    m_vErrMsg[ecTYPE_CONFLICT_FUN]        = "Argument $ARG$ of function/operator \"$IDENT$\" is of type '$TYPE1$' whereas type '$TYPE2$' was expected.";
    m_vErrMsg[ecTYPE_CONFLICT_IDX]        = "Index to \"$IDENT$\" must be a positive integer value. '$TYPE1$' is not an acceptable type.";
    m_vErrMsg[ecGENERIC]                  = "Parser error.";
    m_vErrMsg[ecINVALID_TYPE]             = "Invalid argument type.";
    m_vErrMsg[ecINVALID_TYPECAST]         = "Value type conversion from type '$TYPE1$' to '$TYPE2$' is not supported!";
    m_vErrMsg[ecARRAY_SIZE_MISMATCH]      = "Array size mismatch.";
    m_vErrMsg[ecNOT_AN_ARRAY]             = "Using the index operator on the scalar variable \"$IDENT$\" is not allowed.";
    m_vErrMsg[ecUNEXPECTED_SQR_BRACKET]   = "Unexpected \"[]\".";
	m_vErrMsg[ecUNEXPECTED_CURLY_BRACKET] = "Unexpected \"{}\".";
    m_vErrMsg[ecINDEX_OUT_OF_BOUNDS]      = "Index to variable \"$IDENT$\" is out of bounds.";
    m_vErrMsg[ecINDEX_DIMENSION]          = "Index operator dimension error.";
    m_vErrMsg[ecMISSING_SQR_BRACKET]      = "Missing \"]\".";
	m_vErrMsg[ecMISSING_CURLY_BRACKET]    = "Missing \"}\".";
    m_vErrMsg[ecASSIGNEMENT_TO_VALUE]     = "Assignment operator \"$IDENT$\" can't be used in this context.";
    m_vErrMsg[ecEVAL]                     = "Can't evaluate function/operator \"$IDENT$\": $HINT$";
    m_vErrMsg[ecINVALID_PARAMETER]        = "Parameter $ARG$ of function \"$IDENT$\" is invalid.";
    m_vErrMsg[ecINVALID_NUMBER_OF_PARAMETERS] = "Invalid number of function arguments.";
    m_vErrMsg[ecMULTI_ASSIGN]                 = "The right hand side of \"[...]=\" must be a function call returning enough values.";
    m_vErrMsg[ecEMPTY_MATRIX]             = "The result would be an empty matrix. Empty matrices are not supported.";
    m_vErrMsg[ecSINGULAR_MATRIX]          = "The matrix is singular or close to singular.";
    m_vErrMsg[ecOVERFLOW]                     = "Possible arithmetic overflow occurred in function/operator \"$IDENT$\".";
    m_vErrMsg[ecMATRIX_DIMENSION_MISMATCH]    = "Matrix dimension error.";
    m_vErrMsg[ecVARIABLE_DEFINED]             = "Variable \"$IDENT$\" is already defined.";
    m_vErrMsg[ecCONSTANT_DEFINED]             = "Constant \"$IDENT$\" is already defined.";
    m_vErrMsg[ecFUNOPRT_DEFINED]              = "Function/operator \"$IDENT$\" is already defined.";
  }


  //-------------------------------------------------------------------------------------------------
  //
  // class ParserMessageProviderGerman - German translations of Parser Messages
  //
  //-------------------------------------------------------------------------------------------------

  ParserMessageProviderGerman::ParserMessageProviderGerman()
    :ParserMessageProviderBase()
  {}

  //-----------------------------------------------------------------------------------------------
  void ParserMessageProviderGerman::InitErrorMessages()
  {
    m_vErrMsg[ecUNASSIGNABLE_TOKEN]       = "Unbekanntes Token \"$IDENT$\" an Position $POS$ gefunden.";
    m_vErrMsg[ecINTERNAL_ERROR]           = "Interner Fehler.";
    m_vErrMsg[ecUNKNOWN_ESCAPE_SEQUENCE]  = "Unbekannte Escape-Sequenz.";
    m_vErrMsg[ecINVALID_NAME]             = "Ungültiger Funktions-, Variablen- oder Konstantenbezeichner.";
    m_vErrMsg[ecINVALID_FUN_PTR]          = "Ungültiger Zeiger auf eine Callback-Funktion.";
    m_vErrMsg[ecINVALID_VAR_PTR]          = "Ungültiger Variablenzeiger.";
    m_vErrMsg[ecUNEXPECTED_OPERATOR]      = "Unerwarteter Operator \"$IDENT$\" an Position $POS$.";
    m_vErrMsg[ecUNEXPECTED_EOF]           = "Unerwartetes Formelende an Position $POS$.";
    m_vErrMsg[ecUNEXPECTED_COMMA]         = "Unerwartetes Komma an Position $POS$.";
    m_vErrMsg[ecUNEXPECTED_PARENS  ]      = "Unerwartete Klammer \"$IDENT$\" an Position $POS$ gefunden.";
    m_vErrMsg[ecUNEXPECTED_FUN]           = "Unerwartete Funktion \"$IDENT$\" an Position $POS$ gefunden.";
    m_vErrMsg[ecUNEXPECTED_VAL]           = "Unerwarteter Wert \"$IDENT$\" an Position $POS$ gefunden.";
    m_vErrMsg[ecUNEXPECTED_VAR]           = "Unerwartete Variable \"$IDENT$\" an Position $POS$ gefunden.";
    m_vErrMsg[ecUNEXPECTED_STR]           = "Unerwarteter Text an Position $POS$ gefunden.";
    m_vErrMsg[ecUNEXPECTED_CONDITIONAL]   = "Der Operator \"$IDENT$\" muss stets auf eine schließenden Klammer folgen.";
    m_vErrMsg[ecUNEXPECTED_NEWLINE]       = "Unerwarteter Zeilenumbruch.";
    m_vErrMsg[ecMISSING_PARENS]           = "Fehlende Klammer.";
    m_vErrMsg[ecMISSING_ELSE_CLAUSE]      = "\"If-then-else\" Operator ohne \"else\" Zweig verwendet.";
    m_vErrMsg[ecMISPLACED_COLON]          = "Komma an unerwarteter Position $POS$ gefunden.";
    m_vErrMsg[ecTOO_MANY_PARAMS]          = "Der Funktion \"$IDENT$\" wurden zu viele Argumente übergeben.";
    m_vErrMsg[ecTOO_FEW_PARAMS]           = "Der Funktion \"$IDENT$\" wurden nicht genug Argumente übergeben.";
    m_vErrMsg[ecDIV_BY_ZERO]              = "Division durch Null.";
    m_vErrMsg[ecDOMAIN_ERROR]             = "Der Parameter der Funktion \"$IDENT$\" hat einen Wert, der nicht Teil des Definitionsbereiches der Funktion ist.";
    m_vErrMsg[ecNAME_CONFLICT]            = "Namenskonflikt";
    m_vErrMsg[ecOPT_PRI]                  = "Ungültige Operatorpriorität (muss größer oder gleich Null sein).";
    m_vErrMsg[ecBUILTIN_OVERLOAD]         = "Die Überladung für diesen Binäroperator steht im Widerspruch zu intern vorhanden operatoren.";
    m_vErrMsg[ecUNTERMINATED_STRING]      = "Die Zeichenkette an Position $POS$ wird nicht beendet.";
    m_vErrMsg[ecSTRING_EXPECTED]          = "Es wurde eine Zeichenkette als Funktionseingabewert erwartet.";
    m_vErrMsg[ecVAL_EXPECTED]             = "Numerische Funktionen können nicht mit nichtnumerischen Parametern aufgerufen werden.";
    m_vErrMsg[ecTYPE_CONFLICT]            = "Der Wert \"$IDENT$\" ist vom Typ '$TYPE1$' und es gibt keine passende Typkonversion in den erwarteten Typ '$TYPE2$'.";
    m_vErrMsg[ecTYPE_CONFLICT_FUN]        = "Das Argument $ARG$ der Funktion oder des Operators \"$IDENT$\" ist vom Typ '$TYPE1$', erwartet wurde Typ '$TYPE2$'.";
    m_vErrMsg[ecTYPE_CONFLICT_IDX]        = "Der Index der Variable \"$IDENT$\" muss ein positiver Ganzzahlwert sein. Der übergebene Indexwert ist vom Typ '$TYPE1$'.";
    m_vErrMsg[ecGENERIC]                  = "Allgemeiner Parser Fehler.";
    m_vErrMsg[ecINVALID_TYPE]             = "Ungültiger Funktionsargumenttyp.";
    m_vErrMsg[ecINVALID_TYPECAST]         = "Umwandlungen vom Typ '$TYPE1$' in den Typ '$TYPE2$' werden nicht unterstützt!";
    m_vErrMsg[ecARRAY_SIZE_MISMATCH]      = "Feldgrößen stimmen nicht überein.";
    m_vErrMsg[ecNOT_AN_ARRAY]             = "Der Indexoperator kann nicht auf die Skalarvariable \"$IDENT$\" angewandt werden.";
    m_vErrMsg[ecUNEXPECTED_SQR_BRACKET]   = "Eckige Klammern sind an dieser Position nicht erlaubt.";
	m_vErrMsg[ecUNEXPECTED_CURLY_BRACKET] = "Geschweifte Klammern sind an dieser Position nicht erlaubt.";
    m_vErrMsg[ecINDEX_OUT_OF_BOUNDS]      = "Indexüberschreitung bei Variablenzugriff auf \"$IDENT$\".";
    m_vErrMsg[ecINDEX_DIMENSION]          = "Die Operation kann nicht auf Felder angewandt werden, deren Größe unterschiedlich ist.";
    m_vErrMsg[ecMISSING_SQR_BRACKET]      = "Fehlendes \"]\".";
	m_vErrMsg[ecMISSING_CURLY_BRACKET]    = "Fehlendes \"}\".";
    m_vErrMsg[ecASSIGNEMENT_TO_VALUE]     = "Der Zuweisungsoperator \"$IDENT$\" kann in diesem Zusammenhang nicht verwendet werden.";
    m_vErrMsg[ecEVAL]                     = "Die Funktion bzw. der Operator \"$IDENT$\" kann nicht berechnet werden: $HINT$";
    m_vErrMsg[ecINVALID_PARAMETER]        = "Der Parameter $ARG$ der Funktion \"$IDENT$\" is ungültig.";
    m_vErrMsg[ecINVALID_NUMBER_OF_PARAMETERS] = "Unzulässige Zahl an Funktionsparametern.";
    m_vErrMsg[ecMULTI_ASSIGN]                 = "Rechts von \"[...]=\" muss ein Funktionsaufruf stehen, der genug Werte liefert.";
    m_vErrMsg[ecEMPTY_MATRIX]             = "Das Ergebnis wäre eine leere Matrix. Leere Matrizen werden nicht unterstützt.";
    m_vErrMsg[ecSINGULAR_MATRIX]          = "Die Matrix ist singulär oder fast singulär.";
    m_vErrMsg[ecOVERFLOW]                     = "Ein arithmetische Überlauf wurde in Funktion/Operator \"$IDENT$\" entdeckt.";
    m_vErrMsg[ecMATRIX_DIMENSION_MISMATCH]    = "Matrixdimensionen stimmen nicht überein, Operation \"$IDENT$\" kann nicht ausgeführt werden.";
    m_vErrMsg[ecVARIABLE_DEFINED]             = "Die Variable \"$IDENT$\" is bereits definiert.";
    m_vErrMsg[ecCONSTANT_DEFINED]             = "Die Konstante \"$IDENT$\" is bereits definiert.";
    m_vErrMsg[ecFUNOPRT_DEFINED]              = "Ein Element mit der Bezeichnung \"$IDENT$\" ist bereits definiert.";
  }

MUP_NAMESPACE_END

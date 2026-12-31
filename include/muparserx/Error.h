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
#pragma once

#include <cassert>
#include <stdexcept>
#include <string>
#include <sstream>
#include <vector>
#include <memory>

#include "Types.h"
#include "ParserMessageProvider.h"


MUP_NAMESPACE_START
  
  //---------------------------------------------------------------------------------------------
  class ParserErrorMsg 
  {
  public:
    ~ParserErrorMsg();

      static const ParserMessageProviderBase& Instance();
      static void Reset(ParserMessageProviderBase *pProvider);

      std::string GetErrorMsg(EErrorCodes eError) const;

  private:

      static std::unique_ptr<ParserMessageProviderBase> m_pInstance;
      ParserErrorMsg& operator=(const ParserErrorMsg &);
      ParserErrorMsg(const ParserErrorMsg&);
      ParserErrorMsg();
  };

  //---------------------------------------------------------------------------
  /** \brief Error context class. 
    
      This struct contains the data associated with parser erros. 
  */
  struct ErrorContext
  {
    /** \brief Creates an empty ErrorContext object.
      
      All Members are initialised to an invalid state.
    */
    ErrorContext(EErrorCodes a_iErrc = ecUNDEFINED, int a_iPos = -1, std::string a_sIdent = std::string() );

    ErrorContext(EErrorCodes a_iErrc, 
                  int a_iPos, 
                  std::string a_sIdent,
                  char cType1,
                  char cType2,
                  int nArg);

    std::string Expr;  ///> The expression string.
    std::string Ident; ///> The identifier of the token that caused the error.
    std::string Hint;  ///> Additional message
    EErrorCodes Errc;  ///> The error code
    char Type1;   ///> For type conflicts only! This is the type that was actually found.
    char Type2;   ///> For type conflicts only! This is the type that was expected.
    int Arg;           ///> The number of arguments that were expected.
    int Pos;           ///> Position inside the expression where the error occured.
  };

  //---------------------------------------------------------------------------
  /** \brief Error class of the parser. 
      \author IngecMISSINGo Berg

    Part of the math parser package.
  */
  class ParserError
  {
  private:
      //------------------------------------------------------------------------------
      /** \brief Replace all ocuurences of a substring with another string. */
      void ReplaceSubString(std::string &strSource, 
                            const std::string &strFind,
                            const std::string &strReplaceWith) const;
      void ReplaceSubString(std::string &sSource,
                            const std::string &sFind,
                            int iReplaceWith) const;
      void ReplaceSubString(std::string &sSource,
                            const std::string &sFind,
                            char cReplaceWith) const;
      void Reset();

  public:
      ParserError();
      ParserError(const std::string &sMsg, EErrorCodes ec = ecUNDEFINED);
      ParserError(const ErrorContext &a_Err);
      ParserError(const ParserError &a_Obj);
      ParserError& operator=(const ParserError &a_Obj);

      const std::string& GetExpr() const;
      std::string GetMsg() const;
      int GetPos() const;
      const std::string& GetToken() const;
      EErrorCodes GetCode() const;
      ErrorContext& GetContext();

  private:
      ErrorContext m_Err;  ///< Error context data
      std::string m_sMsg;  ///< The message string with all wildcards still in place.
      const ParserMessageProviderBase &m_ErrMsg;
  };		
} // namespace mu

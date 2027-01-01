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

#include <span>
#include <string_view>

#include "Types.h"

namespace mup
{

//-----------------------------------------------------------------------------------------------
/** \brief The text of an error code.

    These placeholders are replaced: $EXPR$, $IDENT$, $POS$, $ARG$, $TYPE1$, $TYPE2$ and $HINT$
  */
struct ErrorMessage
{
    EErrorCodes code;
    std::string_view text;
};

//-----------------------------------------------------------------------------------------------
/** \brief Check if a table has exactly one text for each error code.

    Use it with your own translation: static_assert(IsComplete(myMessages));
  */
constexpr bool IsComplete(std::span<const ErrorMessage> messages)
{
    for (int i = 0; i < (int)ecCOUNT; ++i)
    {
        int nFound = 0;
        for (const ErrorMessage &message : messages)
            nFound += (int)message.code == i && !message.text.empty();

        if (nFound != 1)
            return false;
    }

    return true;
}

//-----------------------------------------------------------------------------------------------
/** \brief Tables for ParserOptions::messages */
std::span<const ErrorMessage> messagesEnglish();
std::span<const ErrorMessage> messagesGerman();
std::span<const ErrorMessage> messagesSpanish();

} // namespace mup

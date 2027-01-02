/** \file
    \brief Implementation of the unit test for muParserX.

    <pre>
                  __________                                 ____  ___
      _____  __  _\______   \_____ _______  ______ __________\   \/  /
     /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
    |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
    |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
          \/                     \/           \/     \/           \_/
    Copyright (C) 2026 Ingo Berg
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
    </pre>
    */
#pragma once

#include "muparserx/Parser.h"

#include <cassert>

namespace mup
{

class DbgSillyAdd : public IOprtBin
{
public:
    DbgSillyAdd()
        : IOprtBin("++", (int)prADD_SUB, oaLEFT)
    {}

    void Eval(ptr_val_type *stack, [[maybe_unused]] int argc, int /*nret*/) override
    {
        assert(argc == 2);
        float_type a = stack[0]->GetFloat();
        float_type b = stack[1]->GetFloat();
        Return(stack, 0, a + b);
    }

    const char *GetDesc() const override { return "internally used operator without special meaning for unit testing"; }

    IToken *Clone() const override { return new DbgSillyAdd(*this); }
};

class FunTest0 : public ICallback
{
public:
    FunTest0()
        : ICallback(cmFUNC, "test0", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override { Return(stack, 0, 0.0); }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunTest0(*this); }
}; // class FunTest0

class FunReturnFalse : public ICallback
{
public:
    FunReturnFalse()
        : ICallback(cmFUNC, "returnFalse", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override { Return(stack, 0, false); }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunReturnFalse(*this); }
}; // class FunTest0

/** \brief Returns more values than it has arguments. */
class FunTestMultiRet : public ICallback
{
public:
    FunTestMultiRet()
        : ICallback(cmFUNC, "multiret", 1, 4)
    {}

    void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override
    {
        float_type v = stack[0]->GetFloat();
        for (int i = 0; i < GetRetc(); ++i)
            Return(stack, i, v + i);
    }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunTestMultiRet(*this); }
}; // class FunTestMultiRet

/** \brief The return value refers to the content of the stack position it is written to. */
class FunTestFirst : public ICallback
{
public:
    FunTestFirst()
        : ICallback(cmFUNC, "first", 1)
    {}

    void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override { Return(stack, 0, stack[0]->At(0, 0)); }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunTestFirst(*this); }
}; // class FunTestFirst

} // namespace mup

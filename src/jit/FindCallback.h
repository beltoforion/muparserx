#pragma once

// Copyright and license terms are in LICENSE.

#include <string>

#include "muparserx/ICallback.h"
#include "muparserx/RPN.h"

namespace mup
{

/** \brief The name of the callback using a function, for telling the user what the backend does not support. */
inline std::string FindCallback(const RPN &rpn, real_fun_type pFun)
{
    for (const auto &token : rpn.GetData())
    {
        const ICallback *pCallback = token->AsICallback();
        if (pCallback && pCallback->GetRealForm().pFun == pFun)
            return pCallback->GetIdent();
    }

    return {};
}

} // namespace mup

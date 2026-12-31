#pragma once

#include <map>
#include <memory>

#include "Defines.h"
#include "Types.h"

namespace mup
{

//-----------------------------------------------------------------------------------------------
/** \brief Base class for Parser Message providing classes. */
class ParserMessageProviderBase
{
    friend class std::unique_ptr<ParserMessageProviderBase>;

public:
    ParserMessageProviderBase();
    virtual ~ParserMessageProviderBase();

    void Init();
    std::string GetErrorMsg(EErrorCodes errc) const;

private:
    // Disable CC and assignment operator for this class and derivatives
    ParserMessageProviderBase(const ParserMessageProviderBase &ref);
    ParserMessageProviderBase &operator=(const ParserMessageProviderBase &ref);

protected:
    std::map<EErrorCodes, std::string> m_vErrMsg;

    virtual void InitErrorMessages() = 0;
};

//-----------------------------------------------------------------------------------------------
/** \brief English versions of parser messages. */
class ParserMessageProviderEnglish : public ParserMessageProviderBase
{
public:
    ParserMessageProviderEnglish();

protected:
    void InitErrorMessages() override;
};

//-----------------------------------------------------------------------------------------------
/** \brief German versions of parser messages. */
class ParserMessageProviderGerman : public ParserMessageProviderBase
{
public:
    ParserMessageProviderGerman();

protected:
    void InitErrorMessages() override;
};

} // namespace mup

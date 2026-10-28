#pragma once

#include <beatrix/model/Pattern.h>

namespace beatrix
{
class Channel
{
public:
    Pattern& pattern()
    {
        return stepPattern;
    }

    [[nodiscard]] const Pattern& pattern() const
    {
        return stepPattern;
    }

    bool operator==(const Channel&) const = default;
    // #55 adds name, instrument and instrument parameters; #56 adds the mixer track

private:
    Pattern stepPattern;
};
} // namespace beatrix

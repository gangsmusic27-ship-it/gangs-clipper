#include "SoftClipCurve.h"

#include <iostream>

int main()
{
    bool passed = true;
    const auto check = [&passed] (bool condition, const char* message)
    {
        if (! condition)
        {
            std::cerr << message << '\n';
            passed = false;
        }
    };

    const auto factory = gangs::thresholdFromDb (gangs::defaultThresholdDb);
    const auto minimum = gangs::thresholdFromDb (-20.0f);
    const auto maximum = gangs::thresholdFromDb (0.0f);
    check (factory == 100.0f / 128.0f, "Factory threshold should map to step 100.");
    check (minimum == 13.0f / 128.0f, "Minimum threshold should map to step 13.");
    check (maximum == 127.0f / 128.0f, "Maximum threshold should map to step 127.");

    const auto closeTo = [] (float left, float right) { return std::abs (left - right) < 0.000001f; };
    check (closeTo (gangs::softClip (1.0f, factory), 0.919526372f), "Factory response at 0 dBFS.");
    check (closeTo (gangs::softClip (2.0f, factory), 0.999167647f), "Factory response at +6.02 dBFS.");
    check (closeTo (gangs::softClip (1.0f, minimum), 0.669483315f), "Minimum threshold at 0 dBFS.");
    check (closeTo (gangs::softClip (1.0f, maximum), 0.997125942f), "Maximum threshold at 0 dBFS.");

    for (const auto knee : { minimum, factory, maximum })
    {
        check (gangs::softClip (knee, knee) == knee, "Knee position should be continuous.");
        constexpr auto step = 0.0001f;
        const auto slope = (gangs::softClip (knee + step, knee) - knee) / step;
        check (std::abs (slope - 1.0f) < 0.01f, "Slope above the knee should approach unity.");

        auto previous = 0.0f;
        for (int i = 0; i <= 4096; ++i)
        {
            const auto input = static_cast<float> (i) / 1024.0f;
            const auto output = gangs::softClip (input, knee);
            check (output >= previous && output <= 1.0f, "Curve must be monotonic with a unit ceiling.");
            check (gangs::softClip (-input, knee) == -output, "Curve must preserve polarity symmetry.");
            if (input <= knee)
                check (input == output, "Input below the knee must pass exactly.");
            previous = output;
        }
    }

    return passed ? 0 : 1;
}

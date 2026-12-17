#pragma once

struct EmaFilter
{
    float alpha = 0.25f;
    float value = 0.0f;
    bool initialized = false;

    float update(float sample)
    {
        if (!initialized)
        {
            value = sample;
            initialized = true;
        }
        else
        {
            value = alpha * sample + (1.0f - alpha) * value;
        }
        return value;
    }
};

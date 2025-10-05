#pragma once

#include "stm32h5xx_hal.h"
#include "stm32h5xx_hal_tim.h"

#ifdef __cplusplus

enum class Color
{
    kRed,
    kGreen,
    kBlue,
    kYellow
};

class DebugLed {
public:
    DebugLed();
    ~DebugLed();
    void init(TIM_HandleTypeDef hTim);

    HAL_StatusTypeDef set_color(Color color);
    HAL_StatusTypeDef set_color(uint16_t r, uint16_t g, uint16_t b);

    HAL_StatusTypeDef action_start();
    HAL_StatusTypeDef action_stop();
    void action_toggle() {
      static bool on = false;
      if (on) {
        action_stop();
      } else {
        action_start();
      }
      on = !on;
    }

private:
    TIM_HandleTypeDef hTim_;
    // uint32_t duty_;
};
#endif // extern "C"
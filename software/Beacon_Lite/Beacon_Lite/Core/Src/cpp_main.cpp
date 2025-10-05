#include "cpp_main.h"

#include "cmsis_os2.h"

#include "syscfg.h"


// Global objects
namespace global_hardware {
is31fl3741::IS31FL3741 is31fl3741;
neopixel_4310::Neopixel4310 neopixel4310;
ano_rotary::AnoRotary ano_rotary;
ltr303als::Ltr_303als ltr303als;
DebugLed debugLed;

} // namespace global_hardware

// Live watch variables
volatile uint32_t encoder_position;
volatile uint16_t ambient_brightness;
volatile uint8_t button = 0;


void cpp_main() {

}

// Start general task for cover video demonstration
void Task_General(void *argument) {
  uint32_t col = 0;
  global_hardware::is31fl3741.init();
  global_hardware::is31fl3741.set_globalCurrent(5);
  global_hardware::is31fl3741.act_on();

  // neopixel4310
  global_hardware::neopixel4310.init();

  // debugLed
  global_hardware::debugLed.init(htim1);
  global_hardware::debugLed.set_color(Color::kBlue);

  // ltr303als
  global_hardware::ltr303als.init();
  constexpr uint16_t kThreshold = 75;

  // ano_rotary
  global_hardware::ano_rotary.init();

  uint8_t hue = 0;
  for (;;) {
    // is31fl3741
    global_hardware::is31fl3741.set_pixels_blank();
    global_hardware::is31fl3741.set_col(col, beacon_math::HslColor{hue, 255, 130});

    //neopixel4310
    global_hardware::neopixel4310.set_colorHSL(beacon_math::HslColor{hue, 255, 130});
    hue += 1;

    // ltr303als
    ambient_brightness = global_hardware::ltr303als.get_brightness();
    if (ambient_brightness > kThreshold) {
      global_hardware::debugLed.action_start();
    } 
    else {
      global_hardware::debugLed.action_stop();
    }

    // ano_rotary
    encoder_position = global_hardware::ano_rotary.get_encoderPosition();

    col++;
    if (col > 13) {col = 0;}

    button = global_hardware::ano_rotary.get_buttonState(ano_rotary::Button::kSelect);
    if (button == 0) {
      for (;;) {
        osDelay(100);
        button = global_hardware::ano_rotary.get_buttonState(ano_rotary::Button::kSelect);
        if (button == 1) {break;}
      }
    }
    osDelay(50);
  }
}

// Interrupt event flags
osEventFlagsId_t ltr303als_event_flags;
osEventFlagsId_t ano_rotary_event_flags;
osEventFlagsId_t i2c_dma_done_event_flags;
osEventFlagsId_t neopixel4310_tim_pwm_done;

void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == AMB_INT_Pin) {
    osEventFlagsSet(ltr303als_event_flags, LTR303ALS_FLAG_INT);
  }
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == ANO_INT_Pin) {
    osEventFlagsSet(ano_rotary_event_flags, ANO_ROTARY_FLAG_INT);
  }
}

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c) {
  if (hi2c->Instance == syscfg::i2c::bus::kIs31fl3741.Instance) {
    osEventFlagsSet(i2c_dma_done_event_flags, I2C_DMA_FLAG_DONE);
  }
}

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance == syscfg::neopixel_4310::kTimerNum.Instance) {
    // Need to reset duty to zero to prevent glitching.
    htim->Instance->CCR1 = 0; 
    HAL_TIM_PWM_Stop_DMA(htim, syscfg::neopixel_4310::kChannelNum);
    osEventFlagsSet(neopixel4310_tim_pwm_done, NEOPIXEL4310_TIM_PWM_DONE);
  }
}
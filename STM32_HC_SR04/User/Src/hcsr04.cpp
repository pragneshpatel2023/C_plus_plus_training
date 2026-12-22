/*
 * hcsr04.cpp
 *
 *  Created on: Dec 9, 2026
 *      Author: Pragnesh Patel
 */

#include "hcsr04.h"

HCSR04::HCSR04(pinStruct_t &echoPin, TIM_TypeDef *TIMx, uint8_t gpioAFSelTIMx)
{
    pulseWidth = 0;
    distanceCM = 0;
    //GPIO config
    GPIO_InitTypeDef GPIO_InitStruct = { 0 };
    GPIO_InitStruct.Pin = echoPin.selectedPin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = gpioAFSelTIMx;
    HAL_GPIO_Init(echoPin.port, &GPIO_InitStruct);


    //PWM Input mode config
    TIM_ClockConfigTypeDef sClockSourceConfig = { 0 };
    TIM_SlaveConfigTypeDef sSlaveConfig = { 0 };
    TIM_IC_InitTypeDef sConfigIC = { 0 };
    TIM_MasterConfigTypeDef sMasterConfig = { 0 };
    htim.Instance = TIMx;
    htim.Init.Prescaler = 99;
    htim.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim.Init.Period = 65535;
    htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim.Init.RepetitionCounter = 0;
    htim.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim);

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    HAL_TIM_ConfigClockSource(&htim, &sClockSourceConfig);

    HAL_TIM_IC_Init(&htim);

    sSlaveConfig.SlaveMode = TIM_SLAVEMODE_RESET;
    sSlaveConfig.InputTrigger = TIM_TS_TI1FP1;
    sSlaveConfig.TriggerPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
    sSlaveConfig.TriggerPrescaler = TIM_ICPSC_DIV1;
    sSlaveConfig.TriggerFilter = 0;
    HAL_TIM_SlaveConfigSynchro(&htim, &sSlaveConfig);

    sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
    sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
    sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
    sConfigIC.ICFilter = 0;
    HAL_TIM_IC_ConfigChannel(&htim, &sConfigIC, TIM_CHANNEL_1);

    sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_FALLING;
    sConfigIC.ICSelection = TIM_ICSELECTION_INDIRECTTI;
    HAL_TIM_IC_ConfigChannel(&htim, &sConfigIC, TIM_CHANNEL_2);

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    HAL_TIMEx_MasterConfigSynchronization(&htim, &sMasterConfig);

    HAL_TIM_IC_Start(&htim, TIM_CHANNEL_1);
    HAL_TIM_IC_Start(&htim, TIM_CHANNEL_2);
}

uint32_t HCSR04::GetDistance(void)
{
    const uint32_t sysClockFreq = 16000000;
    if((htim.Instance->SR & TIM_SR_CC2IF) == TIM_SR_CC2IF)
    {
        pulseWidth = htim.Instance->CCR2;
        distanceCM = (float)pulseWidth * htim.Init.Prescaler * 1000000 / (58 * sysClockFreq);
    }
    return distanceCM;
}

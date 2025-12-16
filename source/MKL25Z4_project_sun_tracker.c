#include "board.h"
#include "pin_mux.h"
#include "fsl_debug_console.h"
#include "servo.h"
#include "ldr.h"

#include "clock_config.h"
#include "fsl_uart.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define TPM_BASE        TPM2
#define PWM_FREQ_HZ    50U
#define CHANNEL_0      kTPM_Chnl_0
#define CHANNEL_1      kTPM_Chnl_1
#define SERVO_STEP     1U
#define LDR_DEAD_ZONE  0.05f

/*******************************************************************************
 * Globals
 ******************************************************************************/


static uint8_t g_servoDuty = 7U;   /* pozitie centrala */



/*******************************************************************************
 * Main
 ******************************************************************************/
int main(void)
{
    BOARD_InitPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();

    CLOCK_SetTpmClock(1U);

    PRINTF("\r\nLDR Servo Tracking (PWM based)\r\n");

    /* Initializare servo PWM */
    TPM_PWM_Init(TPM_BASE, CHANNEL_0, PWM_FREQ_HZ, g_servoDuty);

    /* Initializare LDR (ADC) */
    ADC_LDR_Init();

    while (1)
    {
        if (ADC_LDR_DataReady())
        {
            float ldr_left  = ADC_LDR_GetVoltage(LDR_0);
            float ldr_right = ADC_LDR_GetVoltage(LDR_1);

            float diff = ldr_left - ldr_right;

            if (diff > LDR_DEAD_ZONE)
            {
                /* lumina mai puternica in stanga */
                //if (g_servoDuty < TPM_PWM_DUTY_MAX)
                {
                    g_servoDuty += SERVO_STEP;
                }
            }
            else if (diff < -LDR_DEAD_ZONE)
            {
                /* lumina mai puternica in dreapta */
                //if (g_servoDuty > TPM_PWM_DUTY_MIN)
                {
                    g_servoDuty -= SERVO_STEP;
                }
            }

            TPM_PWM_UpdateDuty(TPM_BASE, CHANNEL_0, g_servoDuty);
        }
    }
}

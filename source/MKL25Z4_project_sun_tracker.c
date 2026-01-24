#include "board.h"
#include "pin_mux.h"
#include "fsl_debug_console.h"
#include "servo.h"
#include "ldr.h"
#include "systick.h"

#include "clock_config.h"
#include "fsl_uart.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define TPM_BASE        TPM2
#define PWM_FREQ_HZ     50U

/* Canale PWM pentru servo-uri - conform conexiunilor fizice */
#define CHANNEL_ELEVATIE    kTPM_Chnl_0   /* Servo elevatie (sus-jos) - PTB2 */
#define CHANNEL_AZIMUT      kTPM_Chnl_1   /* Servo azimut (stanga-dreapta) - PTB3 */

/* Parametri de control - ECHILIBRU intre lin si responsiv */
#define SERVO_STEP          1U
#define LDR_DEAD_ZONE_MV    400  /* Zona moarta - ignora zgomotul dar raspunde la schimbari mari */

/* Limite pentru servo azimut (stanga-dreapta) - gama completa */
#define AZIMUT_DUTY_MIN     2U
#define AZIMUT_DUTY_MAX     10U
#define AZIMUT_DUTY_CENTER  7U

/* Limite pentru servo elevatie (sus-jos) - gama restransa */
#define ELEVATIE_DUTY_MIN   4U
#define ELEVATIE_DUTY_MAX   10U
#define ELEVATIE_DUTY_CENTER 9U

/* Filtru de mediere - mai mare = mai lin */
#define FILTER_SIZE         8    /* Media ultimelor 8 esantioane */

/* Persistenta - cate citiri consecutive trebuie sa fie in aceeasi directie */
#define PERSISTENCE_COUNT   3    /* Redus pentru raspuns mai rapid */

/* Interval de esantionare in milisecunde */
#define SAMPLE_INTERVAL_MS  500U  /* 0.5 secunde */

/*******************************************************************************
 * Globals
 ******************************************************************************/
/* Pozitii duty cycle pentru servo-uri */
static uint8_t g_azimutDuty = AZIMUT_DUTY_CENTER;      /* pozitie centrala azimut */
static uint8_t g_elevatieDuty = ELEVATIE_DUTY_CENTER;  /* pozitie centrala elevatie */

/* Buffer pentru filtrul de mediere */
static int32_t g_filterBuffer[4][FILTER_SIZE];  /* 4 senzori x FILTER_SIZE esantioane */
static uint8_t g_filterIndex = 0;
static bool g_filterFull = false;

/* Contoare pentru persistenta directiei */
static int8_t g_azimutPersistence = 0;   /* + = stanga, - = dreapta, 0 = neutru */
static int8_t g_elevatiePersistence = 0; /* + = sus, - = jos, 0 = neutru */

/*******************************************************************************
 * Layout senzori LDR (privit din fata):
 *
 *      LDR_0 (stanga-sus)    |    LDR_3 (dreapta-sus)
 *      ----------------------+----------------------
 *      LDR_1 (stanga-jos)    |    LDR_2 (dreapta-jos)
 *
 * Azimut:  comparam (LDR_0 + LDR_1) vs (LDR_2 + LDR_3) => stanga vs dreapta
 * Elevatie: comparam (LDR_0 + LDR_3) vs (LDR_1 + LDR_2) => sus vs jos
 ******************************************************************************/

/*******************************************************************************
 * Functions
 ******************************************************************************/

/**
 * @brief Adauga valori in buffer si calculeaza media
 */
static void UpdateFilter(int32_t v0, int32_t v1, int32_t v2, int32_t v3)
{
    g_filterBuffer[0][g_filterIndex] = v0;
    g_filterBuffer[1][g_filterIndex] = v1;
    g_filterBuffer[2][g_filterIndex] = v2;
    g_filterBuffer[3][g_filterIndex] = v3;
    
    g_filterIndex++;
    if (g_filterIndex >= FILTER_SIZE)
    {
        g_filterIndex = 0;
        g_filterFull = true;
    }
}

/**
 * @brief Obtine media filtrata pentru un senzor
 */
static int32_t GetFilteredValue(uint8_t sensor)
{
    int32_t sum = 0;
    uint8_t count = g_filterFull ? FILTER_SIZE : g_filterIndex;
    
    if (count == 0) return 0;
    
    for (uint8_t i = 0; i < count; i++)
    {
        sum += g_filterBuffer[sensor][i];
    }
    return sum / count;
}

static void ProcessSunTracking(void)
{
    /* Citim toti cei 4 senzori - valori raw ADC */
    uint16_t raw0 = ADC_LDR_GetValue(LDR_0);
    uint16_t raw1 = ADC_LDR_GetValue(LDR_1);
    uint16_t raw2 = ADC_LDR_GetValue(LDR_2);
    uint16_t raw3 = ADC_LDR_GetValue(LDR_3);

    /* Convertim la mV */
    int32_t ldr0_mV = (raw0 * 3300) / 65535;
    int32_t ldr1_mV = (raw1 * 3300) / 65535;
    int32_t ldr2_mV = (raw2 * 3300) / 65535;
    int32_t ldr3_mV = (raw3 * 3300) / 65535;

    /* Adaugam in buffer pentru filtrare */
    UpdateFilter(ldr0_mV, ldr1_mV, ldr2_mV, ldr3_mV);

    /* Obtinem valorile filtrate (media) - mapare conform layout fizic */
    int32_t ldr_stanga_sus   = GetFilteredValue(0);  /* LDR_0 */
    int32_t ldr_stanga_jos   = GetFilteredValue(1);  /* LDR_1 */
    int32_t ldr_dreapta_jos  = GetFilteredValue(2);  /* LDR_2 */
    int32_t ldr_dreapta_sus  = GetFilteredValue(3);  /* LDR_3 */

    /* Calculam mediile pentru fiecare directie (in mV) */
    int32_t stanga  = (ldr_stanga_sus + ldr_stanga_jos) / 2;
    int32_t dreapta = (ldr_dreapta_sus + ldr_dreapta_jos) / 2;
    int32_t sus     = (ldr_stanga_sus + ldr_dreapta_sus) / 2;
    int32_t jos     = (ldr_stanga_jos + ldr_dreapta_jos) / 2;

    /* Calculam diferentele (in mV) */
    int32_t diff_azimut = stanga - dreapta;
    int32_t diff_elevatie = sus - jos;

    /* Salvam valorile vechi pentru a detecta schimbari */
    uint8_t oldAzimutDuty = g_azimutDuty;
    uint8_t oldElevatieDuty = g_elevatieDuty;

    /* === Control Azimut cu persistenta === */
    if (diff_azimut > LDR_DEAD_ZONE_MV)
    {
        /* Lumina mai puternica in stanga */
        if (g_azimutPersistence < PERSISTENCE_COUNT)
        {
            g_azimutPersistence++;
        }
        if (g_azimutPersistence >= PERSISTENCE_COUNT)
        {
            if (g_azimutDuty < AZIMUT_DUTY_MAX)
            {
                g_azimutDuty += SERVO_STEP;
            }
        }
    }
    else if (diff_azimut < -LDR_DEAD_ZONE_MV)
    {
        /* Lumina mai puternica in dreapta */
        if (g_azimutPersistence > -PERSISTENCE_COUNT)
        {
            g_azimutPersistence--;
        }
        if (g_azimutPersistence <= -PERSISTENCE_COUNT)
        {
            if (g_azimutDuty > AZIMUT_DUTY_MIN)
            {
                g_azimutDuty -= SERVO_STEP;
            }
        }
    }
    else
    {
        /* In zona moarta - resetam persistenta gradual */
        if (g_azimutPersistence > 0) g_azimutPersistence--;
        else if (g_azimutPersistence < 0) g_azimutPersistence++;
    }

    /* === Control Elevatie cu persistenta (INVERSAT) === */
    if (diff_elevatie > LDR_DEAD_ZONE_MV)
    {
        /* Lumina mai puternica sus - SCADEM duty (inversat) */
        if (g_elevatiePersistence < PERSISTENCE_COUNT)
        {
            g_elevatiePersistence++;
        }
        if (g_elevatiePersistence >= PERSISTENCE_COUNT)
        {
            if (g_elevatieDuty > ELEVATIE_DUTY_MIN)
            {
                g_elevatieDuty -= SERVO_STEP;
            }
        }
    }
    else if (diff_elevatie < -LDR_DEAD_ZONE_MV)
    {
        /* Lumina mai puternica jos - CRESTEM duty (inversat) */
        if (g_elevatiePersistence > -PERSISTENCE_COUNT)
        {
            g_elevatiePersistence--;
        }
        if (g_elevatiePersistence <= -PERSISTENCE_COUNT)
        {
            if (g_elevatieDuty < ELEVATIE_DUTY_MAX)
            {
                g_elevatieDuty += SERVO_STEP;
            }
        }
    }
    else
    {
        /* In zona moarta - resetam persistenta gradual */
        if (g_elevatiePersistence > 0) g_elevatiePersistence--;
        else if (g_elevatiePersistence < 0) g_elevatiePersistence++;
    }

    /* Actualizam PWM DOAR daca duty cycle-ul s-a schimbat */
    /* Asta previne tremuratul servo-urilor */
    if (g_azimutDuty != oldAzimutDuty)
    {
        TPM_PWM_UpdateDuty(TPM_BASE, CHANNEL_AZIMUT, g_azimutDuty);
    }
    if (g_elevatieDuty != oldElevatieDuty)
    {
        TPM_PWM_UpdateDuty(TPM_BASE, CHANNEL_ELEVATIE, g_elevatieDuty);
    }

    /* Debug output - valori in mV (integer) */
    PRINTF("A:%2d%% E:%2d%% | S:%4d D:%4d U:%4d J:%4d | dA:%4d dE:%4d | pA:%2d pE:%2d\r\n",
           g_azimutDuty, g_elevatieDuty,
           (int)stanga, (int)dreapta, (int)sus, (int)jos,
           (int)diff_azimut, (int)diff_elevatie,
           g_azimutPersistence, g_elevatiePersistence);
}

/*******************************************************************************
 * Main
 ******************************************************************************/
int main(void)
{
    BOARD_InitPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();

    CLOCK_SetTpmClock(1U);

    PRINTF("\r\n=== Sun Tracker cu SysTick ===\r\n");
    PRINTF("Senzori LDR: 4x (PTE20-PTE23)\r\n");
    PRINTF("Servo Azimut: TPM2_CH0 (%d-%d%%)\r\n", AZIMUT_DUTY_MIN, AZIMUT_DUTY_MAX);
    PRINTF("Servo Elevatie: TPM2_CH1 (%d-%d%%)\r\n", ELEVATIE_DUTY_MIN, ELEVATIE_DUTY_MAX);
    PRINTF("Interval esantionare: %d ms\r\n", SAMPLE_INTERVAL_MS);
    PRINTF("Zona moarta: %d mV\r\n", LDR_DEAD_ZONE_MV);
    PRINTF("Persistenta: %d citiri\r\n\r\n", PERSISTENCE_COUNT);

    /* Initializare servo-uri PWM - ambele canale simultan */
    TPM_PWM_InitDual(TPM_BASE, 
                     CHANNEL_AZIMUT, g_azimutDuty,
                     CHANNEL_ELEVATIE, g_elevatieDuty,
                     PWM_FREQ_HZ);

    /* Initializare LDR (ADC) */
    ADC_LDR_Init();

    /* Initializare SysTick pentru esantionare periodica */
    SysTick_Init(SAMPLE_INTERVAL_MS);

    PRINTF("Tracker pornit! Astept date de la senzori...\r\n\r\n");

    /* Bucla principala - acum nu mai face polling continuu */
    while (1)
    {
        /* Verificam daca SysTick a declansat o noua citire SI datele sunt gata */
        if (SysTick_SampleReady() && ADC_LDR_DataReady())
        {
            /* Procesam datele si controlam servo-urile */
            ProcessSunTracking();

            /* Resetam flag-ul pentru urmatoarea esantionare */
            SysTick_ClearSampleFlag();
        }

        /* Aici putem pune MCU in modul low-power intre citiri */
        /* __WFI(); // Wait For Interrupt - dezcomenta pentru economie de energie */
    }
}

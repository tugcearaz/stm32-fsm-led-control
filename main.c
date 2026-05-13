/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  Tuğçenur ARAZ
  23010310009
  * @file           : main.c
  * @brief          : Timer interrupt, FSM ve flash memory kullanılarak
  *                   LED kontrol uygulaması
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

// Sonlu Durum Makinesi (FSM) durumları
typedef enum
{
    LED_ON_STATE,
    LED_OFF_STATE,
    WAIT_STATE

} LedState_t;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

// STM32F103C8T6 için kullanıcı flash alanı
#define FLASH_USER_ADDRESS    0x0800FC00

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */

// Interrupt içerisinde değiştirilen değişkenler volatile tanımlandı
volatile uint32_t blink_count = 4;
volatile uint32_t blink_index = 0;
volatile uint32_t wait_counter = 0;

// FSM başlangıç durumu
LedState_t current_state = LED_ON_STATE;

// Buton kontrol değişkeni
uint8_t previous_button_state = GPIO_PIN_RESET;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);

/* USER CODE BEGIN PFP */

// Flash belleğe blink_count değerini yazma fonksiyonu
void Flash_WriteBlinkCount(uint32_t value)
{
    HAL_FLASH_Unlock();

    FLASH_EraseInitTypeDef eraseConfig;
    uint32_t pageError = 0;

    eraseConfig.TypeErase = FLASH_TYPEERASE_PAGES;
    eraseConfig.PageAddress = FLASH_USER_ADDRESS;
    eraseConfig.NbPages = 1;

    // Flash sayfası silinir
    HAL_FLASHEx_Erase(&eraseConfig, &pageError);

    // Yeni veri yazılır
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                      FLASH_USER_ADDRESS,
                      value);

    HAL_FLASH_Lock();
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE END 0 */

/**
  * @brief  Programın başlangıç noktası
  * @retval int
  */
int main(void)
{

  /* MCU Configuration--------------------------------------------------------*/

  // HAL kütüphanesi başlatılır
  HAL_Init();

  // Sistem clock ayarları yapılır
  SystemClock_Config();

  // GPIO başlatılır
  MX_GPIO_Init();

  // TIM2 başlatılır
  MX_TIM2_Init();

  /* USER CODE BEGIN 2 */

  // PA1 pini lojik 0 seviyesine çekilir
  HAL_GPIO_WritePin(GPIOA,
                    GPIO_PIN_1,
                    GPIO_PIN_RESET);

  // PA1 pini program boyunca lojik 0 seviyesinde tutulacaktır

  // Flash bellekten kayıtlı veri okunur
  uint32_t flash_value =
      *(__IO uint32_t*)FLASH_USER_ADDRESS;

  // Geçersiz veri kontrolü
  if((flash_value < 4) || (flash_value > 7))
  {
      blink_count = 4;

      Flash_WriteBlinkCount(blink_count);
  }
  else
  {
      blink_count = flash_value;
  }

  // Güç verildiğinde buton 3 saniye basılı tutulursa
  // sistem fabrika ayarlarına döner
  if(HAL_GPIO_ReadPin(GPIOA,
                      GPIO_PIN_0) == GPIO_PIN_SET)
  {
      uint32_t start_tick = HAL_GetTick();

      uint8_t reset_request = 1;

      while((HAL_GetTick() - start_tick) < 3000)
      {
          if(HAL_GPIO_ReadPin(GPIOA,
                              GPIO_PIN_0) == GPIO_PIN_RESET)
          {
              reset_request = 0;
              break;
          }
      }

      if(reset_request)
      {
          blink_count = 4;

          Flash_WriteBlinkCount(blink_count);

          while(HAL_GPIO_ReadPin(GPIOA,
                                 GPIO_PIN_0) == GPIO_PIN_SET)
          {
              HAL_Delay(10);
          }
      }
  }

  // TIM2 interrupt başlatılır
  HAL_TIM_Base_Start_IT(&htim2);

  /* USER CODE END 2 */

  /* Infinite loop */
  while (1)
  {

      // Güncel buton durumu okunur
      uint8_t current_button_state =
          HAL_GPIO_ReadPin(GPIOA,
                           GPIO_PIN_0);

      // Rising edge kontrolü
      if((current_button_state == GPIO_PIN_SET) &&
         (previous_button_state == GPIO_PIN_RESET))
      {
          // Debounce gecikmesi
          HAL_Delay(50);

          if(HAL_GPIO_ReadPin(GPIOA,
                              GPIO_PIN_0) == GPIO_PIN_SET)
          {
              blink_count++;

              // 7'den sonra tekrar 4'e dön
              if(blink_count > 7)
              {
                  blink_count = 4;
              }

              // Güncel değer flash belleğe kaydedilir
              Flash_WriteBlinkCount(blink_count);

              // Tek basım algılanması için bekleme
              while(HAL_GPIO_ReadPin(GPIOA,
                                     GPIO_PIN_0) == GPIO_PIN_SET)
              {
                  HAL_Delay(10);
              }
          }
      }

      // Önceki buton durumu güncellenir
      previous_button_state = current_button_state;
  }
}

/* USER CODE BEGIN 4 */

// TIM2 interrupt callback fonksiyonu
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    // Doğru timer kontrolü
    if(htim->Instance == TIM2)
    {

        // FSM durum kontrolü
        switch(current_state)
        {

            case LED_ON_STATE:

                // PC13 active-low çalışır
                HAL_GPIO_WritePin(GPIOC,
                                  GPIO_PIN_13,
                                  GPIO_PIN_RESET);

                current_state = LED_OFF_STATE;

                break;

            case LED_OFF_STATE:

                HAL_GPIO_WritePin(GPIOC,
                                  GPIO_PIN_13,
                                  GPIO_PIN_SET);

                blink_index++;

                // Belirlenen blink sayısına ulaşıldı mı?
                if(blink_index >= blink_count)
                {
                    blink_index = 0;

                    wait_counter = 0;

                    current_state = WAIT_STATE;
                }
                else
                {
                    current_state = LED_ON_STATE;
                }

                break;

            case WAIT_STATE:

                // Bekleme süresince LED kapalı tutulur
                HAL_GPIO_WritePin(GPIOC,
                                  GPIO_PIN_13,
                                  GPIO_PIN_SET);

                wait_counter++;

                // 5 saniyelik bekleme tamamlandı mı?
                if(wait_counter >= 5)
                {
                    current_state = LED_ON_STATE;
                }

                break;
        }
    }
}

/* USER CODE END 4 */

/**
  * @brief System Clock Configuration
  */
void SystemClock_Config(void)
{
  /* Bu bölüm CubeIDE tarafından oluşturulacaktır */
}

/**
  * @brief GPIO Initialization Function
  */
static void MX_GPIO_Init(void)
{
  /* GPIO ayarları CubeIDE tarafından oluşturulacaktır */
}

/**
  * @brief TIM2 Initialization Function
  */
static void MX_TIM2_Init(void)
{
  /*

     TIM2 ayarları:

     Prescaler = 7199
     ARR        = 9999

     72 MHz / 7200 = 10 kHz
     10 kHz / 10000 = 1 Hz

     Böylece timer saniyede 1 interrupt üretir.

  */
}

/**
  * @brief Hata yönetim fonksiyonu
  * @retval None
  */
void Error_Handler(void)
{
    // Interruptlar kapatılır
    __disable_irq();

    while (1)
    {
        // Sistem güvenli hata durumunda bekletilir
    }
}

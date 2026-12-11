/**
  ******************************************************************************
  * @file    stm32u3xx_hal_gfxpand.h
  * @author  MCD Application Team
  * @brief   Header file of GFXPAND HAL module.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef STM32U3xx_HAL_GFXPAND_H
#define STM32U3xx_HAL_GFXPAND_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32u3xx_hal_def.h"

#if defined (GFXPAND1)

/** @addtogroup STM32U3xx_HAL_Driver
  * @{
  */

/** @addtogroup GFXPAND
  * @{
  */

/* Exported types ------------------------------------------------------------*/
/** @defgroup GFXPAND_Exported_Types GFXPAND Exported Types
  * @{
  */

/*---------------------------------------------------------------------------*/
/* ERROR CODES (bitmask)                                                     */
/*---------------------------------------------------------------------------*/

#define HAL_GFXPAND_ERROR_NONE              (0x00000000U)
#define HAL_GFXPAND_ERROR_DMA               (0x00000001U)
#define HAL_GFXPAND_ERROR_FIFO              (0x00000002U)
#define HAL_GFXPAND_ERROR_DATA_PROCESSING   (0x00000004U)  /*!< Data processing error (DPEF) */
#define HAL_GFXPAND_ERROR_TIMEOUT           (0x00000008U)
#define HAL_GFXPAND_ERROR_PARAM             (0x00000010U)
#define HAL_GFXPAND_ERROR_INVALID_CALLBACK  (0x00000020U)
#define HAL_GFXPAND_ERROR_SKIPPER           (0x00000040U)  /*!< Skipper processing error (SPEF) */

/**
  * @brief  HAL GFXPAND State
  */
typedef enum
{
  HAL_GFXPAND_STATE_RESET = 0x00U, /*!< Peripheral not initialized */
  HAL_GFXPAND_STATE_READY = 0x20U, /*!< Peripheral initialized and ready */
  HAL_GFXPAND_STATE_BUSY  = 0x24U, /*!< Internal process ongoing */
  HAL_GFXPAND_STATE_ERROR = 0xE0U  /*!< Error state */
} HAL_GFXPAND_StateTypeDef;

typedef struct __GFXPAND_HandleTypeDef GFXPAND_HandleTypeDef;

#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
/**
  * @brief  HAL GFXPAND Callback ID enumeration definition
  */
typedef enum
{
  HAL_GFXPAND_DATA_PROCESSING_COMPLETE_CB_ID = 0x00U, /*!< GFXPAND transfer complete callback ID */
  HAL_GFXPAND_ERROR_CB_ID                    = 0x01U, /*!< GFXPAND error callback ID             */
  HAL_GFXPAND_MSPINIT_CB_ID                  = 0x02U, /*!< GFXPAND MspInit callback ID           */
  HAL_GFXPAND_MSPDEINIT_CB_ID                = 0x03U  /*!< GFXPAND MspDeInit callback ID         */
} HAL_GFXPAND_CallbackIDTypeDef;

/**
  * @brief  HAL GFXPAND Callback pointer definition
  */
typedef void (*pGFXPAND_CallbackTypeDef)(struct __GFXPAND_HandleTypeDef *hgfxpand);
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */

/**
  * @brief  FIFO threshold selection
  * @note   Encoded values for CR.IFT[1:0] / CR.OFT[1:0]:
  *         00: 4 bytes, 01: 8 bytes, 10: 16 bytes, 11: 32 bytes.
  *         The HAL exposes the four register encodings defined by the hardware.
  */
typedef enum
{
  GFXPAND_FIFO_THRESHOLD_4B  = 0x0U, /*!< 4 bytes  */
  GFXPAND_FIFO_THRESHOLD_8B  = 0x1U, /*!< 8 bytes  */
  GFXPAND_FIFO_THRESHOLD_16B = 0x2U, /*!< 16 bytes */
  GFXPAND_FIFO_THRESHOLD_32B = 0x3U  /*!< 32 bytes */
} GFXPAND_FIFOThresholdTypeDef;

/** @defgroup GFXPAND_INPUT_FORMAT GFXPAND Input Format
  * @{
  */
#define GFXPAND_INPUT_FORMAT_A4RLE                0x0U
#define GFXPAND_INPUT_FORMAT_L6RLE                0x1U
#define GFXPAND_INPUT_FORMAT_RGB565               0x2U
#define GFXPAND_INPUT_FORMAT_QOI                  0x3U
#define GFXPAND_INPUT_FORMAT_UNCOMPRESSED_8BPP    0x4U
#define GFXPAND_INPUT_FORMAT_UNCOMPRESSED_16BPP   0x5U
#define GFXPAND_INPUT_FORMAT_UNCOMPRESSED_24BPP   0x6U
#define GFXPAND_INPUT_FORMAT_UNCOMPRESSED_32BPP   0x7U
/**
  * @}
  */

/** @defgroup GFXPAND_A4RLE_FRUN GFXPAND A4RLE F-RUN selection
  * @{
  */
#define GFXPAND_A4RLE_FRUN_DISABLE               0x00000000U /*!< Disable A4RLE_OP_F_RUN; use A4RLE_OP_ALPHA for 0xF coding */
#define GFXPAND_A4RLE_FRUN_ENABLE                GFXPAND_ICFGR_A4RLEFREN /*!< Enable A4RLE_OP_F_RUN */
/**
  * @}
  */

/** @defgroup GFXPAND_OUTPUT_FORMAT GFXPAND Output Format
  * @{
  */
#define GFXPAND_OUTPUT_FORMAT_A4                  0x0U
#define GFXPAND_OUTPUT_FORMAT_RGB565              0x2U
#define GFXPAND_OUTPUT_FORMAT_RGB888              0x3U
#define GFXPAND_OUTPUT_FORMAT_ARGB8888            0x4U
/**
  * @}
  */

/** @defgroup GFXPAND_Alpha_Position GFXPAND Alpha Position
  * @{
  */
#define GFXPAND_ALPHA_POSITION_REGULAR 0x00000000U        /*!< Keep the alpha channel in regular position */
#define GFXPAND_ALPHA_POSITION_SWAP    GFXPAND_OCFGR_APOS /*!< Swap the alpha channel position */
/**
  * @}
  */

/** @defgroup GFXPAND_Alpha_Inverted GFXPAND Alpha Inversion
  * @{
  */
#define GFXPAND_REGULAR_ALPHA  0x00000000U   /*!< Keep the alpha channel value unchanged */
#define GFXPAND_INVERTED_ALPHA GFXPAND_OCFGR_AI /*!< Invert the alpha channel value */
/**
  * @}
  */

/** @defgroup GFXPAND_RB_Swap GFXPAND Red and Blue Swap
  * @{
  */
#define GFXPAND_RB_REGULAR 0x00000000U        /*!< Select regular mode (RGB or ARGB) */
#define GFXPAND_RB_SWAP    GFXPAND_OCFGR_RBS  /*!< Select swap mode (BGR or ABGR) */
/**
  * @}
  */

/** @defgroup GFXPAND_Flag_definition GFXPAND Flag definition
  * @{
  */
#define GFXPAND_FLAG_DPCF   GFXPAND_ISR_DPCF   /*!< Data processing complete flag      */
#define GFXPAND_FLAG_IFNFF  GFXPAND_ISR_IFNFF  /*!< Input FIFO not full flag           */
#define GFXPAND_FLAG_OFNEF  GFXPAND_ISR_OFNEF  /*!< Output FIFO not empty flag         */
#define GFXPAND_FLAG_IFTF   GFXPAND_ISR_IFTF   /*!< Input FIFO threshold flag          */
#define GFXPAND_FLAG_OFTF   GFXPAND_ISR_OFTF   /*!< Output FIFO threshold flag         */
#define GFXPAND_FLAG_DPEF   GFXPAND_ISR_DPEF   /*!< Data processing error flag         */
#define GFXPAND_FLAG_SPEF   GFXPAND_ISR_SPEF   /*!< Skipper processing error flag      */
/**
  * @}
  */

/** @defgroup GFXPAND_IT_definition GFXPAND interrupt definition
  * @{
  */
#define GFXPAND_IT_DPCIE   GFXPAND_IER_DPCIE   /*!< Data processing complete interrupt */
#define GFXPAND_IT_IFNFIE  GFXPAND_IER_IFNFIE  /*!< Input FIFO not full interrupt      */
#define GFXPAND_IT_OFNEIE  GFXPAND_IER_OFNEIE  /*!< Output FIFO not empty interrupt    */
#define GFXPAND_IT_IFTIE   GFXPAND_IER_IFTIE   /*!< Input FIFO threshold interrupt     */
#define GFXPAND_IT_OFTIE   GFXPAND_IER_OFTIE   /*!< Output FIFO threshold interrupt    */
#define GFXPAND_IT_DPEIE   GFXPAND_IER_DPEIE   /*!< Data processing error interrupt    */
#define GFXPAND_IT_SPEIE   GFXPAND_IER_SPEIE   /*!< Skipper processing error interrupt */
/**
  * @}
  */

/**
  * @brief  GFXPAND initialization structure definition
  */
typedef struct
{
  uint32_t InputFormat;        /*!< Input compressed/uncompressed format,
                                    this parameter can be a value of @ref GFXPAND_INPUT_FORMAT */

  uint32_t A4RLEFRunEnable;    /*!< A4RLE F-RUN selection for A4RLE input,
                                    this parameter can be a value of @ref GFXPAND_A4RLE_FRUN.
                                    When disabled, 0xF coding uses A4RLE_OP_ALPHA; when enabled,
                                    0xF coding uses A4RLE_OP_F_RUN. This field is ignored for
                                    non-A4RLE input formats. */

  uint32_t OutputFormat;       /*!< Output pixel format,
                                    this parameter can be a value of @ref GFXPAND_OUTPUT_FORMAT.
                                    When an uncompressed input mode is selected, the output PFC is
                                    bypassed by hardware and the output format follows the input
                                    pixel size. */

  uint32_t ImageWidth;         /*!< Width of the image in pixels (0..4095) */

  uint32_t ImageHeight;        /*!< Height of the image in pixels (0..4095) */

  GFXPAND_FIFOThresholdTypeDef IFT; /*!< Input FIFO threshold */
  GFXPAND_FIFOThresholdTypeDef OFT; /*!< Output FIFO threshold */

  uint32_t AlphaPosition;      /*!< This parameter can be a value of @ref GFXPAND_Alpha_Position */

  uint32_t RedBlueSwap;        /*!< This parameter can be a value of @ref GFXPAND_RB_Swap */

  uint32_t AlphaInverted;      /*!< This parameter can be a value of @ref GFXPAND_Alpha_Inverted */

} GFXPAND_InitTypeDef;

/**
  * @brief  GFXPAND handle Structure definition
  */
struct __GFXPAND_HandleTypeDef
{
  GFXPAND_TypeDef               *Instance;      /*!< GFXPAND register base address */

  GFXPAND_InitTypeDef           Init;           /*!< GFXPAND communication parameters */

  __IO HAL_GFXPAND_StateTypeDef State;          /*!< GFXPAND communication state */

  __IO uint32_t                 ErrorCode;      /*!< GFXPAND error code */

  DMA_HandleTypeDef             *hdmain;        /*!< DMA handle for input FIFO transfers */
  DMA_HandleTypeDef             *hdmaout;       /*!< DMA handle for output FIFO transfers */

  uint32_t                      *pInBuffPtr;          /*!< Pointer to GFXPAND input buffer */
  __IO uint32_t                 InXferCount;          /*!< GFXPAND input transfer size in 32-bit words */
  __IO uint32_t                 InXferCountRemaining; /*!< Remaining input transfer size in 32-bit words */

  uint32_t                      *pOutBuffPtr;          /*!< Pointer to GFXPAND output buffer */
  __IO uint32_t                 OutXferCount;          /*!< GFXPAND output transfer size in 32-bit words */
  __IO uint32_t                 OutXferCountRemaining; /*!< Remaining output transfer size in 32-bit words */

  __IO uint32_t                 ScaleOutputWidth;  /*!< Scaler output width configured through HAL_GFXPAND_ConfigScale */
  __IO uint32_t                 ScaleOutputHeight; /*!< Scaler output height configured through HAL_GFXPAND_ConfigScale */

  __IO uint32_t                 Context;        /*!< Internal transfer context */

  HAL_LockTypeDef               Lock;           /*!< Locking object */

#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
  pGFXPAND_CallbackTypeDef      DataProcessingCompleteCallback; /*!< GFXPAND transfer complete callback */
  pGFXPAND_CallbackTypeDef      ErrorCallback;                  /*!< GFXPAND error callback             */
  pGFXPAND_CallbackTypeDef      MspInitCallback;                /*!< GFXPAND MspInit callback           */
  pGFXPAND_CallbackTypeDef      MspDeInitCallback;              /*!< GFXPAND MspDeInit callback         */
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */
};

/**
  * @}
  */

/* Exported macros -----------------------------------------------------------*/
/** @defgroup GFXPAND_Exported_Macros GFXPAND Exported Macros
  * @{
  */

#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
#define __HAL_GFXPAND_RESET_HANDLE_STATE(__HANDLE__) do{               \
                                                         (__HANDLE__)->State = HAL_GFXPAND_STATE_RESET; \
                                                         (__HANDLE__)->Context = 0U;                    \
                                                         (__HANDLE__)->Lock = HAL_UNLOCKED;             \
                                                         (__HANDLE__)->DataProcessingCompleteCallback = NULL; \
                                                         (__HANDLE__)->ErrorCallback = NULL;            \
                                                         (__HANDLE__)->MspInitCallback = NULL;          \
                                                         (__HANDLE__)->MspDeInitCallback = NULL;        \
                                                       } while(0)
#else
#define __HAL_GFXPAND_RESET_HANDLE_STATE(__HANDLE__) do{               \
                                                         (__HANDLE__)->State = HAL_GFXPAND_STATE_RESET; \
                                                         (__HANDLE__)->Context = 0U;                    \
                                                         (__HANDLE__)->Lock = HAL_UNLOCKED;             \
                                                       } while(0)
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */

/**
  * @brief  Enable the selected GFXPAND interrupts.
  * @param  __HANDLE__ specifies the GFXPAND Handle.
  * @param  __INTERRUPT__ specifies the interrupt source(s) to enable.
  *         This parameter can be any combination of the following values:
  *           @arg @ref GFXPAND_IT_DPCIE Data processing complete interrupt
  *           @arg @ref GFXPAND_IT_IFNFIE Input FIFO not full interrupt
  *           @arg @ref GFXPAND_IT_OFNEIE Output FIFO not empty interrupt
  *           @arg @ref GFXPAND_IT_IFTIE Input FIFO threshold interrupt
  *           @arg @ref GFXPAND_IT_OFTIE Output FIFO threshold interrupt
  *           @arg @ref GFXPAND_IT_DPEIE Data processing error interrupt
  *           @arg @ref GFXPAND_IT_SPEIE Skipper processing error interrupt
  * @retval None
  */
#define __HAL_GFXPAND_ENABLE_IT(__HANDLE__, __INTERRUPT__) \
  SET_BIT((__HANDLE__)->Instance->IER, (__INTERRUPT__))

/**
  * @brief  Disable the selected GFXPAND interrupts.
  * @param  __HANDLE__ specifies the GFXPAND Handle.
  * @param  __INTERRUPT__ specifies the interrupt source(s) to disable.
  *         This parameter can be any combination of the following values:
  *           @arg @ref GFXPAND_IT_DPCIE Data processing complete interrupt
  *           @arg @ref GFXPAND_IT_IFNFIE Input FIFO not full interrupt
  *           @arg @ref GFXPAND_IT_OFNEIE Output FIFO not empty interrupt
  *           @arg @ref GFXPAND_IT_IFTIE Input FIFO threshold interrupt
  *           @arg @ref GFXPAND_IT_OFTIE Output FIFO threshold interrupt
  *           @arg @ref GFXPAND_IT_DPEIE Data processing error interrupt
  *           @arg @ref GFXPAND_IT_SPEIE Skipper processing error interrupt
  * @retval None
  */
#define __HAL_GFXPAND_DISABLE_IT(__HANDLE__, __INTERRUPT__) \
  CLEAR_BIT((__HANDLE__)->Instance->IER, (__INTERRUPT__))

/**
  * @brief  Check whether the selected GFXPAND interrupt source is enabled.
  * @param  __HANDLE__ specifies the GFXPAND Handle.
  * @param  __INTERRUPT__ specifies the interrupt source(s) to check.
  * @retval SET or RESET.
  */
#define __HAL_GFXPAND_GET_IT_SOURCE(__HANDLE__, __INTERRUPT__) \
  (((((__HANDLE__)->Instance->IER) & (__INTERRUPT__)) == (__INTERRUPT__)) ? SET : RESET)

/**
  * @brief  Check whether the selected GFXPAND flag is set.
  * @param  __HANDLE__ specifies the GFXPAND Handle.
  * @param  __FLAG__ specifies the flag(s) to check.
  * @retval SET or RESET.
  */
#define __HAL_GFXPAND_GET_FLAG(__HANDLE__, __FLAG__) \
  (((((__HANDLE__)->Instance->ISR) & (__FLAG__)) == (__FLAG__)) ? SET : RESET)

/**
  * @brief  Clear the selected GFXPAND pending flags.
  * @param  __HANDLE__ specifies the GFXPAND Handle.
  * @param  __FLAG__ specifies the IFCR flag(s) to clear.
  *         This parameter can be any combination of the following values:
  *           @arg @c GFXPAND_IFCR_CDPCF Clear data processing complete flag
  *           @arg @c GFXPAND_IFCR_CIFNFF Clear input FIFO not full flag
  *           @arg @c GFXPAND_IFCR_COFNEF Clear output FIFO not empty flag
  *           @arg @c GFXPAND_IFCR_CIFTF Clear input FIFO threshold flag
  *           @arg @c GFXPAND_IFCR_COFTF Clear output FIFO threshold flag
  *           @arg @c GFXPAND_IFCR_CDPEF Clear data processing error flag
  *           @arg @c GFXPAND_IFCR_CSPEF Clear skipper processing error flag
  * @retval None
  */
#define __HAL_GFXPAND_CLEAR_FLAG(__HANDLE__, __FLAG__) ((__HANDLE__)->Instance->IFCR = (__FLAG__))

/**
  * @}
  */

/* Exported functions --------------------------------------------------------*/
/** @addtogroup GFXPAND_Exported_Functions
  * @{
  */

/** @addtogroup GFXPAND_Exported_Functions_Group1 Initialization and de-initialization functions
  * @{
  */
/* Initialization/de-initialization functions ********************************/
HAL_StatusTypeDef HAL_GFXPAND_Init(GFXPAND_HandleTypeDef *hgfxpand);
HAL_StatusTypeDef HAL_GFXPAND_DeInit(GFXPAND_HandleTypeDef *hgfxpand);
void HAL_GFXPAND_MspInit(GFXPAND_HandleTypeDef *hgfxpand);
void HAL_GFXPAND_MspDeInit(GFXPAND_HandleTypeDef *hgfxpand);

#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
HAL_StatusTypeDef HAL_GFXPAND_RegisterCallback(GFXPAND_HandleTypeDef *hgfxpand,
                                               HAL_GFXPAND_CallbackIDTypeDef CallbackID,
                                               pGFXPAND_CallbackTypeDef pCallback);
HAL_StatusTypeDef HAL_GFXPAND_UnRegisterCallback(GFXPAND_HandleTypeDef *hgfxpand,
                                                 HAL_GFXPAND_CallbackIDTypeDef CallbackID);
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */
/**
  * @}
  */

/** @addtogroup GFXPAND_Exported_Functions_Group2 Peripheral configuration functions
  * @{
  */
/* Peripheral configuration functions ****************************************/
HAL_StatusTypeDef HAL_GFXPAND_ConfigInput(GFXPAND_HandleTypeDef *hgfxpand,
                                          uint32_t InputFormat);

HAL_StatusTypeDef HAL_GFXPAND_ConfigOutput(GFXPAND_HandleTypeDef *hgfxpand,
                                           uint32_t OutputFormat,
                                           uint32_t AlphaPosition,
                                           uint32_t RedBlueSwap,
                                           uint32_t AlphaInverted);

HAL_StatusTypeDef HAL_GFXPAND_ConfigImage(GFXPAND_HandleTypeDef *hgfxpand,
                                          const GFXPAND_InitTypeDef *pInit);

HAL_StatusTypeDef HAL_GFXPAND_ConfigCrop(GFXPAND_HandleTypeDef *hgfxpand,
                                         uint32_t CropHStart,
                                         uint32_t CropHSize,
                                         uint32_t CropVStart,
                                         uint32_t CropVSize);

HAL_StatusTypeDef HAL_GFXPAND_ConfigScale(GFXPAND_HandleTypeDef *hgfxpand,
                                          uint32_t OutputHeight,
                                          uint32_t OutputWidth);

HAL_StatusTypeDef HAL_GFXPAND_SetFifoThresholds(GFXPAND_HandleTypeDef *hgfxpand,
                                                GFXPAND_FIFOThresholdTypeDef IFT,
                                                GFXPAND_FIFOThresholdTypeDef OFT);

HAL_StatusTypeDef HAL_GFXPAND_ResetCLUT(GFXPAND_HandleTypeDef *hgfxpand);
HAL_StatusTypeDef HAL_GFXPAND_ConfigCLUT(GFXPAND_HandleTypeDef *hgfxpand,
                                         const uint32_t *pCLUT,
                                         uint32_t NumEntries);
HAL_StatusTypeDef HAL_GFXPAND_ReadCLUT(GFXPAND_HandleTypeDef *hgfxpand,
                                       uint32_t *pCLUT,
                                       uint32_t NumEntries);

HAL_StatusTypeDef HAL_GFXPAND_GetOutputSize(const GFXPAND_HandleTypeDef *hgfxpand,
                                            uint32_t *pPixelCount,
                                            uint32_t *pByteCount,
                                            uint32_t *pWordCount);
/**
  * @}
  */

/** @addtogroup GFXPAND_Exported_Functions_Group3 IO operation functions
  * @{
  */
/* I/O operation functions ***************************************************/
HAL_StatusTypeDef HAL_GFXPAND_Convert(GFXPAND_HandleTypeDef *hgfxpand,
                                      uint32_t *pInputData,
                                      uint32_t InputLength,
                                      uint32_t *pOutputData,
                                      uint32_t OutputLength,
                                      uint32_t Timeout);

HAL_StatusTypeDef HAL_GFXPAND_Convert_IT(GFXPAND_HandleTypeDef *hgfxpand,
                                         uint32_t *pInputData,
                                         uint32_t InputLength,
                                         uint32_t *pOutputData,
                                         uint32_t OutputLength);

HAL_StatusTypeDef HAL_GFXPAND_Convert_DMA(GFXPAND_HandleTypeDef *hgfxpand,
                                          uint32_t *pInputData,
                                          uint32_t InputLength,
                                          uint32_t *pOutputData,
                                          uint32_t OutputLength);

HAL_StatusTypeDef HAL_GFXPAND_Abort(GFXPAND_HandleTypeDef *hgfxpand);

void HAL_GFXPAND_IRQHandler(GFXPAND_HandleTypeDef *hgfxpand);
void HAL_GFXPAND_DataProcessingCompleteCallback(GFXPAND_HandleTypeDef *hgfxpand);
void HAL_GFXPAND_ErrorCallback(GFXPAND_HandleTypeDef *hgfxpand);
/**
  * @}
  */

/** @addtogroup GFXPAND_Exported_Functions_Group4 Peripheral State and Errors functions
  * @{
  */
/* Peripheral State and Error functions **************************************/
HAL_GFXPAND_StateTypeDef HAL_GFXPAND_GetState(const GFXPAND_HandleTypeDef *hgfxpand);
uint32_t HAL_GFXPAND_GetError(const GFXPAND_HandleTypeDef *hgfxpand);
/**
  * @}
  */

/**
  * @}
  */

/* Private macros ------------------------------------------------------------*/
/** @defgroup GFXPAND_Private_Macros GFXPAND Private Macros
  * @{
  */

#define IS_GFXPAND_IT(__INTERRUPT__) (((__INTERRUPT__) != 0U) && \
                                      (((__INTERRUPT__) & ~(GFXPAND_IT_DPCIE  | GFXPAND_IT_IFNFIE | \
                                                            GFXPAND_IT_OFNEIE | GFXPAND_IT_IFTIE  | \
                                                            GFXPAND_IT_OFTIE  | GFXPAND_IT_DPEIE  | \
                                                            GFXPAND_IT_SPEIE)) == 0U))

#define IS_GFXPAND_INPUT_FORMAT(__FORMAT__) (((__FORMAT__) == GFXPAND_INPUT_FORMAT_A4RLE)              || \
                                             ((__FORMAT__) == GFXPAND_INPUT_FORMAT_L6RLE)              || \
                                             ((__FORMAT__) == GFXPAND_INPUT_FORMAT_RGB565)             || \
                                             ((__FORMAT__) == GFXPAND_INPUT_FORMAT_QOI)                || \
                                             ((__FORMAT__) == GFXPAND_INPUT_FORMAT_UNCOMPRESSED_8BPP)  || \
                                             ((__FORMAT__) == GFXPAND_INPUT_FORMAT_UNCOMPRESSED_16BPP) || \
                                             ((__FORMAT__) == GFXPAND_INPUT_FORMAT_UNCOMPRESSED_24BPP) || \
                                             ((__FORMAT__) == GFXPAND_INPUT_FORMAT_UNCOMPRESSED_32BPP))

#define IS_GFXPAND_A4RLE_FRUN(__STATE__)    (((__STATE__) == GFXPAND_A4RLE_FRUN_DISABLE) || \
                                             ((__STATE__) == GFXPAND_A4RLE_FRUN_ENABLE))

#define IS_GFXPAND_OUTPUT_FORMAT(__FORMAT__) (((__FORMAT__) == GFXPAND_OUTPUT_FORMAT_A4)        || \
                                              ((__FORMAT__) == GFXPAND_OUTPUT_FORMAT_RGB565)    || \
                                              ((__FORMAT__) == GFXPAND_OUTPUT_FORMAT_RGB888)    || \
                                              ((__FORMAT__) == GFXPAND_OUTPUT_FORMAT_ARGB8888))

#define IS_GFXPAND_FIFO_THRESHOLD(__THR__) (((__THR__) == GFXPAND_FIFO_THRESHOLD_4B)  || \
                                            ((__THR__) == GFXPAND_FIFO_THRESHOLD_8B)  || \
                                            ((__THR__) == GFXPAND_FIFO_THRESHOLD_16B) || \
                                            ((__THR__) == GFXPAND_FIFO_THRESHOLD_32B))

#define IS_GFXPAND_ALPHA_POSITION(__STATE__) (((__STATE__) == GFXPAND_ALPHA_POSITION_REGULAR) || \
                                              ((__STATE__) == GFXPAND_ALPHA_POSITION_SWAP))

#define IS_GFXPAND_RED_BLUE_SWAP(__STATE__) (((__STATE__) == GFXPAND_RB_REGULAR) || \
                                             ((__STATE__) == GFXPAND_RB_SWAP))

#define IS_GFXPAND_ALPHA_INVERTED(__STATE__) (((__STATE__) == GFXPAND_REGULAR_ALPHA) || \
                                              ((__STATE__) == GFXPAND_INVERTED_ALPHA))

#define IS_GFXPAND_IMAGE_SIZE(__SIZE__) (((__SIZE__) > 0U) && ((__SIZE__) <= 0xFFFU))

/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */

#endif /* GFXPAND1 */

#ifdef __cplusplus
}
#endif

#endif /* STM32U3xx_HAL_GFXPAND_H */

/**
  ******************************************************************************
  * @file    stm32u3xx_hal_gfxpand.c
  * @author  MCD Application Team
  * @brief   GFXPAND HAL module driver.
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
  @verbatim
  ==============================================================================
                     ##### How to use this driver #####
  ==============================================================================
    [..]
      This driver provides the HAL interface for the GFXPAND peripheral.

    [..]
      To use the GFXPAND HAL, the user shall:
      (+) Configure the low-level resources in HAL_GFXPAND_MspInit().
      (+) Initialize the peripheral with HAL_GFXPAND_Init().
      (+) Configure image, input, output, and CLUT parameters with the dedicated
          HAL_GFXPAND_ConfigXXX() functions.
          For A4RLE streams, select whether A4RLE_OP_F_RUN is enabled through
          the A4RLEFRunEnable initialization field.
        (+) Size the output buffer with HAL_GFXPAND_GetOutputSize() and
          pass the exact emitted word count to the managed conversion APIs.
        (+) Start a conversion in polling, interrupt, or DMA mode with the
          HAL_GFXPAND_Convert_XXX() functions.
      (+) Use HAL_GFXPAND_IRQHandler() inside the interrupt service routine when
          interrupt or DMA modes are enabled.
      (+) Monitor completion or error with HAL_GFXPAND_GetState(),
          HAL_GFXPAND_GetError(), and the user callbacks.

    [..]
      When USE_HAL_GFXPAND_REGISTER_CALLBACKS is set to 1, the user can
      dynamically register runtime callbacks with HAL_GFXPAND_RegisterCallback()
      and restore default handlers with HAL_GFXPAND_UnRegisterCallback().
  @endverbatim
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32u3xx_hal.h"
#include "stm32u3xx_hal_gfxpand.h"

#ifdef HAL_GFXPAND_MODULE_ENABLED

#if defined (GFXPAND1)

/* Private types -------------------------------------------------------------*/
/* Private constants ---------------------------------------------------------*/
/** @defgroup GFXPAND_Private_Constants GFXPAND Private Constants
  * @{
  */

/* STM32U3xx GPDMA encodes the block length as a 16-bit byte count in CBR1.BNDT. */
#define GFXPAND_DMA_MAX_BLOCK_BYTES ((uint32_t)UINT16_MAX)
#define GFXPAND_DMA_WORD_SIZE_BYTES ((uint32_t)sizeof(uint32_t))
#define GFXPAND_MAX_IMAGE_DIMENSION ((uint32_t)0xFFFU)
#define GFXPAND_SCALER_FIXED_POINT_SCALE 4096U
#define GFXPAND_FLAG_ALL       (GFXPAND_IFCR_CDPCF  | GFXPAND_IFCR_CIFNFF | GFXPAND_IFCR_COFNEF | \
                                GFXPAND_IFCR_CIFTF  | GFXPAND_IFCR_COFTF  | GFXPAND_IFCR_CDPEF  | \
                                GFXPAND_IFCR_CSPEF)
#define GFXPAND_CONTEXT_NONE        0x00000000U
#define GFXPAND_CONTEXT_POLLING     0x00000001U
#define GFXPAND_CONTEXT_IT          0x00000002U
#define GFXPAND_CONTEXT_DMA         0x00000003U
#define GFXPAND_CONTEXT_METHOD_MASK 0x00000003U
#define GFXPAND_CONTEXT_DMA_IN      0x00000010U
#define GFXPAND_CONTEXT_DMA_OUT      0x00000020U
#define GFXPAND_CONTEXT_DPC_DONE    0x00000040U
#define GFXPAND_CONTEXT_IN_DONE     0x00000080U
#define GFXPAND_CONTEXT_OUT_DONE     0x00000100U
#define GFXPAND_CONTEXT_ENDING_DMA  0x00000200U
#define GFXPAND_CONTEXT_ERROR_CB    0x00000400U
#define GFXPAND_CONTEXT_DMA_IN_ACTIVE 0x00000800U
#define GFXPAND_CONTEXT_DMA_OUT_ACTIVE 0x00001000U
/* Context stores the transfer method plus DMA ending progress bits and the
  one-shot error callback guard for the active session. */

/**
  * @}
  */

/* Private macros ------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/** @defgroup GFXPAND_Private_Functions GFXPAND Private Functions
  * @{
  */
static void GFXPAND_DMA_Error(struct __DMA_HandleTypeDef *hdma);
static void GFXPAND_WriteInputWord(GFXPAND_HandleTypeDef *hgfx, uint32_t data);
static uint32_t GFXPAND_ReadOutputWord(GFXPAND_HandleTypeDef *hgfx);
static void GFXPAND_SetCPUFIFOThresholds(GFXPAND_HandleTypeDef *hgfx);
static uint32_t GFXPAND_DrainOutputThresholdEvent(GFXPAND_HandleTypeDef *hgfx, uint32_t *poutput_data,
                                                  uint32_t output_count);
static uint32_t GFXPAND_DrainOutputResidualWords(GFXPAND_HandleTypeDef *hgfx, uint32_t *poutput_data,
                                                 uint32_t output_count);
static void GFXPAND_RestoreFIFOThresholds(GFXPAND_HandleTypeDef *hgfx);
static void GFXPAND_AbortDMAChannels(GFXPAND_HandleTypeDef *hgfx, DMA_HandleTypeDef *hdma_to_skip);
static void GFXPAND_StopHardware(GFXPAND_HandleTypeDef *hgfx, uint32_t clear_flags);
static void GFXPAND_ResetSessionContext(GFXPAND_HandleTypeDef *hgfx);
static uint32_t GFXPAND_DMA_IsEndReady(const GFXPAND_HandleTypeDef *hgfx);
static void GFXPAND_DMA_EndProcess(GFXPAND_HandleTypeDef *hgfx);
static void GFXPAND_DMA_MaybeEndProcess(GFXPAND_HandleTypeDef *hgfx);
static void GFXPAND_FinalizeSuccess(GFXPAND_HandleTypeDef *hgfx);
static void GFXPAND_FinalizeError(GFXPAND_HandleTypeDef *hgfx, uint32_t error_code,
                                  DMA_HandleTypeDef *hdma_to_skip);
static uint32_t GFXPAND_GetFIFOThresholdWords(uint32_t fifo_threshold);
static uint32_t GFXPAND_GetCurrentOutputThresholdWords(const GFXPAND_HandleTypeDef *hgfx);
static HAL_StatusTypeDef GFXPAND_ValidateDMABurstAlignment(const DMA_HandleTypeDef *hdma, uint32_t fifo_threshold,
                                                           uint32_t direction);
static HAL_StatusTypeDef GFXPAND_ValidateOutputWordCount(GFXPAND_HandleTypeDef *hgfx, uint32_t output_length);
static HAL_StatusTypeDef GFXPAND_CalculateOutputSize(const GFXPAND_HandleTypeDef *hgfx,
                                                     uint32_t *ppixel_count,
                                                     uint32_t *pbyte_count,
                                                     uint32_t *pword_count);
static void GFXPAND_SetDMATransferParent(DMA_HandleTypeDef *hdma, GFXPAND_HandleTypeDef *hgfx);
static uint32_t GFXPAND_GetMaxDMATransferWords(const DMA_HandleTypeDef *hdma);
static uint32_t GFXPAND_GetNextDMATransferWords(const DMA_HandleTypeDef *hdma, uint32_t remaining_words);
static uint32_t GFXPAND_ComputeCroppedAxis(uint32_t length, uint32_t start, uint32_t size);
static uint32_t GFXPAND_ComputeOutputBytes(uint32_t pixel_count, uint32_t output_format);
static uint32_t GFXPAND_GetA4RLEFRunEnable(uint32_t input_format, uint32_t a4rle_frun_enable);
static void GFXPAND_ApplyL6RLECLUTWorkaround(GFXPAND_HandleTypeDef *hgfx);
static HAL_StatusTypeDef GFXPAND_ConvertDMA_InputOnly(GFXPAND_HandleTypeDef *hgfx,
                                                      uint32_t *pInputData,
                                                      uint32_t InputLength);
static void GFXPAND_TransferComplete(GFXPAND_HandleTypeDef *hgfx);
static void GFXPAND_TransferError(GFXPAND_HandleTypeDef *hgfx);
static uint32_t GFXPAND_GetTerminalErrorFromISR(uint32_t isr);
static uint32_t GFXPAND_HasOutputResidualData(const GFXPAND_HandleTypeDef *hgfx);

/* Private functions ---------------------------------------------------------*/
/**
  * @brief  Write one 32-bit word to the GFXPAND input FIFO.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  data 32-bit word to write into the input data register.
  * @note   The helper clears the input FIFO not full flag after the write so
  *         CPU-driven transfers can observe a fresh FIFO status event.
  * @retval None
  */
static void GFXPAND_WriteInputWord(GFXPAND_HandleTypeDef *hgfx, uint32_t data)
{
  WRITE_REG(hgfx->Instance->IDR, data);
  WRITE_REG(hgfx->Instance->IFCR, GFXPAND_IFCR_CIFNFF);
}

/**
  * @brief  Read one 32-bit word from the GFXPAND output FIFO.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @note   OFNEF is not cleared by hardware when ODR is read, so the helper clears
  *         it after each read: OFNEF then reflects whether another word is available.
  * @retval Output FIFO 32-bit word.
  */
static uint32_t GFXPAND_ReadOutputWord(GFXPAND_HandleTypeDef *hgfx)
{
  uint32_t data = READ_REG(hgfx->Instance->ODR);

  WRITE_REG(hgfx->Instance->IFCR, GFXPAND_IFCR_COFTF | GFXPAND_IFCR_COFNEF);

  return data;
}

/**
  * @brief  Configure FIFO thresholds for CPU-serviced transfers.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @note   CPU-serviced transfers reuse the thresholds configured in the handle
  *         so polling and interrupt sessions follow the same FIFO policy as DMA.
  * @retval None
  */
static void GFXPAND_SetCPUFIFOThresholds(GFXPAND_HandleTypeDef *hgfx)
{
  GFXPAND_RestoreFIFOThresholds(hgfx);
}

/**
  * @brief  Drain one output threshold event from the FIFO.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  poutput_data Pointer to the destination output word buffer.
  * @param  output_count Number of output words still expected.
  * @note   The helper reads one threshold-sized batch, clears OFNEF after each word
  *         because hardware does not clear it on read, and clears OFTF once the
  *         whole batch has been consumed.
  * @retval Number of output words drained from the FIFO.
  */
static uint32_t GFXPAND_DrainOutputThresholdEvent(GFXPAND_HandleTypeDef *hgfx, uint32_t *poutput_data,
                                                  uint32_t output_count)
{
  uint32_t drained_words = 0U;
  uint32_t threshold_words;

  threshold_words = GFXPAND_GetCurrentOutputThresholdWords(hgfx);
  if (threshold_words == 0U)
  {
    threshold_words = 1U;
  }

  while ((drained_words < threshold_words) && (drained_words < output_count))
  {
    if (READ_BIT(hgfx->Instance->ISR, GFXPAND_ISR_OFNEF) == 0U)
    {
      break;
    }

    poutput_data[drained_words] = READ_REG(hgfx->Instance->ODR);
    WRITE_REG(hgfx->Instance->IFCR, GFXPAND_IFCR_COFNEF);
    drained_words++;
  }

  if (drained_words > 0U)
  {
    WRITE_REG(hgfx->Instance->IFCR, GFXPAND_IFCR_COFTF);
  }

  return drained_words;
}

/**
  * @brief  Drain residual output words after processing completion.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  poutput_data Pointer to the destination output word buffer.
  * @param  output_count Number of output words still expected.
  * @note   DPCF might arrive while the FIFO contains fewer words than the
  *         programmed threshold. Drain each residual OFNEF word until the FIFO
  *         becomes empty or the caller buffer is complete.
  * @retval Number of output words drained from the FIFO.
  */
static uint32_t GFXPAND_DrainOutputResidualWords(GFXPAND_HandleTypeDef *hgfx, uint32_t *poutput_data,
                                                 uint32_t output_count)
{
  uint32_t drained_words = 0U;

  while ((drained_words < output_count) && (READ_BIT(hgfx->Instance->ISR, GFXPAND_ISR_OFNEF) != 0U))
  {
    poutput_data[drained_words] = GFXPAND_ReadOutputWord(hgfx);
    drained_words++;
  }

  return drained_words;
}

/**
  * @brief  Restore FIFO thresholds from the handle initialization fields.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @note   Conversion helpers call this after CPU-serviced transfers so the
  *         peripheral returns to the user-selected FIFO threshold policy.
  * @retval None
  */
static void GFXPAND_RestoreFIFOThresholds(GFXPAND_HandleTypeDef *hgfx)
{
  MODIFY_REG(hgfx->Instance->CR, GFXPAND_CR_IFT_Msk | GFXPAND_CR_OFT_Msk,
             (((uint32_t)hgfx->Init.IFT) << GFXPAND_CR_IFT_Pos) |
             (((uint32_t)hgfx->Init.OFT) << GFXPAND_CR_OFT_Pos));
}

/**
  * @brief  Abort the linked DMA channels for the current session.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  hdma_to_skip DMA handle that must not be aborted, or NULL.
  * @retval None
  */
static void GFXPAND_AbortDMAChannels(GFXPAND_HandleTypeDef *hgfx, DMA_HandleTypeDef *hdma_to_skip)
{
  if ((hgfx->hdmain != NULL) && (hgfx->hdmain != hdma_to_skip))
  {
    (void)HAL_DMA_Abort(hgfx->hdmain);
  }

  if ((hgfx->hdmaout != NULL) && (hgfx->hdmaout != hdma_to_skip))
  {
    (void)HAL_DMA_Abort(hgfx->hdmaout);
  }
}

/**
  * @brief  Stop GFXPAND requests and clear the selected peripheral flags.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  clear_flags IFCR mask to clear after stopping the hardware.
  * @retval None
  */
static void GFXPAND_StopHardware(GFXPAND_HandleTypeDef *hgfx, uint32_t clear_flags)
{
  uint32_t cr;

  WRITE_REG(hgfx->Instance->IER, 0U);

  cr = READ_REG(hgfx->Instance->CR);
  if ((cr & GFXPAND_CR_START) != 0U)
  {
    CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_START);
  }

  CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_IDMAEN | GFXPAND_CR_ODMAEN);
  WRITE_REG(hgfx->Instance->IFCR, clear_flags);
}

/**
  * @brief  Reset transfer bookkeeping to a clean idle session context.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval None
  */
static void GFXPAND_ResetSessionContext(GFXPAND_HandleTypeDef *hgfx)
{
  hgfx->InXferCount = 0U;
  hgfx->InXferCountRemaining = 0U;
  hgfx->OutXferCount = 0U;
  hgfx->OutXferCountRemaining = 0U;
  hgfx->pInBuffPtr = NULL;
  hgfx->pOutBuffPtr = NULL;
  hgfx->Context = GFXPAND_CONTEXT_NONE;
  GFXPAND_RestoreFIFOThresholds(hgfx);
}

/**
  * @brief  Report whether the active DMA session reached its terminal state.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval 1 when DPC and all armed DMA directions completed, otherwise 0.
  */
static uint32_t GFXPAND_DMA_IsEndReady(const GFXPAND_HandleTypeDef *hgfx)
{
  uint32_t context;
  uint32_t required_context;

  context = hgfx->Context;
  if ((context & GFXPAND_CONTEXT_METHOD_MASK) != GFXPAND_CONTEXT_DMA)
  {
    return 0U;
  }

  required_context = GFXPAND_CONTEXT_DPC_DONE;

  if ((context & GFXPAND_CONTEXT_DMA_IN) != 0U)
  {
    required_context |= GFXPAND_CONTEXT_IN_DONE;
  }

  if ((context & GFXPAND_CONTEXT_DMA_OUT) != 0U)
  {
    required_context |= GFXPAND_CONTEXT_OUT_DONE;
  }

  return (((context & required_context) == required_context) ? 1U : 0U);
}

/**
  * @brief  Finalize a DMA session once DPC and DMA completions aligned.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval None
  */
static void GFXPAND_DMA_EndProcess(GFXPAND_HandleTypeDef *hgfx)
{
  GFXPAND_FinalizeSuccess(hgfx);
  GFXPAND_TransferComplete(hgfx);
}

/**
  * @brief  Finalize DMA mode only after DMA channels and hardware processing finish.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval None
  */
static void GFXPAND_DMA_MaybeEndProcess(GFXPAND_HandleTypeDef *hgfx)
{
  if (GFXPAND_DMA_IsEndReady(hgfx) != 0U)
  {
    GFXPAND_DMA_EndProcess(hgfx);
  }
}

/**
  * @brief  Finalize a completed session and return the handle to READY.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval None
  */
static void GFXPAND_FinalizeSuccess(GFXPAND_HandleTypeDef *hgfx)
{
  GFXPAND_StopHardware(hgfx, GFXPAND_FLAG_ALL);
  GFXPAND_ResetSessionContext(hgfx);
  hgfx->State = HAL_GFXPAND_STATE_READY;
}

/**
  * @brief  Finalize a failed session and leave the handle in ERROR state.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  error_code HAL error bit to OR into the handle.
  * @param  hdma_to_skip DMA handle that must not be aborted, or NULL.
  * @retval None
  */
static void GFXPAND_FinalizeError(GFXPAND_HandleTypeDef *hgfx, uint32_t error_code,
                                  DMA_HandleTypeDef *hdma_to_skip)
{
  GFXPAND_StopHardware(hgfx, GFXPAND_FLAG_ALL);
  GFXPAND_AbortDMAChannels(hgfx, hdma_to_skip);
  GFXPAND_ResetSessionContext(hgfx);
  hgfx->ErrorCode |= error_code;
  hgfx->State = HAL_GFXPAND_STATE_ERROR;
}

/**
  * @brief  Convert a FIFO threshold encoding into 32-bit words.
  * @param  fifo_threshold Encoded GFXPAND FIFO threshold.
  * @retval Threshold size in words, or 0 when the encoding is invalid.
  */
static uint32_t GFXPAND_GetFIFOThresholdWords(uint32_t fifo_threshold)
{
  uint32_t threshold_words;

  switch (fifo_threshold)
  {
    case GFXPAND_FIFO_THRESHOLD_4B:
      threshold_words = 1U;
      break;

    case GFXPAND_FIFO_THRESHOLD_8B:
      threshold_words = 2U;
      break;

    case GFXPAND_FIFO_THRESHOLD_16B:
      threshold_words = 4U;
      break;

    case GFXPAND_FIFO_THRESHOLD_32B:
      threshold_words = 8U;
      break;

    default:
      threshold_words = 0U;
      break;
  }

  return threshold_words;
}

/**
  * @brief  Return the currently programmed output FIFO threshold in words.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval Threshold size in words, or 0 when the encoding is invalid.
  */
static uint32_t GFXPAND_GetCurrentOutputThresholdWords(const GFXPAND_HandleTypeDef *hgfx)
{
  uint32_t fifo_threshold;

  fifo_threshold = READ_BIT(hgfx->Instance->CR, GFXPAND_CR_OFT_Msk) >> GFXPAND_CR_OFT_Pos;

  return GFXPAND_GetFIFOThresholdWords(fifo_threshold);
}

/**
  * @brief  Validate that the active DMA burst matches the corresponding FIFO threshold.
  * @param  hdma Pointer to the DMA handle serving the GFXPAND FIFO.
  * @param  fifo_threshold Encoded GFXPAND FIFO threshold for the served FIFO.
  * @param  direction Expected DMA direction for the served FIFO.
  * @note   GFXPAND DMA accesses the FIFOs as 32-bit words, so the peripheral-facing
  *         DMA burst length must match the FIFO threshold expressed in words.
  * @retval HAL status.
  */
static HAL_StatusTypeDef GFXPAND_ValidateDMABurstAlignment(const DMA_HandleTypeDef *hdma, uint32_t fifo_threshold,
                                                           uint32_t direction)
{
  uint32_t threshold_words;
  uint32_t burst_length;

  if (hdma == NULL)
  {
    return HAL_ERROR;
  }

  if (hdma->Init.Direction != direction)
  {
    return HAL_ERROR;
  }

  if ((hdma->Init.SrcDataWidth != DMA_SRC_DATAWIDTH_WORD) ||
      (hdma->Init.DestDataWidth != DMA_DEST_DATAWIDTH_WORD))
  {
    return HAL_ERROR;
  }

  threshold_words = GFXPAND_GetFIFOThresholdWords(fifo_threshold);
  if (threshold_words == 0U)
  {
    return HAL_ERROR;
  }

  if (direction == DMA_MEMORY_TO_PERIPH)
  {
    burst_length = hdma->Init.DestBurstLength;
  }
  else if (direction == DMA_PERIPH_TO_MEMORY)
  {
    burst_length = hdma->Init.SrcBurstLength;
  }
  else
  {
    return HAL_ERROR;
  }

  if (burst_length == 0U)
  {
    return HAL_ERROR;
  }

  if (burst_length != threshold_words)
  {
    return HAL_ERROR;
  }

  return HAL_OK;
}

/**
  * @brief  Validate the user-provided output buffer size against the configuration.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  output_length Number of 32-bit words provided by the caller.
  * @note   HAL output buffer lengths are expressed in 32-bit words, even when
  *         the selected output format packs pixels as nibbles or sub-words.
  * @retval HAL status.
  */
static HAL_StatusTypeDef GFXPAND_ValidateOutputWordCount(GFXPAND_HandleTypeDef *hgfx, uint32_t output_length)
{
  uint32_t expected_words;

  if (GFXPAND_CalculateOutputSize(hgfx, NULL, NULL, &expected_words) != HAL_OK)
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
    return HAL_ERROR;
  }

  if (output_length != expected_words)
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
    return HAL_ERROR;
  }

  return HAL_OK;
}

/**
  * @brief  Bind a DMA handle back to the active GFXPAND handle.
  * @param  hdma DMA handle to update, or NULL.
  * @param  hgfx GFXPAND handle that owns the transfer.
  * @retval None.
  */
static void GFXPAND_SetDMATransferParent(DMA_HandleTypeDef *hdma, GFXPAND_HandleTypeDef *hgfx)
{
  if (hdma != NULL)
  {
    hdma->Parent = hgfx;
  }
}

/**
  * @brief  Return the maximum GFXPAND DMA chunk length in 32-bit words.
  * @param  hdma Pointer to the DMA handle used for the transfer.
  * @note   STM32U3xx GPDMA programs the block length through the 16-bit byte
  *         counter CBR1.BNDT. GFXPAND DMA buffers carry 32-bit words, so only
  *         whole-word chunks are valid.
  *         Non-terminal chunks are rounded down to the active burst length so
  *         the chained restart keeps the validated FIFO threshold alignment.
  * @retval Maximum number of words accepted by one DMA start.
  */
static uint32_t GFXPAND_GetMaxDMATransferWords(const DMA_HandleTypeDef *hdma)
{
  uint32_t max_transfer_words;
  uint32_t burst_length;

  max_transfer_words = (GFXPAND_DMA_MAX_BLOCK_BYTES / GFXPAND_DMA_WORD_SIZE_BYTES);
  burst_length = 1U;

  if (hdma != NULL)
  {
    if (hdma->Init.Direction == DMA_MEMORY_TO_PERIPH)
    {
      burst_length = hdma->Init.DestBurstLength;
    }
    else if (hdma->Init.Direction == DMA_PERIPH_TO_MEMORY)
    {
      burst_length = hdma->Init.SrcBurstLength;
    }
    else
    {
      /* Nothing to do */
    }
  }

  if (burst_length == 0U)
  {
    burst_length = 1U;
  }

  if ((burst_length > 1U) && (max_transfer_words > burst_length))
  {
    max_transfer_words -= (max_transfer_words % burst_length);
  }

  return max_transfer_words;
}

/**
  * @brief  Clamp a remaining word count to one DMA block.
  * @param  hdma Pointer to the DMA handle used for the transfer.
  * @param  remaining_words Number of 32-bit words still pending.
  * @retval Number of words to start in the next DMA chunk.
  */
static uint32_t GFXPAND_GetNextDMATransferWords(const DMA_HandleTypeDef *hdma, uint32_t remaining_words)
{
  uint32_t max_transfer_words;

  max_transfer_words = GFXPAND_GetMaxDMATransferWords(hdma);

  return (remaining_words > max_transfer_words) ? max_transfer_words : remaining_words;
}

/**
  * @brief  Compute the cropped input span of one image axis.
  * @param  length Full image width or height in pixels.
  * @param  start Number of skipped pixels or lines at the beginning.
  * @param  size Requested emitted pixels or lines.
  * @retval Cropped axis size after applying the RM rules.
  */
static uint32_t GFXPAND_ComputeCroppedAxis(uint32_t length, uint32_t start, uint32_t size)
{
  uint32_t requested_size;
  uint32_t remaining;

  if (start > length)
  {
    return 0U;
  }

  requested_size = (size == 0U) ? length : size;
  remaining = length - start;

  return (requested_size > remaining) ? remaining : requested_size;
}

/**
  * @brief  Convert an emitted pixel count into the output byte count.
  * @param  pixel_count Number of emitted pixels.
  * @param  output_format Selected GFXPAND output format.
  * @retval Number of output bytes, including A4 nibble padding.
  */
static uint32_t GFXPAND_ComputeOutputBytes(uint32_t pixel_count, uint32_t output_format)
{
  uint32_t byte_count;

  switch (output_format)
  {
    case GFXPAND_OUTPUT_FORMAT_A4:
      byte_count = (pixel_count + 1U) / 2U;
      break;

    case GFXPAND_OUTPUT_FORMAT_RGB565:
      byte_count = pixel_count * 2U;
      break;

    case GFXPAND_OUTPUT_FORMAT_RGB888:
      byte_count = pixel_count * 3U;
      break;

    case GFXPAND_OUTPUT_FORMAT_ARGB8888:
      byte_count = pixel_count * 4U;
      break;

    default:
      byte_count = 0U;
      break;
  }

  return byte_count;
}

/**
  * @brief  Select the optional A4RLE F-RUN configuration.
  * @param  input_format GFXPAND input format value.
  * @param  a4rle_frun_enable A4RLE F-RUN selection.
  * @note   When disabled, 0xF coding uses A4RLE_OP_ALPHA. When enabled, 0xF
  *         coding uses A4RLE_OP_F_RUN. The bit is cleared for non-A4RLE modes.
  * @retval A4RLE F-RUN register value.
  */
static uint32_t GFXPAND_GetA4RLEFRunEnable(uint32_t input_format, uint32_t a4rle_frun_enable)
{
  return ((input_format == GFXPAND_INPUT_FORMAT_A4RLE) &&
          (a4rle_frun_enable == GFXPAND_A4RLE_FRUN_ENABLE)) ? GFXPAND_ICFGR_A4RLEFREN : 0U;
}

/**
  * @brief  Rewrite all CLUT entries to work around the L6RLE selection erratum.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval None
  */
static void GFXPAND_ApplyL6RLECLUTWorkaround(GFXPAND_HandleTypeDef *hgfx)
{
  uint32_t index;
  uint32_t clut_entry;

  for (index = 0U; index < 64U; index++)
  {
    clut_entry = READ_REG(hgfx->Instance->CLUT[index]);
    WRITE_REG(hgfx->Instance->CLUT[index], clut_entry);
  }
}

/**
  * @brief  Check whether the input format bypasses the output PFC.
  * @param  input_format GFXPAND input format value.
  * @retval 1 when the input stream is uncompressed, otherwise 0.
  */
static uint32_t GFXPAND_IsUncompressedInputFormat(uint32_t input_format)
{
  return ((input_format >= GFXPAND_INPUT_FORMAT_UNCOMPRESSED_8BPP) &&
          (input_format <= GFXPAND_INPUT_FORMAT_UNCOMPRESSED_32BPP)) ? 1U : 0U;
}

/**
  * @brief  Convert an emitted pixel count into bypass output bytes.
  * @param  pixel_count Number of emitted pixels.
  * @param  input_format Selected uncompressed input format.
  * @retval Number of output bytes in bypass mode.
  */
static uint32_t GFXPAND_ComputeBypassOutputBytes(uint32_t pixel_count, uint32_t input_format)
{
  uint32_t byte_count;

  switch (input_format)
  {
    case GFXPAND_INPUT_FORMAT_UNCOMPRESSED_8BPP:
      byte_count = pixel_count;
      break;

    case GFXPAND_INPUT_FORMAT_UNCOMPRESSED_16BPP:
      byte_count = pixel_count * 2U;
      break;

    case GFXPAND_INPUT_FORMAT_UNCOMPRESSED_24BPP:
      byte_count = pixel_count * 3U;
      break;

    case GFXPAND_INPUT_FORMAT_UNCOMPRESSED_32BPP:
      byte_count = pixel_count * 4U;
      break;

    default:
      byte_count = 0U;
      break;
  }

  return byte_count;
}

/**
  * @brief  Notify the user that a GFXPAND transfer completed.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @note   Runtime registered callbacks are preferred when enabled; otherwise
  *         the weak default completion callback is invoked.
  * @retval None
  */
static void GFXPAND_TransferComplete(GFXPAND_HandleTypeDef *hgfx)
{
#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
  if (hgfx->DataProcessingCompleteCallback != NULL)
  {
    hgfx->DataProcessingCompleteCallback(hgfx);
  }
  else
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */
  {
    HAL_GFXPAND_DataProcessingCompleteCallback(hgfx);
  }
}

/**
  * @brief  Notify the user that a GFXPAND transfer failed.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @note   Runtime registered callbacks are preferred when enabled; otherwise
  *         the weak default error callback is invoked.
  * @retval None
  */
static void GFXPAND_TransferError(GFXPAND_HandleTypeDef *hgfx)
{
  if ((hgfx->Context & GFXPAND_CONTEXT_ERROR_CB) != 0U)
  {
    return;
  }

  hgfx->Context |= GFXPAND_CONTEXT_ERROR_CB;

#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
  if (hgfx->ErrorCallback != NULL)
  {
    hgfx->ErrorCallback(hgfx);
  }
  else
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */
  {
    HAL_GFXPAND_ErrorCallback(hgfx);
  }
}

/**
  * @brief  Translate terminal ISR flags into a HAL error code.
  * @param  isr Snapshot of the GFXPAND ISR register.
  * @note   DPCF only reports that START cleared. The terminal reason must still
  *         be classified from the latched processing error flags.
  * @retval HAL error code, or HAL_GFXPAND_ERROR_NONE when no processing error is latched.
  */
static uint32_t GFXPAND_GetTerminalErrorFromISR(uint32_t isr)
{
  uint32_t error_code = HAL_GFXPAND_ERROR_NONE;

  if ((isr & GFXPAND_ISR_DPEF) != 0U)
  {
    error_code = HAL_GFXPAND_ERROR_DATA_PROCESSING;
  }
  else if ((isr & GFXPAND_ISR_SPEF) != 0U)
  {
    error_code = HAL_GFXPAND_ERROR_SKIPPER;
  }
  else
  {
    /* Nothing to do */
  }

  return error_code;
}

/**
  * @brief  Report whether the output FIFO still contains unread data.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @retval 1 when output data remain latched in the FIFO, otherwise 0.
  */
static uint32_t GFXPAND_HasOutputResidualData(const GFXPAND_HandleTypeDef *hgfx)
{
  uint32_t isr;

  isr = hgfx->Instance->ISR;

  return (((isr & GFXPAND_ISR_OFNEF) != 0U) || ((isr & GFXPAND_ISR_OFTF) != 0U)) ? 1U : 0U;
}

/* Private DMA transfer callbacks --------------------------------------------*/

/**
  * @brief  DMA input (input) transfer-complete callback.
  * @param  hdma Pointer to the DMA handle whose Parent references the GFXPAND handle.
  * @note   Restarts the next chunk when the transfer is larger than a single DMA
  *         block, otherwise finalizes the input side of the operation.
  * @retval None
  */
static void GFXPAND_DMA_InCplt(struct __DMA_HandleTypeDef *hdma)
{
  GFXPAND_HandleTypeDef *hgfx = (GFXPAND_HandleTypeDef *)hdma->Parent;
  uint32_t input_chunk;

  if ((hgfx == NULL) || (hgfx->State != HAL_GFXPAND_STATE_BUSY) ||
      ((hgfx->Context & GFXPAND_CONTEXT_METHOD_MASK) != GFXPAND_CONTEXT_DMA) ||
      ((hgfx->Context & GFXPAND_CONTEXT_DMA_IN) == 0U) || (hgfx->hdmain != hdma))
  {
    return;
  }

  if ((hgfx->Context & GFXPAND_CONTEXT_ENDING_DMA) != 0U)
  {
    hgfx->Context &= ~GFXPAND_CONTEXT_DMA_IN_ACTIVE;
    hgfx->InXferCount = 0U;
    hgfx->InXferCountRemaining = 0U;
    hgfx->Context |= GFXPAND_CONTEXT_IN_DONE;
    GFXPAND_DMA_MaybeEndProcess(hgfx);
    return;
  }

  if (hgfx->InXferCountRemaining > 0U)
  {
    input_chunk = GFXPAND_GetNextDMATransferWords(hgfx->hdmain, hgfx->InXferCountRemaining);

    if ((hgfx->State != HAL_GFXPAND_STATE_BUSY) ||
        ((hgfx->Context & GFXPAND_CONTEXT_METHOD_MASK) != GFXPAND_CONTEXT_DMA) ||
        ((hgfx->Context & (GFXPAND_CONTEXT_DMA_IN | GFXPAND_CONTEXT_ENDING_DMA)) != GFXPAND_CONTEXT_DMA_IN))
    {
      return;
    }

    if (HAL_DMA_Start_IT(hgfx->hdmain, (uint32_t)hgfx->pInBuffPtr, (uint32_t)&hgfx->Instance->IDR,
                         input_chunk * GFXPAND_DMA_WORD_SIZE_BYTES) != HAL_OK)
    {
      GFXPAND_DMA_Error(hdma);
      return;
    }

    hgfx->Context |= GFXPAND_CONTEXT_DMA_IN_ACTIVE;
    hgfx->pInBuffPtr += input_chunk;
    hgfx->InXferCountRemaining -= input_chunk;
  }
  else
  {
    hgfx->Context &= ~GFXPAND_CONTEXT_DMA_IN_ACTIVE;
    hgfx->InXferCount = 0U;
    hgfx->Context |= GFXPAND_CONTEXT_IN_DONE;
    GFXPAND_DMA_MaybeEndProcess(hgfx);
  }
}

/**
  * @brief  DMA output (output) transfer-complete callback.
  * @param  hdma Pointer to the DMA handle whose Parent references the GFXPAND handle.
  * @note   Restarts the next chunk when the transfer is larger than a single DMA
  *         block, otherwise finalizes the output side of the operation.
  *         The next chunk is also restarted after the data processing complete
  *         event: the last pixels can still be pending in the output FIFO, which
  *         keeps its DMA request active until ODMAEN is cleared.
  * @retval None
  */
static void GFXPAND_DMA_OutCplt(struct __DMA_HandleTypeDef *hdma)
{
  GFXPAND_HandleTypeDef *hgfx = (GFXPAND_HandleTypeDef *)hdma->Parent;
  uint32_t output_chunk;

  if ((hgfx == NULL) || (hgfx->State != HAL_GFXPAND_STATE_BUSY) ||
      ((hgfx->Context & GFXPAND_CONTEXT_METHOD_MASK) != GFXPAND_CONTEXT_DMA) ||
      ((hgfx->Context & GFXPAND_CONTEXT_DMA_OUT) == 0U) || (hgfx->hdmaout != hdma))
  {
    return;
  }

  if (hgfx->OutXferCountRemaining > 0U)
  {
    output_chunk = GFXPAND_GetNextDMATransferWords(hgfx->hdmaout, hgfx->OutXferCountRemaining);

    if (HAL_DMA_Start_IT(hgfx->hdmaout, (uint32_t)&hgfx->Instance->ODR, (uint32_t)hgfx->pOutBuffPtr,
                         output_chunk * GFXPAND_DMA_WORD_SIZE_BYTES) != HAL_OK)
    {
      GFXPAND_DMA_Error(hdma);
      return;
    }

    hgfx->Context |= GFXPAND_CONTEXT_DMA_OUT_ACTIVE;
    hgfx->pOutBuffPtr += output_chunk;
    hgfx->OutXferCountRemaining -= output_chunk;
  }
  else
  {
    hgfx->Context &= ~GFXPAND_CONTEXT_DMA_OUT_ACTIVE;
    hgfx->OutXferCount = 0U;
    hgfx->Context |= GFXPAND_CONTEXT_OUT_DONE;
    GFXPAND_DMA_MaybeEndProcess(hgfx);
  }
}

/**
  * @brief  Handle a DMA error reported by either GFXPAND DMA channel.
  * @param  hdma Pointer to the DMA handle whose Parent references the GFXPAND handle.
  * @note   The helper disables further DMA and interrupt activity, moves the
  *         handle to error state and forwards the event through the common
  *         transfer error callback path.
  * @retval None
  */
static void GFXPAND_DMA_Error(struct __DMA_HandleTypeDef *hdma)
{
  GFXPAND_HandleTypeDef *hgfx = (GFXPAND_HandleTypeDef *)hdma->Parent;

  if ((hgfx == NULL) || (hgfx->State != HAL_GFXPAND_STATE_BUSY) ||
      ((hgfx->Context & GFXPAND_CONTEXT_METHOD_MASK) != GFXPAND_CONTEXT_DMA) ||
      ((hgfx->hdmain != hdma) && (hgfx->hdmaout != hdma)))
  {
    return;
  }

  GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_DMA, hdma);

  /* Call error callback */
  GFXPAND_TransferError(hgfx);
}

/**
  * @brief  Compute scaler step and phase from an input span and a requested output span.
  * @param  input_count Cropped input width or height in pixels.
  * @param  output_count Requested output width or height in pixels.
  * @param  pstep Pointer to store the computed scaler step minus one.
  * @param  pphase Pointer to store the computed scaler phase.
  * @retval HAL status.
  */
static HAL_StatusTypeDef GFXPAND_ComputeScalerFromOutputSize(uint32_t input_count,
                                                             uint32_t output_count,
                                                             uint32_t *pstep,
                                                             uint32_t *pphase)
{
  uint32_t step_fp;

  if ((pstep == NULL) || (pphase == NULL))
  {
    return HAL_ERROR;
  }

  if ((input_count == 0U) || (output_count == 0U))
  {
    return HAL_ERROR;
  }

  if (output_count > input_count)
  {
    return HAL_ERROR;
  }

  /*
   * With a zero phase, the scaler emits ceil(input_count * (step + 1) / 4096) samples.
   * step + 1 = floor(output_count * 4096 / input_count) emits exactly output_count samples
   * because input_count <= 4096, and a x1.0 ratio gives step + 1 = 4096.
   * Products stay below 2^24 because both counts are 12-bit values.
   */
  step_fp = (output_count * GFXPAND_SCALER_FIXED_POINT_SCALE) / input_count;

  *pstep = step_fp - 1U;
  *pphase = 0U;

  return HAL_OK;
}

/**
  * @}
  */

/**
  * @brief  Initialize the GFXPAND peripheral according to the specified parameters.
  * @param  hgfx Pointer to GFXPAND handle
  * @note   Cropping and scaling are disabled by default and must be configured
  *         through their dedicated APIs after initialization.
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_Init(GFXPAND_HandleTypeDef *hgfx)
{
  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  /* Check parameters */
  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(IS_GFXPAND_INPUT_FORMAT(hgfx->Init.InputFormat));
  assert_param(IS_GFXPAND_A4RLE_FRUN(hgfx->Init.A4RLEFRunEnable));
  assert_param(IS_GFXPAND_OUTPUT_FORMAT(hgfx->Init.OutputFormat));
  assert_param(IS_GFXPAND_FIFO_THRESHOLD(hgfx->Init.IFT));
  assert_param(IS_GFXPAND_FIFO_THRESHOLD(hgfx->Init.OFT));
  assert_param(IS_GFXPAND_IMAGE_SIZE(hgfx->Init.ImageWidth));
  assert_param(IS_GFXPAND_IMAGE_SIZE(hgfx->Init.ImageHeight));
  assert_param(IS_GFXPAND_ALPHA_POSITION(hgfx->Init.AlphaPosition));
  assert_param(IS_GFXPAND_RED_BLUE_SWAP(hgfx->Init.RedBlueSwap));
  assert_param(IS_GFXPAND_ALPHA_INVERTED(hgfx->Init.AlphaInverted));

  if (hgfx->State == HAL_GFXPAND_STATE_RESET)
  {
    hgfx->Lock = HAL_UNLOCKED;
  }

#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
  if (hgfx->State == HAL_GFXPAND_STATE_RESET)
  {
    /* MSP callbacks registered in RESET state are kept; NULL ones get their default below */
    hgfx->DataProcessingCompleteCallback = HAL_GFXPAND_DataProcessingCompleteCallback;
    hgfx->ErrorCallback = HAL_GFXPAND_ErrorCallback;
  }

  if (hgfx->MspInitCallback == NULL)
  {
    hgfx->MspInitCallback = HAL_GFXPAND_MspInit;
  }
  if (hgfx->DataProcessingCompleteCallback == NULL)
  {
    hgfx->DataProcessingCompleteCallback = HAL_GFXPAND_DataProcessingCompleteCallback;
  }
  if (hgfx->ErrorCallback == NULL)
  {
    hgfx->ErrorCallback = HAL_GFXPAND_ErrorCallback;
  }
  if (hgfx->MspDeInitCallback == NULL)
  {
    hgfx->MspDeInitCallback = HAL_GFXPAND_MspDeInit;
  }
  hgfx->MspInitCallback(hgfx);
#else
  HAL_GFXPAND_MspInit(hgfx);
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */

  /* Ensure the peripheral is stopped before programming read-only-while-started registers. */
  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_START);
  }
  CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_IDMAEN | GFXPAND_CR_ODMAEN);
  WRITE_REG(hgfx->Instance->IER, 0U);
  WRITE_REG(hgfx->Instance->IFCR, GFXPAND_FLAG_ALL);

  /* Configure FIFO thresholds */
  MODIFY_REG(hgfx->Instance->CR,
             GFXPAND_CR_IFT_Msk | GFXPAND_CR_OFT_Msk,
             (((uint32_t)hgfx->Init.IFT) << GFXPAND_CR_IFT_Pos) |
             (((uint32_t)hgfx->Init.OFT) << GFXPAND_CR_OFT_Pos));

  /* Configure input format and the optional A4RLE F-RUN extension. */
  MODIFY_REG(hgfx->Instance->ICFGR,
             GFXPAND_ICFGR_MODE | GFXPAND_ICFGR_A4RLEFREN,
             hgfx->Init.InputFormat |
             GFXPAND_GetA4RLEFRunEnable(hgfx->Init.InputFormat, hgfx->Init.A4RLEFRunEnable));

  /* Configure output format and pixel channel modifiers. */
  MODIFY_REG(hgfx->Instance->OCFGR,
             GFXPAND_OCFGR_MODE | GFXPAND_OCFGR_APOS | GFXPAND_OCFGR_RBS | GFXPAND_OCFGR_AI,
             hgfx->Init.OutputFormat | hgfx->Init.AlphaPosition |
             hgfx->Init.RedBlueSwap | hgfx->Init.AlphaInverted);

  /* Configure image size */
  hgfx->Instance->IHWR = ((hgfx->Init.ImageHeight & 0xFFFU) << 16) | (hgfx->Init.ImageWidth & 0xFFFU);

  /* Disable optional crop and scaler processing until explicitly configured. */
  WRITE_REG(hgfx->Instance->HSR, 0U);
  WRITE_REG(hgfx->Instance->VSR, 0U);
  CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_SEN);
  WRITE_REG(hgfx->Instance->SSR, 0U);
  WRITE_REG(hgfx->Instance->SPR, 0U);
  hgfx->ScaleOutputWidth = 0U;
  hgfx->ScaleOutputHeight = 0U;

  /* Clear error code */
  hgfx->ErrorCode = HAL_GFXPAND_ERROR_NONE;
  hgfx->Context = GFXPAND_CONTEXT_NONE;

  /* Set state */
  hgfx->State = HAL_GFXPAND_STATE_READY;

  return HAL_OK;
}
/**
  * @brief  De-initialize the GFXPAND peripheral.
  * @param  hgfx Pointer to GFXPAND handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_DeInit(GFXPAND_HandleTypeDef *hgfx)
{
  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  /* Check the parameters */
  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));

  /* Lock the process */
  __HAL_LOCK(hgfx);

  /* Stop GFXPAND activity before forcing the peripheral reset. */
  WRITE_REG(hgfx->Instance->IER, 0U);
  CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_IDMAEN | GFXPAND_CR_ODMAEN);
  CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_START);

  /* Abort and de-initialize the DMA channels while registers are still accessible. */
  if (hgfx->hdmain != NULL)
  {
    (void)HAL_DMA_Abort(hgfx->hdmain);
    (void)HAL_DMA_DeInit(hgfx->hdmain);
  }
  if (hgfx->hdmaout != NULL)
  {
    (void)HAL_DMA_Abort(hgfx->hdmaout);
    (void)HAL_DMA_DeInit(hgfx->hdmaout);
  }

  /* Restore documented hardware reset values, including OCFGR default ARGB8888 mode. */
  __HAL_RCC_GFXPAND_FORCE_RESET();
  __HAL_RCC_GFXPAND_RELEASE_RESET();

  /* Call MSP DeInit */
#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
  if (hgfx->MspDeInitCallback == NULL)
  {
    hgfx->MspDeInitCallback = HAL_GFXPAND_MspDeInit;
  }
  hgfx->MspDeInitCallback(hgfx);
#else
  HAL_GFXPAND_MspDeInit(hgfx);
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */

  /* Reset state and error code */
  hgfx->State = HAL_GFXPAND_STATE_RESET;
  hgfx->ErrorCode = HAL_GFXPAND_ERROR_NONE;
  hgfx->Context = GFXPAND_CONTEXT_NONE;
  hgfx->InXferCount = 0U;
  hgfx->InXferCountRemaining = 0U;
  hgfx->OutXferCount = 0U;
  hgfx->OutXferCountRemaining = 0U;
  hgfx->pInBuffPtr = NULL;
  hgfx->pOutBuffPtr = NULL;
  hgfx->ScaleOutputWidth = 0U;
  hgfx->ScaleOutputHeight = 0U;

  /* Unlock the process */
  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Configure the GFXPAND input format at runtime.
  * @param  hgfx Pointer to GFXPAND handle
  * @param  InputFormat Input format @ref GFXPAND_INPUT_FORMAT
  * @note   When disabled, 0xF coding uses A4RLE_OP_ALPHA. When enabled, 0xF
  *         coding uses A4RLE_OP_F_RUN. The setting is taken from
  *         hgfx->Init.A4RLEFRunEnable and is cleared for non-A4RLE modes.
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_ConfigInput(GFXPAND_HandleTypeDef *hgfx, uint32_t InputFormat)
{
  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(IS_GFXPAND_INPUT_FORMAT(InputFormat));
  assert_param(IS_GFXPAND_A4RLE_FRUN(hgfx->Init.A4RLEFRunEnable));

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  /* Input configuration register is read-only when START bit is set */
  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  MODIFY_REG(hgfx->Instance->ICFGR,
             GFXPAND_ICFGR_MODE | GFXPAND_ICFGR_A4RLEFREN,
             InputFormat | GFXPAND_GetA4RLEFRunEnable(InputFormat, hgfx->Init.A4RLEFRunEnable));

  hgfx->Init.InputFormat = InputFormat;

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Configure the GFXPAND output format at runtime.
  * @param  hgfx Pointer to GFXPAND handle
  * @param  OutputFormat Output format @ref GFXPAND_OUTPUT_FORMAT
  * @param  AlphaPosition Alpha position.
  * @param  RedBlueSwap Red/Blue swap.
  * @param  AlphaInverted Alpha inversion.
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_ConfigOutput(GFXPAND_HandleTypeDef *hgfx,
                                           uint32_t OutputFormat,
                                           uint32_t AlphaPosition,
                                           uint32_t RedBlueSwap,
                                           uint32_t AlphaInverted)
{
  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(IS_GFXPAND_OUTPUT_FORMAT(OutputFormat));
  assert_param(IS_GFXPAND_ALPHA_POSITION(AlphaPosition));
  assert_param(IS_GFXPAND_RED_BLUE_SWAP(RedBlueSwap));
  assert_param(IS_GFXPAND_ALPHA_INVERTED(AlphaInverted));

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  /* Output configuration register is read-only when START bit is set */
  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  MODIFY_REG(hgfx->Instance->OCFGR,
             GFXPAND_OCFGR_MODE | GFXPAND_OCFGR_APOS | GFXPAND_OCFGR_RBS | GFXPAND_OCFGR_AI,
             OutputFormat | AlphaPosition | RedBlueSwap | AlphaInverted);

  hgfx->Init.OutputFormat = OutputFormat;
  hgfx->Init.AlphaPosition = AlphaPosition;
  hgfx->Init.RedBlueSwap = RedBlueSwap;
  hgfx->Init.AlphaInverted = AlphaInverted;

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Configure the GFXPAND image size from an init structure.
  * @param  hgfx Pointer to GFXPAND handle
  * @param  pInit Pointer to initialization parameters
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_ConfigImage(GFXPAND_HandleTypeDef *hgfx,
                                          const GFXPAND_InitTypeDef *pInit)
{
  if ((hgfx == NULL) || (pInit == NULL))
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(IS_GFXPAND_IMAGE_SIZE(pInit->ImageWidth));
  assert_param(IS_GFXPAND_IMAGE_SIZE(pInit->ImageHeight));

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  /* Registers are read-only when START bit is set */
  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  /* Reset optional crop and scaler processing for the new image geometry. */
  hgfx->Instance->IHWR = ((pInit->ImageHeight & 0xFFFU) << 16) | (pInit->ImageWidth & 0xFFFU);
  WRITE_REG(hgfx->Instance->HSR, 0U);
  WRITE_REG(hgfx->Instance->VSR, 0U);
  CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_SEN);
  WRITE_REG(hgfx->Instance->SSR, 0U);
  WRITE_REG(hgfx->Instance->SPR, 0U);

  hgfx->Init.ImageWidth = pInit->ImageWidth;
  hgfx->Init.ImageHeight = pInit->ImageHeight;
  hgfx->ScaleOutputWidth = 0U;
  hgfx->ScaleOutputHeight = 0U;

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Configure the GFXPAND crop rectangle.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  CropHStart Horizontal crop start pixel.
  * @param  CropHSize Horizontal crop size in pixels.
  * @param  CropVStart Vertical crop start line.
  * @param  CropVSize Vertical crop size in lines.
  * @note   CropHStart must be lower than the image width and CropVStart lower than the
  *         image height: on silicon, a start equal to the image width is carried over into
  *         the next lines, and a start equal to the image height raises a skipper error,
  *         so a crop that emits no pixel is not supported.
  * @retval HAL status.
  */
HAL_StatusTypeDef HAL_GFXPAND_ConfigCrop(GFXPAND_HandleTypeDef *hgfx,
                                         uint32_t CropHStart,
                                         uint32_t CropHSize,
                                         uint32_t CropVStart,
                                         uint32_t CropVSize)
{
  uint32_t cropped_width;
  uint32_t cropped_height;
  uint32_t hstep;
  uint32_t vstep;
  uint32_t hphase;
  uint32_t vphase;

  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(CropHStart <= GFXPAND_MAX_IMAGE_DIMENSION);
  assert_param(CropHSize <= GFXPAND_MAX_IMAGE_DIMENSION);
  assert_param(CropVStart <= GFXPAND_MAX_IMAGE_DIMENSION);
  assert_param(CropVSize <= GFXPAND_MAX_IMAGE_DIMENSION);

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  if ((CropHStart >= hgfx->Init.ImageWidth) || (CropVStart >= hgfx->Init.ImageHeight))
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
    return HAL_ERROR;
  }

  __HAL_LOCK(hgfx);

  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  cropped_width = GFXPAND_ComputeCroppedAxis(hgfx->Init.ImageWidth, CropHStart, CropHSize);
  cropped_height = GFXPAND_ComputeCroppedAxis(hgfx->Init.ImageHeight, CropVStart, CropVSize);

  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_SEN) != 0U)
  {
    if ((GFXPAND_ComputeScalerFromOutputSize(cropped_width, hgfx->ScaleOutputWidth, &hstep, &hphase) != HAL_OK) ||
        (GFXPAND_ComputeScalerFromOutputSize(cropped_height, hgfx->ScaleOutputHeight, &vstep, &vphase) != HAL_OK))
    {
      hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
      __HAL_UNLOCK(hgfx);
      return HAL_ERROR;
    }

    hgfx->Instance->SSR = ((vstep & 0xFFFU) << 16) | (hstep & 0xFFFU);
    hgfx->Instance->SPR = ((vphase & 0xFFFU) << 16) | (hphase & 0xFFFU);
  }

  hgfx->Instance->HSR = ((CropHSize & 0xFFFU) << 16) | (CropHStart & 0xFFFU);
  hgfx->Instance->VSR = ((CropVSize & 0xFFFU) << 16) | (CropVStart & 0xFFFU);
  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Configure and enable the GFXPAND scaler.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  OutputHeight Requested emitted output height in pixels.
  * @param  OutputWidth Requested emitted output width in pixels.
  * @retval HAL status.
  */
HAL_StatusTypeDef HAL_GFXPAND_ConfigScale(GFXPAND_HandleTypeDef *hgfx,
                                          uint32_t OutputHeight,
                                          uint32_t OutputWidth)
{
  uint32_t hsr;
  uint32_t vsr;
  uint32_t cropped_width;
  uint32_t cropped_height;
  uint32_t hstep;
  uint32_t vstep;
  uint32_t hphase;
  uint32_t vphase;

  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param((OutputHeight > 0U) && (OutputHeight <= GFXPAND_MAX_IMAGE_DIMENSION));
  assert_param((OutputWidth > 0U) && (OutputWidth <= GFXPAND_MAX_IMAGE_DIMENSION));

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  hsr = READ_REG(hgfx->Instance->HSR);
  vsr = READ_REG(hgfx->Instance->VSR);
  cropped_width = GFXPAND_ComputeCroppedAxis(hgfx->Init.ImageWidth,
                                             hsr & GFXPAND_MAX_IMAGE_DIMENSION,
                                             hsr >> 16);
  cropped_height = GFXPAND_ComputeCroppedAxis(hgfx->Init.ImageHeight,
                                              vsr & GFXPAND_MAX_IMAGE_DIMENSION,
                                              vsr >> 16);

  if ((GFXPAND_ComputeScalerFromOutputSize(cropped_width, OutputWidth, &hstep, &hphase) != HAL_OK) ||
      (GFXPAND_ComputeScalerFromOutputSize(cropped_height, OutputHeight, &vstep, &vphase) != HAL_OK))
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_SEN);
  hgfx->Instance->SSR = ((vstep & 0xFFFU) << 16) | (hstep & 0xFFFU);
  hgfx->Instance->SPR = ((vphase & 0xFFFU) << 16) | (hphase & 0xFFFU);
  hgfx->ScaleOutputHeight = OutputHeight;
  hgfx->ScaleOutputWidth = OutputWidth;

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}
/**
  * @brief  Set FIFO thresholds for input and output.
  * @param  hgfx Pointer to GFXPAND handle
  * @param  IFT Input FIFO threshold
  * @param  OFT Output FIFO threshold
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_SetFifoThresholds(GFXPAND_HandleTypeDef *hgfx,
                                                GFXPAND_FIFOThresholdTypeDef IFT,
                                                GFXPAND_FIFOThresholdTypeDef OFT)
{
  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(IS_GFXPAND_FIFO_THRESHOLD(IFT));
  assert_param(IS_GFXPAND_FIFO_THRESHOLD(OFT));

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  MODIFY_REG(hgfx->Instance->CR,
             GFXPAND_CR_IFT_Msk | GFXPAND_CR_OFT_Msk,
             (((uint32_t)IFT) << GFXPAND_CR_IFT_Pos) |
             (((uint32_t)OFT) << GFXPAND_CR_OFT_Pos));

  hgfx->Init.IFT = IFT;
  hgfx->Init.OFT = OFT;

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Reset the GFXPAND CLUT.
  * @param  hgfx Pointer to GFXPAND handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_ResetCLUT(GFXPAND_HandleTypeDef *hgfx)
{
  if (hgfx == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  /* CLUT not accessible when START bit is set */
  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_RSTCLUT);

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Configure CLUT entries.
  * @param  hgfx Pointer to GFXPAND handle
  * @param  pCLUT Pointer to CLUT data array (ARGB8888 format)
  * @param  NumEntries Number of entries to write
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_ConfigCLUT(GFXPAND_HandleTypeDef *hgfx,
                                         const uint32_t *pCLUT,
                                         uint32_t NumEntries)
{
  uint32_t i;

  if ((hgfx == NULL) || (pCLUT == NULL))
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(NumEntries <= 64U);

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  /* CLUT not accessible when START bit is set */
  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  for (i = 0U; i < NumEntries; i++)
  {
    hgfx->Instance->CLUT[i] = pCLUT[i];
  }

  if (hgfx->Init.InputFormat == GFXPAND_INPUT_FORMAT_L6RLE)
  {
    GFXPAND_ApplyL6RLECLUTWorkaround(hgfx);
  }

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Read CLUT entries.
  * @param  hgfx Pointer to GFXPAND handle.
  * @param  pCLUT Pointer to the destination CLUT data array.
  * @param  NumEntries Number of entries to read.
  * @retval HAL status.
  */
HAL_StatusTypeDef HAL_GFXPAND_ReadCLUT(GFXPAND_HandleTypeDef *hgfx,
                                       uint32_t *pCLUT,
                                       uint32_t NumEntries)
{
  uint32_t index;

  if ((hgfx == NULL) || (pCLUT == NULL))
  {
    return HAL_ERROR;
  }

  assert_param(IS_GFXPAND_INSTANCE(hgfx->Instance));
  assert_param(NumEntries <= 64U);

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  __HAL_LOCK(hgfx);

  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_START) != 0U)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  for (index = 0U; index < NumEntries; index++)
  {
    pCLUT[index] = hgfx->Instance->CLUT[index];
  }

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Calculate the emitted output size for a GFXPAND configuration.
  * @param  pInit Pointer to the GFXPAND configuration to evaluate.
  * @param  pPixelCount Pointer to store the emitted pixel count, or NULL.
  * @param  pByteCount Pointer to store the emitted byte count, or NULL.
  * @param  pWordCount Pointer to store the emitted 32-bit word count, or NULL.
  * @note   Crop is applied before optional scaling.
  *         If scaling is enabled, the dimensions configured through
  *         HAL_GFXPAND_ConfigScale() define the emitted pixel dimensions.
  *         A4 output packs two pixels per byte, so odd pixel counts are rounded up.
  *         Returned word counts are rounded up from bytes because HAL transfer
  *         lengths use 32-bit words.
  * @retval HAL status.
  */
static HAL_StatusTypeDef GFXPAND_CalculateOutputSize(const GFXPAND_HandleTypeDef *hgfx,
                                                     uint32_t *pPixelCount,
                                                     uint32_t *pByteCount,
                                                     uint32_t *pWordCount)
{
  const GFXPAND_InitTypeDef *pInit;
  uint32_t hsr;
  uint32_t vsr;
  uint32_t cropped_width;
  uint32_t cropped_height;
  uint32_t output_width;
  uint32_t output_height;
  uint32_t pixel_count;
  uint32_t byte_count;
  uint32_t step;
  uint32_t phase;

  assert_param(hgfx != NULL);
  assert_param((pPixelCount != NULL) || (pByteCount != NULL) || (pWordCount != NULL));

  if ((hgfx == NULL) ||
      ((pPixelCount == NULL) && (pByteCount == NULL) && (pWordCount == NULL)))
  {
    return HAL_ERROR;
  }

  pInit = &hgfx->Init;
  hsr = READ_REG(hgfx->Instance->HSR);
  vsr = READ_REG(hgfx->Instance->VSR);
  cropped_width = GFXPAND_ComputeCroppedAxis(pInit->ImageWidth,
                                             hsr & GFXPAND_MAX_IMAGE_DIMENSION,
                                             hsr >> 16);
  cropped_height = GFXPAND_ComputeCroppedAxis(pInit->ImageHeight,
                                              vsr & GFXPAND_MAX_IMAGE_DIMENSION,
                                              vsr >> 16);

  if (READ_BIT(hgfx->Instance->CR, GFXPAND_CR_SEN) != 0U)
  {
    if ((GFXPAND_ComputeScalerFromOutputSize(cropped_width, hgfx->ScaleOutputWidth, &step, &phase) != HAL_OK) ||
        (GFXPAND_ComputeScalerFromOutputSize(cropped_height, hgfx->ScaleOutputHeight, &step, &phase) != HAL_OK))
    {
      return HAL_ERROR;
    }

    output_width = hgfx->ScaleOutputWidth;
    output_height = hgfx->ScaleOutputHeight;
  }
  else
  {
    output_width = cropped_width;
    output_height = cropped_height;
  }

  pixel_count = output_width * output_height;

  if (GFXPAND_IsUncompressedInputFormat(pInit->InputFormat) != 0U)
  {
    byte_count = GFXPAND_ComputeBypassOutputBytes(pixel_count, pInit->InputFormat);
  }
  else
  {
    byte_count = GFXPAND_ComputeOutputBytes(pixel_count, pInit->OutputFormat);
  }

  if (pPixelCount != NULL)
  {
    *pPixelCount = pixel_count;
  }

  if (pByteCount != NULL)
  {
    *pByteCount = byte_count;
  }

  if (pWordCount != NULL)
  {
    *pWordCount = (byte_count + 3U) / 4U;
  }

  return HAL_OK;
}

/**
  * @brief  Calculate the emitted output size for the active GFXPAND handle.
  * @param  hgfxpand Pointer to the GFXPAND handle to evaluate.
  * @param  pPixelCount Pointer to store the emitted pixel count, or NULL.
  * @param  pByteCount Pointer to store the emitted byte count, or NULL.
  * @param  pWordCount Pointer to store the emitted 32-bit word count, or NULL.
  * @retval HAL status.
  */
HAL_StatusTypeDef HAL_GFXPAND_GetOutputSize(const GFXPAND_HandleTypeDef *hgfxpand,
                                            uint32_t *pPixelCount,
                                            uint32_t *pByteCount,
                                            uint32_t *pWordCount)
{
  if (hgfxpand == NULL)
  {
    return HAL_ERROR;
  }

  return GFXPAND_CalculateOutputSize(hgfxpand, pPixelCount, pByteCount, pWordCount);
}

/**
  * @brief  Abort the current GFXPAND operation.
  * @param  hgfxpand Pointer to GFXPAND handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_Abort(GFXPAND_HandleTypeDef *hgfxpand)
{
  if (hgfxpand == NULL)
  {
    return HAL_ERROR;
  }

  if ((hgfxpand->State == HAL_GFXPAND_STATE_READY) &&
      (READ_BIT(hgfxpand->Instance->CR, GFXPAND_CR_START) == 0U))
  {
    return HAL_OK;
  }

  __HAL_LOCK(hgfxpand);

  GFXPAND_StopHardware(hgfxpand, GFXPAND_FLAG_ALL);
  GFXPAND_AbortDMAChannels(hgfxpand, NULL);
  GFXPAND_ResetSessionContext(hgfxpand);
  hgfxpand->State = HAL_GFXPAND_STATE_READY;
  hgfxpand->ErrorCode = HAL_GFXPAND_ERROR_NONE;

  /* Unlock the process */
  __HAL_UNLOCK(hgfxpand);

  return HAL_OK;
}

/**
  * @brief  Perform GFXPAND data processing in polling mode.
  * @param  hgfx Pointer to a GFXPAND handle
  * @param  pInputData Pointer to input compressed data buffer
  * @param  InputLength Length of input data in 32-bit words
  * @param  pOutputData Pointer to output processed data buffer
  * @param  OutputLength Length of output buffer in 32-bit words
  * @param  Timeout Timeout duration in milliseconds
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_Convert(GFXPAND_HandleTypeDef *hgfx,
                                      uint32_t *pInputData, uint32_t InputLength,
                                      uint32_t *pOutputData, uint32_t OutputLength,
                                      uint32_t Timeout)
{
  uint32_t tickstart = 0U;
  uint32_t conversion_complete = 0U;
  uint32_t input_index = 0U;
  uint32_t output_index = 0U;
  uint32_t drained_words = 0U;
  uint32_t terminal_error;

  if ((hgfx == NULL) || (pInputData == NULL) || (InputLength == 0U) ||
      ((OutputLength > 0U) && (pOutputData == NULL)))
  {
    return HAL_ERROR;
  }

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  if (GFXPAND_ValidateOutputWordCount(hgfx, OutputLength) != HAL_OK)
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
    return HAL_ERROR;
  }

  __HAL_LOCK(hgfx);

  /* Clear error code */
  hgfx->ErrorCode = HAL_GFXPAND_ERROR_NONE;
  hgfx->Context = GFXPAND_CONTEXT_POLLING;

  /* Clear all interrupt flags */
  WRITE_REG(hgfx->Instance->IFCR, GFXPAND_FLAG_ALL);

  /* Disable interrupts during polling */
  WRITE_REG(hgfx->Instance->IER, 0U);

  GFXPAND_SetCPUFIFOThresholds(hgfx);

  hgfx->State = HAL_GFXPAND_STATE_BUSY;

  /* Start data processing */
  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_START);

  tickstart = HAL_GetTick();

  while (conversion_complete == 0U)
  {
    /* Feed input FIFO while not full and input data remains */
    while ((input_index < InputLength) && (READ_BIT(hgfx->Instance->ISR, GFXPAND_ISR_IFNFF) != 0U))
    {
      GFXPAND_WriteInputWord(hgfx, pInputData[input_index]);
      input_index++;
    }

    /* Read output FIFO only when a complete threshold word is available */
    while ((output_index < OutputLength) && (READ_BIT(hgfx->Instance->ISR, GFXPAND_ISR_OFTF) != 0U))
    {
      drained_words = GFXPAND_DrainOutputThresholdEvent(hgfx, &pOutputData[output_index],
                                                        OutputLength - output_index);
      if (drained_words == 0U)
      {
        break;
      }

      output_index += drained_words;
    }

    /* Check for data processing error */
    if (READ_BIT(hgfx->Instance->ISR, GFXPAND_ISR_DPEF) != 0U)
    {
      GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_DATA_PROCESSING, NULL);
      __HAL_UNLOCK(hgfx);
      return HAL_ERROR;
    }

    /* Check for skipper processing error */
    if (READ_BIT(hgfx->Instance->ISR, GFXPAND_ISR_SPEF) != 0U)
    {
      GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_SKIPPER, NULL);
      __HAL_UNLOCK(hgfx);
      return HAL_ERROR;
    }

    /* DPCF is a terminal event: START cleared because of completion or error. */
    if (READ_BIT(hgfx->Instance->ISR, GFXPAND_ISR_DPCF) != 0U)
    {
      WRITE_REG(hgfx->Instance->IFCR, GFXPAND_IFCR_CDPCF);

      terminal_error = GFXPAND_GetTerminalErrorFromISR(hgfx->Instance->ISR);
      if (terminal_error != HAL_GFXPAND_ERROR_NONE)
      {
        GFXPAND_FinalizeError(hgfx, terminal_error, NULL);
        __HAL_UNLOCK(hgfx);
        return HAL_ERROR;
      }

      if (OutputLength > output_index)
      {
        drained_words = GFXPAND_DrainOutputResidualWords(hgfx, &pOutputData[output_index],
                                                         OutputLength - output_index);
        output_index += drained_words;
      }

      if ((output_index == OutputLength) && (GFXPAND_HasOutputResidualData(hgfx) == 0U))
      {
        conversion_complete = 1U;
      }
      else
      {
        GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_FIFO, NULL);
        __HAL_UNLOCK(hgfx);
        return HAL_ERROR;
      }
    }

    /* Check timeout */
    if ((Timeout != HAL_MAX_DELAY) && ((HAL_GetTick() - tickstart) > Timeout))
    {
      GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_TIMEOUT, NULL);
      __HAL_UNLOCK(hgfx);
      return HAL_TIMEOUT;
    }
  }

  GFXPAND_FinalizeSuccess(hgfx);

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Perform GFXPAND data processing in interrupt (non-DMA) mode.
  * @param  hgfx Pointer to a GFXPAND handle
  * @param  pInputData Pointer to input compressed data buffer
  * @param  InputLength Length of input data in 32-bit words
  * @param  pOutputData Pointer to output processed data buffer
  * @param  OutputLength Length of output buffer in 32-bit words
  * @note   The FIFO, completion and error interrupts are serviced by
  *         HAL_GFXPAND_IRQHandler(), which must be wired to the GFXPAND IRQ.
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_Convert_IT(GFXPAND_HandleTypeDef *hgfx,
                                         uint32_t *pInputData, uint32_t InputLength,
                                         uint32_t *pOutputData, uint32_t OutputLength)
{
  uint32_t base_interrupt_mask;
  uint32_t fifo_interrupt_mask;

  if ((hgfx == NULL) || (pInputData == NULL) || (InputLength == 0U) ||
      ((OutputLength > 0U) && (pOutputData == NULL)))
  {
    return HAL_ERROR;
  }

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  if (GFXPAND_ValidateOutputWordCount(hgfx, OutputLength) != HAL_OK)
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
    return HAL_ERROR;
  }

  __HAL_LOCK(hgfx);

  /* Initialize internal pointers and counters */
  hgfx->pInBuffPtr = pInputData;
  hgfx->InXferCount = InputLength;
  hgfx->InXferCountRemaining = 0U;

  hgfx->pOutBuffPtr = pOutputData;
  hgfx->OutXferCount = OutputLength;
  hgfx->OutXferCountRemaining = 0U;

  /* Clear error code */
  hgfx->ErrorCode = HAL_GFXPAND_ERROR_NONE;
  hgfx->Context = GFXPAND_CONTEXT_IT;

  WRITE_REG(hgfx->Instance->IER, 0U);
  WRITE_REG(hgfx->Instance->IFCR, GFXPAND_FLAG_ALL);

  GFXPAND_SetCPUFIFOThresholds(hgfx);

  /* Update state before the peripheral can raise any interrupt. */
  hgfx->State = HAL_GFXPAND_STATE_BUSY;

  /* Enable FIFO status, completion, and error interrupts before START to avoid missing a terminal event. */
  base_interrupt_mask = GFXPAND_IER_DPCIE | GFXPAND_IER_DPEIE | GFXPAND_IER_SPEIE;
  fifo_interrupt_mask = GFXPAND_IER_IFNFIE | GFXPAND_IER_OFTIE;

  WRITE_REG(hgfx->Instance->IER, base_interrupt_mask);

  /* Start data processing */
  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_START);
  /* Then arm the interrupts that are meaningful only in active transfer */
  WRITE_REG(hgfx->Instance->IER, base_interrupt_mask | fifo_interrupt_mask);

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Start a DMA conversion with input only and no output transfer.
  * @param  hgfx Pointer to a GFXPAND handle.
  * @param  pInputData Pointer to input data buffer.
  * @param  InputLength Number of input words to transfer.
  * @note   This path is used when the configured operation emits no output
  *         words after crop and/or scaling. Only the input DMA channel is
  *         required to feed the peripheral until the processing-complete event.
  *         The caller must hold the lock and must have validated the handle,
  *         DMA configuration and transfer parameters.
  * @retval HAL status.
  */
static HAL_StatusTypeDef GFXPAND_ConvertDMA_InputOnly(GFXPAND_HandleTypeDef *hgfx,
                                                      uint32_t *pInputData,
                                                      uint32_t InputLength)
{
  uint32_t input_chunk;

  /* Initialize buffer pointers and counters */
  hgfx->pInBuffPtr = pInputData;
  hgfx->InXferCount = InputLength;
  hgfx->InXferCountRemaining = InputLength;
  hgfx->pOutBuffPtr = NULL;
  hgfx->OutXferCount = 0U;
  hgfx->OutXferCountRemaining = 0U;

  /* Clear error code and configure DMA context */
  hgfx->ErrorCode = HAL_GFXPAND_ERROR_NONE;
  hgfx->Context = GFXPAND_CONTEXT_DMA | GFXPAND_CONTEXT_DMA_IN;

  WRITE_REG(hgfx->Instance->IER, 0U);
  WRITE_REG(hgfx->Instance->IFCR, GFXPAND_FLAG_ALL);

  /* Configure DMA callbacks */
  GFXPAND_SetDMATransferParent(hgfx->hdmain, hgfx);
  hgfx->hdmain->XferCpltCallback = GFXPAND_DMA_InCplt;
  hgfx->hdmain->XferErrorCallback = GFXPAND_DMA_Error;

  /* Start first input DMA chunk */
  input_chunk = GFXPAND_GetNextDMATransferWords(hgfx->hdmain, hgfx->InXferCountRemaining);

  if (HAL_DMA_Start_IT(hgfx->hdmain, (uint32_t)hgfx->pInBuffPtr, (uint32_t)&hgfx->Instance->IDR,
                       input_chunk * GFXPAND_DMA_WORD_SIZE_BYTES) != HAL_OK)
  {
    GFXPAND_StopHardware(hgfx, GFXPAND_FLAG_ALL);
    GFXPAND_ResetSessionContext(hgfx);
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_DMA;
    hgfx->State = HAL_GFXPAND_STATE_READY;
    return HAL_ERROR;
  }

  hgfx->Context |= GFXPAND_CONTEXT_DMA_IN_ACTIVE;
  hgfx->pInBuffPtr += input_chunk;
  hgfx->InXferCountRemaining -= input_chunk;

  hgfx->State = HAL_GFXPAND_STATE_BUSY;

  /* Enable input DMA requests and terminal/error interrupts before START */
  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_IDMAEN);
  WRITE_REG(hgfx->Instance->IER, GFXPAND_IER_DPCIE | GFXPAND_IER_DPEIE | GFXPAND_IER_SPEIE);
  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_START);

  return HAL_OK;
}

/**
  * @brief  Start data processing using DMA for input and output FIFOs, splitting transfers larger than one DMA block.
  * @param  hgfx Pointer to GFXPAND handle
  * @param  pInputData Pointer to input buffer containing compressed data
  * @param  InputLength Number of 32-bit words to send to input FIFO
  * @param  pOutputData Pointer to output buffer to receive processed data
  * @param  OutputLength Number of 32-bit words expected from output FIFO
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_GFXPAND_Convert_DMA(GFXPAND_HandleTypeDef *hgfx,
                                          uint32_t *pInputData, uint32_t InputLength,
                                          uint32_t *pOutputData, uint32_t OutputLength)
{
  uint32_t input_chunk;
  uint32_t output_chunk;

  if ((hgfx == NULL) || (pInputData == NULL) || (InputLength == 0U) ||
      ((OutputLength > 0U) && (pOutputData == NULL)))
  {
    return HAL_ERROR;
  }

  if (hgfx->State != HAL_GFXPAND_STATE_READY)
  {
    return HAL_BUSY;
  }

  if (GFXPAND_ValidateOutputWordCount(hgfx, OutputLength) != HAL_OK)
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_PARAM;
    return HAL_ERROR;
  }

  __HAL_LOCK(hgfx);

  if (hgfx->hdmain == NULL)
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_DMA;
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  if (GFXPAND_ValidateDMABurstAlignment(hgfx->hdmain, (uint32_t)hgfx->Init.IFT, DMA_MEMORY_TO_PERIPH) != HAL_OK)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  if (OutputLength == 0U)
  {
    HAL_StatusTypeDef status;

    status = GFXPAND_ConvertDMA_InputOnly(hgfx, pInputData, InputLength);
    __HAL_UNLOCK(hgfx);
    return status;
  }

  if (hgfx->hdmaout == NULL)
  {
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_DMA;
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  if (GFXPAND_ValidateDMABurstAlignment(hgfx->hdmaout, (uint32_t)hgfx->Init.OFT, DMA_PERIPH_TO_MEMORY) != HAL_OK)
  {
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  /* Initialize buffer pointers and counters */
  hgfx->pInBuffPtr = pInputData;
  hgfx->InXferCount = InputLength;
  hgfx->InXferCountRemaining = InputLength;
  hgfx->pOutBuffPtr = pOutputData;
  hgfx->OutXferCount = OutputLength;
  hgfx->OutXferCountRemaining = OutputLength;

  /* Clear error code */
  hgfx->ErrorCode = HAL_GFXPAND_ERROR_NONE;
  hgfx->Context = GFXPAND_CONTEXT_DMA | GFXPAND_CONTEXT_DMA_IN | GFXPAND_CONTEXT_DMA_OUT;

  WRITE_REG(hgfx->Instance->IER, 0U);
  WRITE_REG(hgfx->Instance->IFCR, GFXPAND_FLAG_ALL);

  /* Configure DMA callbacks */
  GFXPAND_SetDMATransferParent(hgfx->hdmain, hgfx);
  hgfx->hdmain->XferCpltCallback = GFXPAND_DMA_InCplt;
  hgfx->hdmain->XferErrorCallback = GFXPAND_DMA_Error;

  GFXPAND_SetDMATransferParent(hgfx->hdmaout, hgfx);
  hgfx->hdmaout->XferCpltCallback = GFXPAND_DMA_OutCplt;
  hgfx->hdmaout->XferErrorCallback = GFXPAND_DMA_Error;

  /* Start first chunk DMA transfers */
  input_chunk = GFXPAND_GetNextDMATransferWords(hgfx->hdmain, hgfx->InXferCountRemaining);
  output_chunk = GFXPAND_GetNextDMATransferWords(hgfx->hdmaout, hgfx->OutXferCountRemaining);

  if (HAL_DMA_Start_IT(hgfx->hdmain, (uint32_t)hgfx->pInBuffPtr, (uint32_t)&hgfx->Instance->IDR,
                       input_chunk * GFXPAND_DMA_WORD_SIZE_BYTES) != HAL_OK)
  {
    GFXPAND_StopHardware(hgfx, GFXPAND_FLAG_ALL);
    GFXPAND_ResetSessionContext(hgfx);
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_DMA;
    hgfx->State = HAL_GFXPAND_STATE_READY;
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  if (HAL_DMA_Start_IT(hgfx->hdmaout, (uint32_t)&hgfx->Instance->ODR, (uint32_t)hgfx->pOutBuffPtr,
                       output_chunk * GFXPAND_DMA_WORD_SIZE_BYTES) != HAL_OK)
  {
    GFXPAND_AbortDMAChannels(hgfx, NULL);
    GFXPAND_StopHardware(hgfx, GFXPAND_FLAG_ALL);
    GFXPAND_ResetSessionContext(hgfx);
    hgfx->ErrorCode |= HAL_GFXPAND_ERROR_DMA;
    hgfx->State = HAL_GFXPAND_STATE_READY;
    __HAL_UNLOCK(hgfx);
    return HAL_ERROR;
  }

  /* Update pointers and remaining counts */
  hgfx->Context |= GFXPAND_CONTEXT_DMA_IN_ACTIVE | GFXPAND_CONTEXT_DMA_OUT_ACTIVE;
  hgfx->pInBuffPtr += input_chunk;
  hgfx->InXferCountRemaining -= input_chunk;
  hgfx->pOutBuffPtr += output_chunk;
  hgfx->OutXferCountRemaining -= output_chunk;

  hgfx->State = HAL_GFXPAND_STATE_BUSY;

  /* Enable DMA requests and interrupts before starting the peripheral. */
  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_IDMAEN | GFXPAND_CR_ODMAEN);
  WRITE_REG(hgfx->Instance->IER, GFXPAND_IER_DPCIE | GFXPAND_IER_DPEIE | GFXPAND_IER_SPEIE);
  SET_BIT(hgfx->Instance->CR, GFXPAND_CR_START);

  __HAL_UNLOCK(hgfx);

  return HAL_OK;
}

/**
  * @brief  Handle GFXPAND interrupt request.
  * @param  hgfx Pointer to GFXPAND handle
  * @retval None
  */
void HAL_GFXPAND_IRQHandler(GFXPAND_HandleTypeDef *hgfx)
{
  uint32_t isr;
  uint32_t ier;
  uint32_t cr;
  uint32_t drained_words;
  uint32_t terminal_error;
  uint32_t irq_serviced;

  if (hgfx == NULL)
  {
    return;
  }

  if (hgfx->State != HAL_GFXPAND_STATE_BUSY)
  {
    return;
  }

  do
  {
    irq_serviced = 0U;
    isr = hgfx->Instance->ISR;
    ier = hgfx->Instance->IER;
    cr = hgfx->Instance->CR;

    /* Data processing error interrupt */
    if (((isr & GFXPAND_ISR_DPEF) != 0U) && ((ier & GFXPAND_IER_DPEIE) != 0U))
    {
      GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_DATA_PROCESSING, NULL);

      GFXPAND_TransferError(hgfx);
      return;
    }

    /* Skipper processing error interrupt */
    if (((isr & GFXPAND_ISR_SPEF) != 0U) && ((ier & GFXPAND_IER_SPEIE) != 0U))
    {
      GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_SKIPPER, NULL);

      GFXPAND_TransferError(hgfx);
      return;
    }

    /* Data processing complete interrupt */
    if (((isr & GFXPAND_ISR_DPCF) != 0U) && ((ier & GFXPAND_IER_DPCIE) != 0U))
    {
      WRITE_REG(hgfx->Instance->IFCR, GFXPAND_IFCR_CDPCF);

      if ((hgfx->Context & GFXPAND_CONTEXT_METHOD_MASK) == GFXPAND_CONTEXT_DMA)
      {
        hgfx->Context |= GFXPAND_CONTEXT_DPC_DONE | GFXPAND_CONTEXT_ENDING_DMA;
        CLEAR_BIT(hgfx->Instance->IER, GFXPAND_IER_DPCIE);

        if ((hgfx->Context & GFXPAND_CONTEXT_DMA_IN) != 0U)
        {
          /* DPCF means the peripheral no longer consumes input data. Do not
             wait for a terminal input DMA callback that might never arrive once
             the input DMA request is no longer asserted. */
          CLEAR_BIT(hgfx->Instance->CR, GFXPAND_CR_IDMAEN);

          if (((hgfx->Context & GFXPAND_CONTEXT_DMA_IN_ACTIVE) != 0U) && (hgfx->hdmain != NULL) &&
              (__HAL_DMA_GET_FLAG(hgfx->hdmain, DMA_FLAG_IDLE) != 0U))
          {
            /* The block already ended: its pending transfer-complete callback ends the input side */
          }
          else
          {
            if (((hgfx->Context & GFXPAND_CONTEXT_DMA_IN_ACTIVE) != 0U) && (hgfx->hdmain != NULL))
            {
              /* Synchronous abort: the channel must be ready if the completion callback restarts it */
              (void)HAL_DMA_Abort(hgfx->hdmain);
            }

            hgfx->Context &= ~GFXPAND_CONTEXT_DMA_IN_ACTIVE;
            hgfx->InXferCount = 0U;
            hgfx->InXferCountRemaining = 0U;
            hgfx->Context |= GFXPAND_CONTEXT_IN_DONE;
          }
        }

        if (((hgfx->Context & GFXPAND_CONTEXT_DMA_OUT) != 0U) &&
            ((hgfx->Context & GFXPAND_CONTEXT_DMA_OUT_ACTIVE) == 0U) &&
            (hgfx->OutXferCountRemaining == 0U))
        {
          hgfx->Context |= GFXPAND_CONTEXT_OUT_DONE;
        }

        GFXPAND_DMA_MaybeEndProcess(hgfx);
        return;
      }

      terminal_error = GFXPAND_GetTerminalErrorFromISR(hgfx->Instance->ISR);
      if (terminal_error != HAL_GFXPAND_ERROR_NONE)
      {
        GFXPAND_FinalizeError(hgfx, terminal_error, NULL);

        GFXPAND_TransferError(hgfx);
        return;
      }

      while (hgfx->OutXferCount > 0U)
      {
        isr = hgfx->Instance->ISR;
        if ((isr & GFXPAND_ISR_OFTF) == 0U)
        {
          break;
        }

        drained_words = GFXPAND_DrainOutputThresholdEvent(hgfx, hgfx->pOutBuffPtr, hgfx->OutXferCount);
        if (drained_words == 0U)
        {
          break;
        }

        hgfx->pOutBuffPtr += drained_words;
        hgfx->OutXferCount -= drained_words;
      }

      if (hgfx->OutXferCount > 0U)
      {
        drained_words = GFXPAND_DrainOutputResidualWords(hgfx, hgfx->pOutBuffPtr, hgfx->OutXferCount);
        hgfx->pOutBuffPtr += drained_words;
        hgfx->OutXferCount -= drained_words;
      }

      if ((hgfx->OutXferCount == 0U) && (GFXPAND_HasOutputResidualData(hgfx) == 0U))
      {
        GFXPAND_FinalizeSuccess(hgfx);
        GFXPAND_TransferComplete(hgfx);
      }
      else
      {
        GFXPAND_FinalizeError(hgfx, HAL_GFXPAND_ERROR_FIFO, NULL);

        GFXPAND_TransferError(hgfx);
      }

      return;
    }

    /*
     * Drain one batch per OFTF event using the currently programmed CPU output
     * threshold so the IRQ path stays aligned with the user FIFO policy.
     */
    if (((isr & GFXPAND_ISR_OFTF) != 0U) && ((ier & GFXPAND_IER_OFTIE) != 0U))
    {
      while (hgfx->OutXferCount > 0U)
      {
        isr = hgfx->Instance->ISR;
        if ((isr & GFXPAND_ISR_OFTF) == 0U)
        {
          break;
        }

        drained_words = GFXPAND_DrainOutputThresholdEvent(hgfx, hgfx->pOutBuffPtr, hgfx->OutXferCount);
        if (drained_words == 0U)
        {
          break;
        }

        hgfx->pOutBuffPtr += drained_words;
        hgfx->OutXferCount -= drained_words;
        irq_serviced = 1U;
      }

      if (hgfx->OutXferCount == 0U)
      {
        CLEAR_BIT(hgfx->Instance->IER, GFXPAND_IER_OFTIE);
      }
    }

    /* Input FIFO not full interrupt */
    if (((isr & GFXPAND_ISR_IFNFF) != 0U) && ((ier & GFXPAND_IER_IFNFIE) != 0U) &&
        ((cr & GFXPAND_CR_START) != 0U))
    {
      while (hgfx->InXferCount > 0U)
      {
        isr = hgfx->Instance->ISR;
        if ((isr & GFXPAND_ISR_IFNFF) == 0U)
        {
          break;
        }

        GFXPAND_WriteInputWord(hgfx, *(hgfx->pInBuffPtr));
        hgfx->pInBuffPtr++;
        hgfx->InXferCount--;
        irq_serviced = 1U;
      }

      if (hgfx->InXferCount == 0U)
      {
        CLEAR_BIT(hgfx->Instance->IER, GFXPAND_IER_IFNFIE);
      }
    }
  } while (irq_serviced != 0U);
}

/**
  * @brief  Default transfer complete callback.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @note   Override this weak function in user code to handle transfer completion
  *         when callback registration is disabled.
  * @retval None
  */
__weak void HAL_GFXPAND_DataProcessingCompleteCallback(GFXPAND_HandleTypeDef *hgfxpand)
{
  /* Prevent unused argument(s) compilation warning */
  UNUSED(hgfxpand);
  /* This function can be overridden by user */
}

/**
  * @brief  Default transfer error callback.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @note   Override this weak function in user code to handle transfer errors
  *         when callback registration is disabled.
  * @retval None
  */
__weak void HAL_GFXPAND_ErrorCallback(GFXPAND_HandleTypeDef *hgfxpand)
{
  UNUSED(hgfxpand);
  /* This function can be overridden by user */
}

/**
  * @brief  Initialize the low-level GFXPAND resources.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @note   Override this weak function to enable clocks, configure DMA handles
  *         and set interrupt resources before HAL_GFXPAND_Init() finishes.
  * @retval None
  */
__weak void HAL_GFXPAND_MspInit(GFXPAND_HandleTypeDef *hgfxpand)
{
  UNUSED(hgfxpand);
  /* User can override to initialize clocks, GPIOs, interrupts */
}

/**
  * @brief  De-initialize the low-level GFXPAND resources.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @note   Override this weak function to release clocks, DMA handles and
  *         interrupt resources during HAL_GFXPAND_DeInit().
  * @retval None
  */
__weak void HAL_GFXPAND_MspDeInit(GFXPAND_HandleTypeDef *hgfxpand)
{
  UNUSED(hgfxpand);
  /* User can override to de-initialize clocks, GPIOs, interrupts */
}

#if (USE_HAL_GFXPAND_REGISTER_CALLBACKS == 1)
/**
  * @brief  Register a user GFXPAND callback.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @param  CallbackID ID of the callback to register.
  * @param  pCallback Pointer to the callback function.
  * @retval HAL status.
  */
HAL_StatusTypeDef HAL_GFXPAND_RegisterCallback(GFXPAND_HandleTypeDef *hgfxpand,
                                               HAL_GFXPAND_CallbackIDTypeDef CallbackID,
                                               pGFXPAND_CallbackTypeDef pCallback)
{
  HAL_StatusTypeDef status = HAL_OK;

  if ((hgfxpand == NULL) || (pCallback == NULL))
  {
    if (hgfxpand != NULL)
    {
      hgfxpand->ErrorCode |= HAL_GFXPAND_ERROR_INVALID_CALLBACK;
    }
    status = HAL_ERROR;
  }
  else if (hgfxpand->State == HAL_GFXPAND_STATE_READY)
  {
    assert_param((CallbackID == HAL_GFXPAND_DATA_PROCESSING_COMPLETE_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_ERROR_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_MSPINIT_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_MSPDEINIT_CB_ID));
    __HAL_LOCK(hgfxpand);

    switch (CallbackID)
    {
      case HAL_GFXPAND_DATA_PROCESSING_COMPLETE_CB_ID:
        hgfxpand->DataProcessingCompleteCallback = pCallback;
        break;

      case HAL_GFXPAND_ERROR_CB_ID:
        hgfxpand->ErrorCallback = pCallback;
        break;

      case HAL_GFXPAND_MSPINIT_CB_ID:
        hgfxpand->MspInitCallback = pCallback;
        break;

      case HAL_GFXPAND_MSPDEINIT_CB_ID:
        hgfxpand->MspDeInitCallback = pCallback;
        break;

      default:
        hgfxpand->ErrorCode |= HAL_GFXPAND_ERROR_INVALID_CALLBACK;
        status = HAL_ERROR;
        break;
    }

    __HAL_UNLOCK(hgfxpand);
  }
  else if (hgfxpand->State == HAL_GFXPAND_STATE_RESET)
  {
    assert_param((CallbackID == HAL_GFXPAND_MSPINIT_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_MSPDEINIT_CB_ID));
    __HAL_LOCK(hgfxpand);

    switch (CallbackID)
    {
      case HAL_GFXPAND_MSPINIT_CB_ID:
        hgfxpand->MspInitCallback = pCallback;
        break;

      case HAL_GFXPAND_MSPDEINIT_CB_ID:
        hgfxpand->MspDeInitCallback = pCallback;
        break;

      default:
        hgfxpand->ErrorCode |= HAL_GFXPAND_ERROR_INVALID_CALLBACK;
        status = HAL_ERROR;
        break;
    }

    __HAL_UNLOCK(hgfxpand);
  }
  else
  {
    hgfxpand->ErrorCode |= HAL_GFXPAND_ERROR_INVALID_CALLBACK;
    status = HAL_ERROR;
  }

  return status;
}

/**
  * @brief  Unregister a user GFXPAND callback.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @param  CallbackID ID of the callback to reset.
  * @retval HAL status.
  */
HAL_StatusTypeDef HAL_GFXPAND_UnRegisterCallback(GFXPAND_HandleTypeDef *hgfxpand,
                                                 HAL_GFXPAND_CallbackIDTypeDef CallbackID)
{
  HAL_StatusTypeDef status = HAL_OK;

  if (hgfxpand == NULL)
  {
    status = HAL_ERROR;
  }
  else if (hgfxpand->State == HAL_GFXPAND_STATE_READY)
  {
    assert_param((CallbackID == HAL_GFXPAND_DATA_PROCESSING_COMPLETE_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_ERROR_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_MSPINIT_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_MSPDEINIT_CB_ID));
    __HAL_LOCK(hgfxpand);

    switch (CallbackID)
    {
      case HAL_GFXPAND_DATA_PROCESSING_COMPLETE_CB_ID:
        hgfxpand->DataProcessingCompleteCallback = HAL_GFXPAND_DataProcessingCompleteCallback;
        break;

      case HAL_GFXPAND_ERROR_CB_ID:
        hgfxpand->ErrorCallback = HAL_GFXPAND_ErrorCallback;
        break;

      case HAL_GFXPAND_MSPINIT_CB_ID:
        hgfxpand->MspInitCallback = HAL_GFXPAND_MspInit;
        break;

      case HAL_GFXPAND_MSPDEINIT_CB_ID:
        hgfxpand->MspDeInitCallback = HAL_GFXPAND_MspDeInit;
        break;

      default:
        hgfxpand->ErrorCode |= HAL_GFXPAND_ERROR_INVALID_CALLBACK;
        status = HAL_ERROR;
        break;
    }

    __HAL_UNLOCK(hgfxpand);
  }
  else if (hgfxpand->State == HAL_GFXPAND_STATE_RESET)
  {
    assert_param((CallbackID == HAL_GFXPAND_MSPINIT_CB_ID) ||
                 (CallbackID == HAL_GFXPAND_MSPDEINIT_CB_ID));
    __HAL_LOCK(hgfxpand);

    switch (CallbackID)
    {
      case HAL_GFXPAND_MSPINIT_CB_ID:
        hgfxpand->MspInitCallback = HAL_GFXPAND_MspInit;
        break;

      case HAL_GFXPAND_MSPDEINIT_CB_ID:
        hgfxpand->MspDeInitCallback = HAL_GFXPAND_MspDeInit;
        break;

      default:
        hgfxpand->ErrorCode |= HAL_GFXPAND_ERROR_INVALID_CALLBACK;
        status = HAL_ERROR;
        break;
    }

    __HAL_UNLOCK(hgfxpand);
  }
  else
  {
    hgfxpand->ErrorCode |= HAL_GFXPAND_ERROR_INVALID_CALLBACK;
    status = HAL_ERROR;
  }

  return status;
}
#endif /* USE_HAL_GFXPAND_REGISTER_CALLBACKS */

/**
  * @brief  Return the GFXPAND error code.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @retval GFXPAND error code.
  */
uint32_t HAL_GFXPAND_GetError(const GFXPAND_HandleTypeDef *hgfxpand)
{
  return hgfxpand->ErrorCode;
}

/**
  * @brief  Return the GFXPAND state.
  * @param  hgfxpand Pointer to a GFXPAND handle.
  * @retval GFXPAND state.
  */
HAL_GFXPAND_StateTypeDef HAL_GFXPAND_GetState(const GFXPAND_HandleTypeDef *hgfxpand)
{
  return hgfxpand->State;
}

#endif /* GFXPAND1 */

#endif /* HAL_GFXPAND_MODULE_ENABLED */

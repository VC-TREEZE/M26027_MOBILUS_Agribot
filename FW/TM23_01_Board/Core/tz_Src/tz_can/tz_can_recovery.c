#include "tz_can_recovery.h"

#define CAN_RECOVERY_CHECK_MS         1U
#define CAN_RECOVERY_FIFO_TIMEOUT_MS 100U
#define CAN_RECOVERY_RETRY_MS      5000U
#define CAN_RECOVERY_STEP_TIMEOUT_MS 20U
#define CAN_RECOVERY_VERIFY_MS      100U
#define CAN_RECOVERY_VERIFY_TIMEOUT_MS 1000U

typedef enum {
    CAN_RECOVERY_NORMAL,
    CAN_RECOVERY_WAIT_RETRY,
    CAN_RECOVERY_REQUEST_STOP,
    CAN_RECOVERY_WAIT_STOP,
    CAN_RECOVERY_RESET_FIFO,
    CAN_RECOVERY_WAIT_FIFO,
    CAN_RECOVERY_START,
    CAN_RECOVERY_WAIT_START,
    CAN_RECOVERY_VERIFY
} CAN_RecoveryState;

typedef struct {
    CAN_RecoveryState state;
    uint32_t retry_tick;
    uint32_t step_tick;
    uint32_t fifo_tick;
    uint32_t healthy_tick;
    uint32_t saved_ile;
    uint8_t fifo_pending;
    uint8_t healthy_pending;
    uint8_t interrupts_saved;
} CAN_RecoveryChannel;

static CAN_RecoveryChannel recovery_channels[3];
static uint32_t recovery_check_tick;
static uint8_t recovery_next_channel;

static FDCAN_HandleTypeDef *CAN_Recovery_Handle(uint8_t index)
{
    if (index == 0U) return &hfdcan1;
    if (index == 1U) return &hfdcan2;
    return &hfdcan3;
}

static CAN_RecoveryChannel *CAN_Recovery_Channel(FDCAN_HandleTypeDef *hfdcan)
{
    if (hfdcan == &hfdcan1) return &recovery_channels[0];
    if (hfdcan == &hfdcan2) return &recovery_channels[1];
    if (hfdcan == &hfdcan3) return &recovery_channels[2];
    return NULL;
}

static uint8_t CAN_Recovery_Running(FDCAN_HandleTypeDef *hfdcan)
{
    FDCAN_ProtocolStatusTypeDef protocol;

    if (hfdcan->Instance == NULL || hfdcan->State != HAL_FDCAN_STATE_BUSY) return 0U;
    if ((READ_REG(hfdcan->Instance->CCCR) &
         (FDCAN_CCCR_INIT | FDCAN_CCCR_CSR | FDCAN_CCCR_CSA)) != 0U) return 0U;
    if (HAL_FDCAN_GetProtocolStatus(hfdcan, &protocol) != HAL_OK) return 0U;
    return (protocol.BusOff == 0U);
}

static void CAN_Recovery_Block(CAN_RecoveryChannel *channel, uint32_t now)
{
    channel->state = CAN_RECOVERY_WAIT_RETRY;
    channel->retry_tick = now;
    channel->healthy_pending = 0U;
}

static void CAN_Recovery_Retry(CAN_RecoveryChannel *channel)
{
    /* Keep the previous attempt timestamp: never retry faster than 5 seconds. */
    channel->state = CAN_RECOVERY_WAIT_RETRY;
    channel->healthy_pending = 0U;
}

static void CAN_Recovery_Normal(FDCAN_HandleTypeDef *hfdcan,
                                CAN_RecoveryChannel *channel)
{
    if (channel->interrupts_saved != 0U) {
        WRITE_REG(hfdcan->Instance->ILE, channel->saved_ile);
        channel->interrupts_saved = 0U;
    }
    channel->fifo_pending = 0U;
    channel->healthy_pending = 0U;
    channel->state = CAN_RECOVERY_NORMAL;
}

static uint8_t CAN_Recovery_Healthy(FDCAN_HandleTypeDef *hfdcan,
                                   CAN_RecoveryChannel *channel, uint32_t now)
{
    /* Controller readiness only; reception from a remote ECU is not checked.
     * Application Tx remains blocked until this check completes.
     */
    if (CAN_Recovery_Running(hfdcan) == 0U ||
        HAL_FDCAN_GetTxFifoFreeLevel(hfdcan) == 0U ||
        READ_REG(hfdcan->Instance->TXBRP) != 0U) {
        channel->healthy_pending = 0U;
        return 0U;
    }
    if (channel->healthy_pending == 0U) {
        channel->healthy_pending = 1U;
        channel->healthy_tick = now;
    }
    return ((uint32_t)(now - channel->healthy_tick) >= CAN_RECOVERY_VERIFY_MS);
}

uint8_t CAN_Recovery_CanTransmit(FDCAN_HandleTypeDef *hfdcan)
{
    CAN_RecoveryChannel *channel = CAN_Recovery_Channel(hfdcan);

    if (channel == NULL || channel->state != CAN_RECOVERY_NORMAL) return 0U;
    if (CAN_Recovery_Running(hfdcan) == 0U) {
        CAN_Recovery_Block(channel, HAL_GetTick());
        return 0U;
    }
    return 1U;
}

void CAN_Recovery_OnTxError(FDCAN_HandleTypeDef *hfdcan)
{
    CAN_RecoveryChannel *channel = CAN_Recovery_Channel(hfdcan);
    uint32_t now = HAL_GetTick();

    if (channel == NULL || channel->state != CAN_RECOVERY_NORMAL) return;
    if (CAN_Recovery_Running(hfdcan) == 0U) {
        CAN_Recovery_Block(channel, now);
    } else if ((hfdcan->ErrorCode & HAL_FDCAN_ERROR_FIFO_FULL) != 0U &&
               HAL_FDCAN_GetTxFifoFreeLevel(hfdcan) == 0U &&
               channel->fifo_pending == 0U) {
        channel->fifo_pending = 1U;
        channel->fifo_tick = now;
    }
}

static void CAN_Recovery_Monitor(FDCAN_HandleTypeDef *hfdcan,
                                 CAN_RecoveryChannel *channel, uint32_t now)
{
    if (channel->state == CAN_RECOVERY_NORMAL) {
        if (CAN_Recovery_Running(hfdcan) == 0U) {
            CAN_Recovery_Block(channel, now);
        } else if (HAL_FDCAN_GetTxFifoFreeLevel(hfdcan) != 0U) {
            channel->fifo_pending = 0U;
        } else if (channel->fifo_pending != 0U &&
                   (uint32_t)(now - channel->fifo_tick) >= CAN_RECOVERY_FIFO_TIMEOUT_MS) {
            CAN_Recovery_Block(channel, now);
        }
    } else if (channel->state == CAN_RECOVERY_WAIT_RETRY) {
        /* Cancel the scheduled recovery if communication drains the old queue. */
        if (CAN_Recovery_Healthy(hfdcan, channel, now) != 0U) {
            CAN_Recovery_Normal(hfdcan, channel);
        } else if ((uint32_t)(now - channel->retry_tick) >= CAN_RECOVERY_RETRY_MS) {
            channel->state = CAN_RECOVERY_REQUEST_STOP;
        }
    }
}

static void CAN_Recovery_Step(FDCAN_HandleTypeDef *hfdcan,
                              CAN_RecoveryChannel *channel, uint32_t now)
{
    uint32_t control;

    if (hfdcan->Instance == NULL) {
        channel->retry_tick = now;
        CAN_Recovery_Retry(channel);
        return;
    }

    switch (channel->state) {
    case CAN_RECOVERY_REQUEST_STOP:
        channel->retry_tick = now;
        channel->step_tick = now;
        if (channel->interrupts_saved == 0U) {
            channel->saved_ile = READ_REG(hfdcan->Instance->ILE);
            channel->interrupts_saved = 1U;
        }
        /* Mask only this peripheral; other CAN IRQs and SysTick keep running. */
        WRITE_REG(hfdcan->Instance->ILE, 0U);
        CLEAR_BIT(hfdcan->Instance->CCCR, FDCAN_CCCR_CSR);
        SET_BIT(hfdcan->Instance->CCCR, FDCAN_CCCR_INIT);
        channel->state = CAN_RECOVERY_WAIT_STOP;
        break;

    case CAN_RECOVERY_WAIT_STOP:
        control = READ_REG(hfdcan->Instance->CCCR);
        if ((control & FDCAN_CCCR_INIT) != 0U &&
            (control & (FDCAN_CCCR_CSR | FDCAN_CCCR_CSA)) == 0U) {
            channel->state = CAN_RECOVERY_RESET_FIFO;
        } else if ((uint32_t)(now - channel->step_tick) >= CAN_RECOVERY_STEP_TIMEOUT_MS) {
            CAN_Recovery_Retry(channel);
        }
        break;

    case CAN_RECOVERY_RESET_FIFO:
        control = READ_REG(hfdcan->Instance->CCCR);
        if ((control & FDCAN_CCCR_INIT) == 0U ||
            (control & (FDCAN_CCCR_CSR | FDCAN_CCCR_CSA)) != 0U) {
            CAN_Recovery_Retry(channel);
            break;
        }
        /* RM0440 44.3.1: CCE resets this channel's FIFO status and pending Tx.
         * Timing, filters, IE/ILS and RAM are preserved. Never reset the shared
         * FDCAN clock or call blocking HAL Init/Stop from this service.
         */
        CLEAR_BIT(hfdcan->Instance->CCCR, FDCAN_CCCR_CCE);
        SET_BIT(hfdcan->Instance->CCCR, FDCAN_CCCR_CCE);
        channel->step_tick = now;
        channel->state = CAN_RECOVERY_WAIT_FIFO;
        break;

    case CAN_RECOVERY_WAIT_FIFO:
        control = READ_REG(hfdcan->Instance->CCCR);
        if ((control & (FDCAN_CCCR_INIT | FDCAN_CCCR_CCE)) ==
            (FDCAN_CCCR_INIT | FDCAN_CCCR_CCE) &&
            READ_REG(hfdcan->Instance->TXBRP) == 0U &&
            HAL_FDCAN_GetTxFifoFreeLevel(hfdcan) != 0U) {
            /* Hardware confirmed init mode: align HAL, including a handle
             * left in ERROR by a previous Stop timeout.
             */
            hfdcan->State = HAL_FDCAN_STATE_READY;
            hfdcan->LatestTxFifoQRequest = 0U;
            WRITE_REG(hfdcan->Instance->IR, READ_REG(hfdcan->Instance->IR));
            channel->fifo_pending = 0U;
            channel->state = CAN_RECOVERY_START;
        } else if ((uint32_t)(now - channel->step_tick) >= CAN_RECOVERY_STEP_TIMEOUT_MS) {
            CAN_Recovery_Retry(channel);
        }
        break;

    case CAN_RECOVERY_START:
        control = READ_REG(hfdcan->Instance->CCCR);
        if ((control & (FDCAN_CCCR_INIT | FDCAN_CCCR_CCE)) !=
            (FDCAN_CCCR_INIT | FDCAN_CCCR_CCE) ||
            (control & (FDCAN_CCCR_CSR | FDCAN_CCCR_CSA)) != 0U ||
            hfdcan->State != HAL_FDCAN_STATE_READY ||
            HAL_FDCAN_Start(hfdcan) != HAL_OK) {
            CAN_Recovery_Retry(channel);
        } else {
            channel->step_tick = now;
            channel->state = CAN_RECOVERY_WAIT_START;
        }
        break;

    case CAN_RECOVERY_WAIT_START:
        if ((READ_REG(hfdcan->Instance->CCCR) &
             (FDCAN_CCCR_INIT | FDCAN_CCCR_CCE | FDCAN_CCCR_CSR | FDCAN_CCCR_CSA)) == 0U &&
            hfdcan->State == HAL_FDCAN_STATE_BUSY) {
            WRITE_REG(hfdcan->Instance->ILE, channel->saved_ile);
            channel->interrupts_saved = 0U;
            channel->healthy_pending = 0U;
            channel->step_tick = now;
            channel->state = CAN_RECOVERY_VERIFY;
        } else if ((uint32_t)(now - channel->step_tick) >= CAN_RECOVERY_STEP_TIMEOUT_MS) {
            CAN_Recovery_Retry(channel);
        }
        break;

    case CAN_RECOVERY_VERIFY:
        if (CAN_Recovery_Healthy(hfdcan, channel, now) != 0U) {
            CAN_Recovery_Normal(hfdcan, channel);
        } else if ((uint32_t)(now - channel->step_tick) >= CAN_RECOVERY_VERIFY_TIMEOUT_MS) {
            CAN_Recovery_Retry(channel);
        }
        break;

    default:
        break;
    }
}

void CAN_Recovery_Process(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t index;
    uint8_t offset;

    if ((uint32_t)(now - recovery_check_tick) < CAN_RECOVERY_CHECK_MS) return;
    recovery_check_tick = now;

    for (index = 0U; index < 3U; index++) {
        CAN_Recovery_Monitor(CAN_Recovery_Handle(index), &recovery_channels[index], now);
    }

    /* At most one recovery step per service tick, rotating between channels. */
    for (offset = 0U; offset < 3U; offset++) {
        index = (uint8_t)((recovery_next_channel + offset) % 3U);
        if (recovery_channels[index].state >= CAN_RECOVERY_REQUEST_STOP) {
            CAN_Recovery_Step(CAN_Recovery_Handle(index), &recovery_channels[index], now);
            recovery_next_channel = (uint8_t)((index + 1U) % 3U);
            break;
        }
    }
}

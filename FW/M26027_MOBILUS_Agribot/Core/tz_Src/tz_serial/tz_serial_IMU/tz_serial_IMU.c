#include "tz_serial_IMU.h"


// STM32CubeMX Setting (ABU Board)
// Baudrate - 115200
// DMA - Add, Rx/Mode Circular, Tx/Mode Normal


volatile un_IMU_UART_DATA_PK IMU_UART_RCV;

st_IMU_WT61C_RCV IMU_WT61C_RCV_DATA;

uint8_t _imu_uart_pk_seq = IMU_UART_PK_STX;
uint8_t _imu_uart_dt_cnt = 0;
void IMU_WT61C_Received_data(uint8_t _dt)
{
	switch(_imu_uart_pk_seq)
	{
		case IMU_UART_PK_STX:
			{
				if(0x55 == _dt)
				{
					IMU_UART_RCV.b8[_imu_uart_dt_cnt++] = _dt;
					IMU_UART_RCV.CMD.CHECK_SUM += _dt;

					_imu_uart_pk_seq = IMU_UART_PK_TYPE;
				}
			}
			break;
		case IMU_UART_PK_TYPE:
			{
				if(IMU_UART_TYPE_ACCELERATION == _dt)
				{
					IMU_UART_RCV.b8[_imu_uart_dt_cnt++] = _dt;
					IMU_UART_RCV.CMD.CHECK_SUM += _dt;

					_imu_uart_pk_seq = IMU_UART_PK_DATA;
				}
				else if(IMU_UART_TYPE_ANGULAR_VELOCITY == _dt)
				{
					IMU_UART_RCV.b8[_imu_uart_dt_cnt++] = _dt;
					IMU_UART_RCV.CMD.CHECK_SUM += _dt;
					
					_imu_uart_pk_seq = IMU_UART_PK_DATA;
				}
				else if(IMU_UART_TYPE_ANGLE == _dt)
				{
					IMU_UART_RCV.b8[_imu_uart_dt_cnt++] = _dt;
					IMU_UART_RCV.CMD.CHECK_SUM += _dt;
					
					_imu_uart_pk_seq = IMU_UART_PK_DATA;
				}
				else
				{
					//Packet Reset
					memset((uint8_t *)IMU_UART_RCV.b8, 0, sizeof(IMU_UART_RCV.CMD));
					_imu_uart_dt_cnt = 0;
					_imu_uart_pk_seq = IMU_UART_PK_STX;
				}
			}
			break;
		case IMU_UART_PK_DATA:
			{
				IMU_UART_RCV.b8[_imu_uart_dt_cnt++] = _dt;
				IMU_UART_RCV.CMD.CHECK_SUM += _dt;
				
				if(_imu_uart_dt_cnt >= (IMU_RCV_PK_DATA_MAX_COUNT-1))
				{
					_imu_uart_pk_seq = IMU_UART_PK_SUMCRC;
				}
			}
			break;
		case IMU_UART_PK_SUMCRC:
			{
				if(IMU_UART_RCV.CMD.CHECK_SUM == _dt)
				{					
					if(IMU_UART_RCV.CMD.PK_TYPE == IMU_UART_TYPE_ACCELERATION)
					{
						memcpy(IMU_WT61C_RCV_DATA.IMU_UART_ACC_0x51.b8, (uint8_t *)IMU_UART_RCV.CMD.DATA.b8, sizeof(IMU_UART_RCV.CMD.DATA.ACC));
					}
					else if(IMU_UART_RCV.CMD.PK_TYPE == IMU_UART_TYPE_ANGULAR_VELOCITY)
					{
						memcpy(IMU_WT61C_RCV_DATA.IMU_UART_ANG_VEL_0x52.b8, (uint8_t *)IMU_UART_RCV.CMD.DATA.b8, sizeof(IMU_UART_RCV.CMD.DATA.ANG_VEL));
					}
					else if(IMU_UART_RCV.CMD.PK_TYPE == IMU_UART_TYPE_ANGLE)
					{
						memcpy(IMU_WT61C_RCV_DATA.IMU_UART_ANG_0x53.b8, (uint8_t *)IMU_UART_RCV.CMD.DATA.b8, sizeof(IMU_UART_RCV.CMD.DATA.ANG));
					}
					IMU_WT61C_RCV_DATA.SYS_ALIVE_CNT++;
					IMU_WT61C_RCV_DATA.IS_READY = true;
				}
				
				//Packet Reset
				memset((uint8_t *)IMU_UART_RCV.b8, 0, sizeof(IMU_UART_RCV.CMD));
				_imu_uart_dt_cnt = 0;
				_imu_uart_pk_seq = IMU_UART_PK_STX;
			}
			break;
	}
}

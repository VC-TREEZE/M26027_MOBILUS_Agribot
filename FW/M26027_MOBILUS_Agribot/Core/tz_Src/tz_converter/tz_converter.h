#ifndef __OT_CONVERTER_H_
#define __OT_CONVERTER_H_

#include "common_ot_util.h"

unsigned char Hex_to_uint8(unsigned char *hex_data);
unsigned char Hex_to_string(uint8_t *hex_data, uint16_t hex_length, uint8_t *target, uint16_t tar_max_length);
unsigned long Hex_to_Dec(unsigned char *hex_data, unsigned int data_count);
void Dec_to_Hex(unsigned int dec_val, unsigned char *hex_data, unsigned int data_max_count)	;
//void Dec_to_Char(unsigned int dec_val, unsigned char *char_data, unsigned int char_len, unsigned char char_dumy )	;
void Dec_to_Char(int dec_val, unsigned char *char_data, unsigned int char_len, unsigned char char_dumy );
int Char_to_Dec(unsigned char *char_data);
void str_n_copy(unsigned char *ch, unsigned int start_num, unsigned int str_count, unsigned char *copy_buff);
void char_shift(uint8_t *ch, uint16_t shift);
void str_cat(uint8_t *str1, uint8_t *str2, uint32_t max_length);
void str_n_cat(uint8_t *str1, uint32_t str1_count, uint32_t str1_max_length, uint8_t *str2, uint32_t str2_count);
unsigned char *str_str(unsigned char *ch_1, unsigned char *ch_2);
unsigned int str_len(unsigned char *ch);

void remove_data_self(uint8_t *pdata, uint8_t remove_char, uint32_t data_max_len);
void remove_data(uint8_t *pdata, uint8_t *remove_wd, uint8_t *target, uint32_t tar_max_len);
void remove_unit_data(uint8_t *pdata, uint32_t dt_len, uint8_t remove_wd, uint8_t *target, uint32_t tar_max_len);
uint8_t *Search_and_Copy(uint8_t *pdata, uint8_t *search_str, uint8_t *search_end, uint8_t *target, uint32_t tar_max_len);

void Reverse_Array_Byte(uint8_t *_ori_data, uint8_t *_tar_data, uint32_t data_size);

uint8_t OT_checksum(uint8_t *_ch, uint32_t _length, uint8_t init_dt);

double ClampDouble(double value, double min_value, double max_value);
float ClampFloat(float value, float min_value, float max_value);
int32_t ClampInt32(int32_t value, int32_t min_value, int32_t max_value);
int16_t ClampInt16(int16_t value, int16_t min_value, int16_t max_value);
int16_t MinInt16(int16_t a, int16_t b);
int16_t MaxInt16(int16_t a, int16_t b);

#endif //__OT_CONVERTER_H_

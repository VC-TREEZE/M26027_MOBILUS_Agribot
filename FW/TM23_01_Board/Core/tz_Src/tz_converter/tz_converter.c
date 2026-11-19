
#include "tz_converter.h"

#define false 	0
#define true 	1
#define na 		2

//CHAR_HEX("00~FF") -> uint8_t(0~255)
unsigned char Hex_to_uint8(unsigned char *hex_data)
{
	unsigned int count = 0;
	unsigned char buf =0;
	unsigned long sum=0;
	unsigned long calc=1;

	hex_data = hex_data + 1;
	while(2 > count)
	{
		if('0'<=*hex_data && '9'>=*hex_data)
		{
			buf = *hex_data - '0';
		}
		else if ('A'<=*hex_data && 'F'>=*hex_data)
		{
			buf = *hex_data - 'A' + 10;
		}
		else if ('a'<=*hex_data && 'f'>=*hex_data)
		{
			buf = *hex_data - 'a' + 10;
		}
		sum = sum + (buf * calc);

		calc *= 16;
		count++;
		--hex_data;
		buf=0;
	}
	hex_data++;

	return sum;
}

//CHAR_HEX -> Ascii_string
unsigned char Hex_to_string(uint8_t *hex_data, uint16_t hex_length, uint8_t *target, uint16_t tar_max_length)	//HEX����  DEC������ ����
{
	uint16_t cnt = 0;
	uint16_t tar_cnt = 0;

	if(str_len(hex_data) < hex_length)
	{
		return false;
	}

	while(cnt < hex_length)
	{
		if( tar_cnt >= tar_max_length )
		{
			return false;
		}
		target[tar_cnt++] = Hex_to_uint8(&hex_data[cnt]);
		cnt += 2;
	}

	return true;
}

//CHAR_HEX("0x00~0xFFFFFFFFFFFFFFFF") -> uint64_t
unsigned long Hex_to_Dec(unsigned char *hex_data, unsigned int data_count)	//HEX����  DEC������ ����
{
	unsigned int count = 0;
	unsigned char buf =0;
	unsigned long sum=0;
	unsigned long calc=1;

	hex_data = hex_data + data_count - 1;
	while(data_count > count)
	{
		if('0'<=*hex_data && '9'>=*hex_data)
		{
			buf = *hex_data - '0';
		}
		else if ('A'<=*hex_data && 'F'>=*hex_data)
		{
			buf = *hex_data - 'A' + 10;
		}
		else if ('a'<=*hex_data && 'f'>=*hex_data)
		{
			buf = *hex_data - 'a' + 10;
		}
		sum = sum + (buf * calc);

		calc *= 16;
		count++;
		--hex_data;
		buf=0;
	}
	hex_data++;

//	Dec_to_Char(sum,dec_data);

	return sum;
}

//0x00~0xFFFFFFFF(int) -> "0x00~0xFFFFFFFF"(char*)
void Dec_to_Hex(unsigned int dec_val, unsigned char *hex_data, unsigned int data_max_count)			//1000 -> "03E8"
{
	unsigned int dec_int = dec_val;
	unsigned int dec_remainder = 0;
	unsigned int data_count=data_max_count;

	while(0<data_count--)	// 4
	{
		dec_remainder = dec_int % 16;

		if(dec_remainder <= 9)
		{
			hex_data[data_count] = dec_remainder + '0';
		}
		else
		{
			hex_data[data_count] = (dec_remainder-10) + 'A';
		}
		dec_int /= 16;
	}
}

// 123456 -> "123456" or "  123456" or "00123456"
void Dec_to_Char(int dec_val, unsigned char *char_data, unsigned int char_len, unsigned char char_dumy )			//1000 -> ch[10]="______1000"
{
	unsigned int dec_int = (dec_val<0? (dec_val*(-1)) : dec_val);
	unsigned int data_count=0;
	unsigned int ch_count=0;
	unsigned char sam =0;

	do
	{
		data_count++;
		dec_int /= 10;
	}while(dec_int);
	dec_int = dec_val;



	while(ch_count < (char_len-data_count))
	{
		char_data[ch_count] = char_dumy;
		ch_count++;
	}
	if(dec_val<0)
	{
		char_data[ch_count-1] = '-';
	}

	ch_count = 0;
	dec_int = (dec_val<0? (dec_val*(-1)) : dec_val);
	while(ch_count < data_count)
	{
		sam = dec_int % 10;
		dec_int /= 10;

		ch_count++;
		char_data[char_len-ch_count] = sam + '0';
	}


//	while(0<data_count-sam)	// 4
//	{
//		sam++;
//		while(data_count<(char_len-ch_count))
//		{
//			char_data[ch_count] = char_dumy;
//			ch_count++;
//		}
//
//
//		dec_remainder = dec_int % 10;
//		char_data[(data_count-sam)+ch_count] = dec_remainder + '0';
//		dec_int /= 10;
//	}
}

// "123456" -> 123456
int Char_to_Dec(unsigned char *char_data)	//���̳ʽ� ǥ�� ����... (-1 = 0xFFFFFFFF)
{
	char is_minus = false;
	char is_plus = false;
	int dec_int = 0;
	unsigned int dec_calc = 1;
	unsigned int data_count = 0;//str_len(char_data);


	data_count = str_len(char_data);
	if(data_count == 0)
	{
		return 0xFFFFFFFF;
	}

	if(char_data[0] == '-')
	{
		is_minus = true;
	}
	else if(char_data[0] == '+')
	{
		is_plus = true;
	}

	while(0<data_count--)
	{
		if(is_minus == true || is_plus == true)
		{
			if(data_count == 0)
			{
				break;
			}
		}
		if(char_data[data_count] < '0' || char_data[data_count] > '9')
		{
			return 0xFFFFFFFF;
		}

		dec_int += ((char_data[data_count]-'0') * dec_calc);
		dec_calc *= 10;
	}

	if(is_minus == true)
	{
		dec_int *= (-1);
	}

	return dec_int;
}

// str1 = str1+str2   -> "123456" = "123" + "456"
void str_cat(uint8_t *str1, uint8_t *str2, uint32_t max_length)
{
	uint32_t str1_len=0;
	uint32_t str2_len=0;
	uint32_t count=0;
	str1_len = str_len(str1);
	str2_len = str_len(str2);

	for(count=0; count<str2_len; count++)
	{
		if(max_length > str1_len+count)
		{
			str1[str1_len+count] = str2[count];
		}
		else
		{
			break;
		}
	}
}

// "123456000"의 [3]부터 3개수정 "789" -> "123789000"
void str_n_cat(uint8_t *str1, uint32_t str1_count, uint32_t str1_max_length, uint8_t *str2, uint32_t str2_count)
{
	uint32_t str1_len=0;
	uint32_t str2_len=0;
	uint32_t count=0;
	str1_len = str1_count;
	str2_len = str2_count;

	for(count=0; count<str2_len; count++)
	{
		if(str1_max_length > str1_len+count)
		{
			str1[str1_len+count] = str2[count];
		}
		else
		{
			break;
		}
	}
}

// "123456789"의 [3]부터 3개 데이터 -> "567"
void str_n_copy(unsigned char *ch, unsigned int start_num, unsigned int str_count, unsigned char *copy_buff)
{
	unsigned int length =0;
	unsigned int count =0;
	unsigned int num =0;


	length = str_len(ch);

	for(count=start_num; count<length; count++)
	{
		if( num < str_count )
		{
			copy_buff[num] = ch[count];
		}
		num++;
	}
	//copy_buff[num] = 0;
}

// bug... not used!?   (ch[]의 여분의 '\0'공간 필요.)   "12\0\0\0\0", shift 2 -> "\0\012\0\0"
void char_shift(uint8_t *ch, uint16_t shift)
{
	uint16_t length =0;
	int16_t count = 0;

	uint8_t *pdata = ch + shift;

	length = str_len(ch) - 1;

	for(count=length; count>=0; count--)
	{
		pdata[count] = ch[count];
	}
}

// "12233344445555", "3344" -> pointer:&"3344445555"
unsigned char *str_str(unsigned char *ch_1, unsigned char *ch_2)
{
	unsigned int ch1_len=0, ch2_len=0;
	unsigned int ch1_count=0, ch2_count=0;
	unsigned char is_not_same = 1;

	ch1_len = str_len(ch_1);
	if(ch1_len == 0)	{return 0x00;}
	ch2_len = str_len(ch_2);
	if((ch2_len == 0) || (ch1_len<ch2_len))	{return 0x00;}

	for(ch1_count=0; ch1_count<ch1_len; ch1_count++)
	{
		if(ch_1[ch1_count] == ch_2[0])
		{
			is_not_same = 0;
			for(ch2_count=0; ch2_count<ch2_len; ch2_count++)
			{
				if(ch_1[ch1_count+ch2_count] != ch_2[ch2_count])
				{
					is_not_same = 1;
					break;
				}
			}
			if(is_not_same == 0)
			{
				break;
			}
		}

	}
	if(is_not_same != 0)	{ return 0x00;	}
	else	{	return ch_1 + ch1_count;	}
}



// "122333444455555\0" -> 15
unsigned int str_len(uint8_t *ch)
{
	unsigned int length=0;
	while(ch[length]!=0)
	{
		if(length >= 0xFFFFFFFF)
		{break;}
		length++;
	}
	return length;
}


// "122333444455555", remove:'3' -> "122444455555"
void remove_data_self(uint8_t *pdata, uint8_t remove_char, uint32_t data_max_len)
{
	uint16_t cnt = 0;
	uint16_t remove_cnt = 0;

	for(cnt=0; cnt<data_max_len; cnt++)
	{
		if(pdata[cnt] == remove_char)
		{
			remove_cnt++;
			continue;
		}
		pdata[cnt-remove_cnt] = pdata[cnt];
	}
	for(; remove_cnt > 0; remove_cnt--)
	{
		pdata[cnt-remove_cnt] = 0;
	}
}

// "122333444455555", remove:"3344" -> "12234455555"
void remove_data(uint8_t *pdata, uint8_t *remove_wd, uint8_t *target, uint32_t tar_max_len)
{
	uint16_t data_len = str_len(pdata);
	uint16_t remove_wd_len = str_len(remove_wd);
	uint16_t cnt = 0;
	uint8_t *pdata_str = pdata;
	uint8_t *pdata_end = 0x00;
	uint8_t set_sz = 0;

	fast_memory_set_zero(target, tar_max_len);
	for(cnt=0; cnt<data_len; )
	{
		pdata_end = str_str(pdata_str, remove_wd);
		if(pdata_end != 0x00)
		{
			if(  tar_max_len < set_sz+(pdata_end-pdata_str))
			{
				str_n_cat(target, set_sz, tar_max_len, pdata_str, (tar_max_len-set_sz));
				break;
			}
			str_n_cat(target, set_sz, tar_max_len, pdata_str, (pdata_end-pdata_str));
			set_sz += (pdata_end-pdata_str);
			cnt += ((pdata_end-pdata_str) + remove_wd_len);
			pdata_str = pdata_end + remove_wd_len;
		}
		else
		{
			if(  tar_max_len < set_sz+((&pdata[data_len])-pdata_str))
			{
				break;
			}
			str_n_cat(target, set_sz, tar_max_len, pdata_str, ((&pdata[data_len])-pdata_str));
			break;
		}
	}
}

// "122333444455555", remove:'3' -> "122444455555"
void remove_unit_data(uint8_t *pdata, uint32_t dt_len, uint8_t remove_wd, uint8_t *target, uint32_t tar_max_len)
{
	uint32_t data_len = dt_len;
	uint32_t cnt = 0;
	uint32_t set_sz = 0;

	fast_memory_set_zero(target, tar_max_len);
	for(cnt=0; cnt<data_len; cnt++)
	{
		if(pdata[cnt] == remove_wd)
		{
			continue;
		}
		target[set_sz++] = pdata[cnt];
		if(set_sz >= tar_max_len)
		{
			break;
		}
	}
}

// "122333444455555666666\r\n", str"34" end"\r\n" -> "3444455555666666"
uint8_t *Search_and_Copy(uint8_t *pdata, uint8_t *search_str, uint8_t *search_end, uint8_t *target, uint32_t tar_max_len)
{
	uint16_t data_len = str_len(pdata);
	uint8_t *addr_str = 0x00;
	uint8_t *end_str = 0x00;

	fast_memory_set_zero(target, tar_max_len);

	if(search_str == 0x00)
	{
		addr_str = pdata;
	}
	else
	{
		addr_str = str_str(pdata, search_str);
		if(addr_str == 0x00)
		{
			return 0x00;
		}
		addr_str += str_len(search_str);
	}


	if(search_end == 0x00)
	{
		if(str_len(addr_str) < tar_max_len)
		{
			fast_memory_copy(addr_str, target, str_len(addr_str));
			end_str = addr_str + str_len(addr_str);
		}
		else
		{
			fast_memory_copy(addr_str, target, tar_max_len);
			end_str = addr_str + tar_max_len;
		}
	}
	else
	{
		end_str = str_str(addr_str, search_end);
		if(end_str == 0x00)
		{
			if(tar_max_len < (&pdata[data_len]-addr_str))
			{
				fast_memory_copy(addr_str, target, tar_max_len);
			}
			else
			{
				fast_memory_copy(addr_str, target, (&pdata[data_len]-addr_str));
			}
			return 0x00;
		}
		else
		{
			if(tar_max_len < (end_str-addr_str))
			{
				fast_memory_copy(addr_str, target, tar_max_len);
			}
			else
			{
				fast_memory_copy(addr_str, target, (end_str-addr_str));
			}
		}
	}

	return (end_str + str_len(search_end));
}

void Reverse_Array_Byte(uint8_t *_ori_data, uint8_t *_tar_data, uint32_t data_size)
{
	uint32_t cnt = 0;
	for(cnt = 0; cnt<data_size; cnt++)
	{
		_tar_data[cnt] = _ori_data[data_size-1-cnt];
	}
}


uint8_t OT_checksum(uint8_t *_ch, uint32_t _length, uint8_t init_dt)
{
	uint8_t checksum = init_dt;
	uint32_t count=0;

	for(count=0; count<_length; count++)
	{
		checksum ^= _ch[count];
	}
	return checksum;
}




// /* ============================================================
//  * HELPER FUNCTIONS
//  * ============================================================ */
double ClampDouble(double value, double min_value, double max_value)
{
    if (value > max_value)
    {
        return max_value;
    }
    else if (value < min_value)
    {
        return min_value;
    }
    else
    {
        return value;
    }
}

float ClampFloat(float value, float min_value, float max_value)
{
    if (value > max_value)
    {
        return max_value;
    }
    else if (value < min_value)
    {
        return min_value;
    }
    else
    {
        return value;
    }
}

int32_t ClampInt32(int32_t value, int32_t min_value, int32_t max_value)
{
    if (value > max_value)
    {
        return max_value;
    }
    else if (value < min_value)
    {
        return min_value;
    }
    else
    {
        return value;
    }
}

int16_t ClampInt16(int16_t value, int16_t min_value, int16_t max_value)
{
    if (value > max_value)
    {
        return max_value;
    }
    else if (value < min_value)
    {
        return min_value;
    }
    else
    {
        return value;
    }
}

int16_t MinInt16(int16_t a, int16_t b)
{
    return (a < b) ? a : b;
}

int16_t MaxInt16(int16_t a, int16_t b)
{
    return (a > b) ? a : b;
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "tz_fast_mem_util.h"


void normal_memcpy(uint8_t *pSrc , uint8_t *pDes, uint32_t size)
{
uint32_t index;

	for(index = 0; index < size; index++)
	{
		pDes[index] = pSrc[index];
	}
}


void _fast_memory_set_zero_base(uint8_t * p_target, uint32_t nCopySize)
{
uint32_t nLoopCount = nCopySize;

	if(!(p_target && nCopySize)) {return ; }

	--p_target;
	nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }
	switch(nCopySize & 7)
	{
	case 0:
		do {
			*(++p_target) = 0x00;
	case 7: *(++p_target) = 0x00;
	case 6: *(++p_target) = 0x00;
	case 5: *(++p_target) = 0x00;
	case 4: *(++p_target) = 0x00;
	case 3: *(++p_target) = 0x00;
	case 2: *(++p_target) = 0x00;
	case 1: *(++p_target) = 0x00;
		}while(nLoopCount--);
	}
}
void _fast_memory_set_zero(uint8_t * p_target, uint32_t nCopySize)
{
uint32_t nLoopCount = nCopySize;
uint32_t *p32_target = 0x00;


	if(!(p_target && nCopySize)) {return ; }

	nLoopCount >>= 2;
	if(0 != (nCopySize & 3))
	{
		--p_target;
		switch(nCopySize & 3)
		{
			case 3: *(++p_target) = 0x00;
			/* no break */
			case 2: *(++p_target) = 0x00;
			/* no break */
			case 1: *(++p_target) = 0x00;
			p_target++;
			break;
			default:
			break;
		}
	}
	if(nLoopCount == 0){ return ; }

	nCopySize = nLoopCount;

	p32_target = (uint32_t *)p_target;

	--p32_target;
	nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }

	switch(nCopySize & 7)
	{
	case 0:
		do {
			*(++p32_target) = 0x00;
	case 7: *(++p32_target) = 0x00;
	case 6: *(++p32_target) = 0x00;
	case 5: *(++p32_target) = 0x00;
	case 4: *(++p32_target) = 0x00;
	case 3: *(++p32_target) = 0x00;
	case 2: *(++p32_target) = 0x00;
	case 1: *(++p32_target) = 0x00;
		}while(nLoopCount--);
	}

return ;
}



void _fast_memory_set_base(uint8_t * p_target, uint8_t set_data, uint32_t nCopySize)
{
	uint32_t nLoopCount = nCopySize;

	if(!(p_target && nCopySize)) {return ; }

	--p_target;
	nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }
	switch(nCopySize & 7)
	{
	case 0:
		do {
			*(++p_target) = set_data;
	case 7: *(++p_target) = set_data;
	case 6: *(++p_target) = set_data;
	case 5: *(++p_target) = set_data;
	case 4: *(++p_target) = set_data;
	case 3: *(++p_target) = set_data;
	case 2: *(++p_target) = set_data;
	case 1: *(++p_target) = set_data;
		}while(nLoopCount--);
	}
}

void _fast_memory_set(uint8_t * p_target, uint8_t set_data, uint32_t nCopySize)
{
uint32_t nLoopCount = nCopySize;
uint32_t *p32_target = 0x00;
uint32_t _32_setdata;
uint8_t *p32_setdata = (uint8_t *)&_32_setdata;

	if(!(p_target && nCopySize)) {return ; }

	nLoopCount >>= 2;
	if(0 != (nCopySize & 3))
	{
		--p_target;
		switch(nCopySize & 3)
		{
			case 3: *(++p_target) = set_data;
			/* no break */
			case 2: *(++p_target) = set_data;
			/* no break */
			case 1: *(++p_target) = set_data;
			p_target++;
			break;
			default:
			break;
		}
	}
	if(nLoopCount == 0){ return ; }

	nCopySize = nLoopCount;

	p32_target = (uint32_t *)p_target;
	p32_setdata[0] = set_data;
	p32_setdata[1] = set_data;
	p32_setdata[2] = set_data;
	p32_setdata[3] = set_data;

	--p32_target;
	nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }

	switch(nCopySize & 7)
	{
	case 0:
		do {
			*(++p32_target) = _32_setdata;
	case 7: *(++p32_target) = _32_setdata;
	case 6: *(++p32_target) = _32_setdata;
	case 5: *(++p32_target) = _32_setdata;
	case 4: *(++p32_target) = _32_setdata;
	case 3: *(++p32_target) = _32_setdata;
	case 2: *(++p32_target) = _32_setdata;
	case 1: *(++p32_target) = _32_setdata;
		}while(nLoopCount--);
	}

return ;
}


uint32_t _fast_memory_compare_f(const uint8_t * p_ref, uint8_t * p_target, uint32_t nCompareSize)
{
uint32_t nLoopCount = nCompareSize;
uint32_t *p32_target = 0x00;
const uint32_t *p32_ref = 0x00;

	if(!(p_target && p_ref && nCompareSize)) {return false; }

	nLoopCount >>= 2;
	if(0 != (nCompareSize & 3))
	{
		--p_target; --p_ref;
		switch(nCompareSize & 3)
		{
			case 3: if(*(++p_target) ^ *(++p_ref)) { return false; }
			/* no break */
			case 2: if(*(++p_target) ^ *(++p_ref)) { return false; }
			/* no break */
			case 1: if(*(++p_target) ^ *(++p_ref)) { return false; }
			p_target++; p_ref++;
			break;
			default:
			break;
		}
	}
	if(nLoopCount == 0){ return true; }

	nCompareSize = nLoopCount;

	p32_target = (uint32_t *)p_target;
	p32_ref = (const uint32_t *)p_ref;

	--p32_target; --p32_ref;
	nLoopCount >>= 3;
	if(0 == (nCompareSize & 7)) { nLoopCount--; }

	switch(nCompareSize & 7)
	{
	case 0:
		do {
			if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 7: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 6: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 5: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 4: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 3: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 2: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 1: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
		}while(nLoopCount--);
	}

return true;
}


uint32_t _fast_memory_compare(uint8_t * p_ref, uint8_t*  p_target, uint32_t nCompareSize)
{
uint32_t nLoopCount = nCompareSize;
uint32_t *p32_target = 0x00;
uint32_t *p32_ref = 0x00;

	if(!(p_target && p_ref && nCompareSize)) {return false; }

	nLoopCount >>= 2;
	if(0 != (nCompareSize & 3))
	{
		--p_target; --p_ref;
		switch(nCompareSize & 3)
		{
			case 3: if(*(++p_target) ^ *(++p_ref)) { return false; }
			/* no break */
			case 2: if(*(++p_target) ^ *(++p_ref)) { return false; }
			/* no break */
			case 1: if(*(++p_target) ^ *(++p_ref)) { return false; }
			p_target++; p_ref++;
			break;
			default:
			break;
		}
	}
	if(nLoopCount == 0){ return true; }

	nCompareSize = nLoopCount;

	p32_target = (uint32_t *)p_target;
	p32_ref = (uint32_t *)p_ref;

	--p32_target; --p32_ref;
	nLoopCount >>= 3;
	if(0 == (nCompareSize & 7)) { nLoopCount--; }

	switch(nCompareSize & 7)
	{
	case 0:
		do {
			if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 7: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 6: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 5: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 4: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 3: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 2: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
	case 1: if(*(++p32_target) ^ *(++p32_ref)) { return false; }
		}while(nLoopCount--);
	}

return true;
}


uint32_t _fast_memory_compare_base(uint8_t * p_ref, uint8_t*  p_target, uint32_t nCompareSize)
{
uint32_t nLoopCount = nCompareSize;


	if(!(p_target && p_ref && nCompareSize)) {return false; }

	--p_target; --p_ref;
	nLoopCount >>= 3;
	if(0 == (nCompareSize & 7)) { nLoopCount--; }

	switch(nCompareSize & 7)
	{
	case 0:
		do {
			if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 7: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 6: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 5: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 4: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 3: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 2: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 1: if(*(++p_target) ^ *(++p_ref)) { return false; }
		}while(nLoopCount--);
	}

return true;
}

uint32_t _fast_memory_compare_f_base(const uint8_t * p_ref, uint8_t * p_target, uint32_t nCompareSize)
{
uint32_t nLoopCount = nCompareSize;

	if(!(p_target && p_ref && nCompareSize)) {return false; }

	--p_target; --p_ref;
	nLoopCount >>= 3;
	if(0 == (nCompareSize & 7)) { nLoopCount--; }

	switch(nCompareSize & 7)
	{
	case 0:
		do {
			if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 7: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 6: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 5: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 4: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 3: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 2: if(*(++p_target) ^ *(++p_ref)) { return false; }
	case 1: if(*(++p_target) ^ *(++p_ref)) { return false; }
		}while(nLoopCount--);
	}
return true;
}


void _fast_memory_copy_f(const uint8_t * pSrc,  uint8_t * pDes , uint32_t nCopySize)
{
uint32_t nLoopCount = nCopySize;
uint32_t *p32_Des = 0x00;
const uint32_t *p32_Src = 0x00;

	if(!(pDes && pSrc && nCopySize)) {return ; }

	nLoopCount >>= 2;
	if(0 != (nCopySize & 3))
	{
		--pDes; --pSrc;
		switch(nCopySize & 3)
		{
			case 3: *(++pDes) = *(++pSrc);
			/* no break */
			case 2: *(++pDes) = *(++pSrc);
			/* no break */
			case 1: *(++pDes) = *(++pSrc);
			pDes++; pSrc++;
			break;
			default:
			break;
		}
	}
	if(nLoopCount == 0){ return ; }

	nCopySize = nLoopCount;

	p32_Des = (uint32_t *)pDes;
	p32_Src = (const uint32_t *)pSrc;

	--p32_Des; --p32_Src;
	nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }

	switch(nCopySize & 7)
	{
	case 0:
		do {
			*(++p32_Des) = *(++p32_Src);
	case 7: *(++p32_Des) = *(++p32_Src);
	case 6: *(++p32_Des) = *(++p32_Src);
	case 5: *(++p32_Des) = *(++p32_Src);
	case 4: *(++p32_Des) = *(++p32_Src);
	case 3: *(++p32_Des) = *(++p32_Src);
	case 2: *(++p32_Des) = *(++p32_Src);
	case 1: *(++p32_Des) = *(++p32_Src);
		}while(nLoopCount--);
	}

return ;
}

void _fast_memory_copy(uint8_t * pSrc, uint8_t* pDes, uint32_t nCopySize)
{
uint32_t nLoopCount = nCopySize;
uint32_t *p32_Des = 0x00;
uint32_t *p32_Src = 0x00;

	if(!(pDes && pSrc && nCopySize)) {return ; }

	nLoopCount >>= 2;
	if(0 != (nCopySize & 3))
	{
		--pDes; --pSrc;
		switch(nCopySize & 3)
		{
			case 3: *(++pDes) = *(++pSrc);
			/* no break */
			case 2: *(++pDes) = *(++pSrc);
			/* no break */
			case 1: *(++pDes) = *(++pSrc);
			pDes++; pSrc++;
			break;
			default:
			break;
		}
	}
	if(nLoopCount == 0){ return ; }

	nCopySize = nLoopCount;

	p32_Des = (uint32_t *)pDes;
	p32_Src = (uint32_t *)pSrc;

	--p32_Des; --p32_Src;
	nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }

	switch(nCopySize & 7)
	{
	case 0:
		do {
			*(++p32_Des) = *(++p32_Src);
	case 7: *(++p32_Des) = *(++p32_Src);
	case 6: *(++p32_Des) = *(++p32_Src);
	case 5: *(++p32_Des) = *(++p32_Src);
	case 4: *(++p32_Des) = *(++p32_Src);
	case 3: *(++p32_Des) = *(++p32_Src);
	case 2: *(++p32_Des) = *(++p32_Src);
	case 1: *(++p32_Des) = *(++p32_Src);
		}while(nLoopCount--);
	}

return ;
}


void _fast_memory_copy_base(uint8_t * pSrc, uint8_t* pDes, uint32_t nCopySize)
{
uint32_t nLoopCount = nCopySize;

    if(!(pDes && pSrc && nCopySize)) {return ; }

    --pDes; --pSrc;
    nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }
    switch(nCopySize & 7)
    {
    case 0:
        do {
                *(++pDes) = *(++pSrc);
            case 7: *(++pDes) = *(++pSrc);
            case 6: *(++pDes) = *(++pSrc);
            case 5: *(++pDes) = *(++pSrc);
            case 4: *(++pDes) = *(++pSrc);
            case 3: *(++pDes) = *(++pSrc);
            case 2: *(++pDes) = *(++pSrc);
            case 1: *(++pDes) = *(++pSrc);
        }while(nLoopCount--);
    }
}


void _fast_memory_copy_f_base(const uint8_t * pSrc,  uint8_t * pDes , uint32_t nCopySize)
{
	uint32_t nLoopCount = nCopySize;

	if(!(pDes && pSrc && nCopySize)) {return ; }

	--pDes; --pSrc;
	nLoopCount >>= 3;
	if(0 == (nCopySize & 7)) { nLoopCount--; }
	switch(nCopySize & 7)
	{
	case 0:
		do {
				*(++pDes) = *(++pSrc);
			case 7: *(++pDes) = *(++pSrc);
			case 6: *(++pDes) = *(++pSrc);
			case 5: *(++pDes) = *(++pSrc);
			case 4: *(++pDes) = *(++pSrc);
			case 3: *(++pDes) = *(++pSrc);
			case 2: *(++pDes) = *(++pSrc);
			case 1: *(++pDes) = *(++pSrc);
		}while(nLoopCount--);
	}
}


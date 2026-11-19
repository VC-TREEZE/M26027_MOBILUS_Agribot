#ifndef __OT_FAST_MEM_UTIL_H_
#define __OT_FAST_MEM_UTIL_H_

#include "common_ot_util.h"

void normal_memcpy(uint8_t *pSrc , uint8_t *pDes, uint32_t size);
void _fast_memory_copy_f(const uint8_t * pSrc,  uint8_t * pDes , uint32_t nCopySize);
void _fast_memory_copy(uint8_t * pSrc, uint8_t* pDes, uint32_t nCopySize);
uint32_t _fast_memory_compare(uint8_t * p_ref, uint8_t*  p_target, uint32_t nCompareSize);
uint32_t _fast_memory_compare_f(const uint8_t * p_ref, uint8_t * p_target, uint32_t nCompareSize);
void _fast_memory_set(uint8_t * p_target, uint8_t set_data, uint32_t nCopySize);
void _fast_memory_set_zero(uint8_t * p_target, uint32_t nCopySize);

void _fast_memory_copy2(uint8_t * pSrc, uint8_t* pDes, uint32_t nCopySize);
uint32_t _fast_memory_compare2(uint8_t * p_ref, uint8_t*  p_target, uint32_t nCompareSize);



#define fast_memory_set_zero(pDes, nCopySize)					_fast_memory_set_zero((uint8_t *) (pDes), sizeof((pDes)[0])*(nCopySize))
#define fast_memory_copy(pDes, Base, nCopySize)						_fast_memory_copy((uint8_t *)(pDes), (uint8_t *)(Base), sizeof((pDes)[0])*(nCopySize))
#define fast_memory_set_base(pDes, Base, nCopySize)				_fast_memory_set_base((uint8_t *) (pDes), (uint8_t *)(Base), sizeof((pDes)[0])*(nCopySize))
#define fast_memory_compare(pDes, Base, nCopySize)				_fast_memory_compare((uint8_t *) (pDes), (uint8_t *)(Base), sizeof((pDes)[0])*(nCopySize))



#endif //__OT_FAST_MEM_UTIL_H_

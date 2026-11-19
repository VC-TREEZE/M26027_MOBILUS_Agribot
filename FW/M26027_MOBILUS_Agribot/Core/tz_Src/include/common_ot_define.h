#ifndef __PROJECT_COMMON_DEFINE_H_
#define __PROJECT_COMMON_DEFINE_H_

//////////////////////////////////////////////////////////////////////////
//
#include "main.h"
#include "setjmp.h"

////////////////////////////////////////////////////////////////////////////////////
// ������

typedef uint8_t(*fn_process)(void);
typedef unsigned char bool;


////////////////////////////////////////////////////////////////////////////////////
// Bool

#define NO							0
#define YES							1
	    
#define HIGH						1
#define LOW							0

#define FALSE						0
#define TRUE						1


#define false						0
#define true						1

#define ENABLE						1
#define DISABLE						0

#define OFF							0
#define ON							1

#define IDLE						0
#define BUSY						1

#define STOP						2
#define NA							2

#define DATA_TYPE_BOOL				0
#define DATA_TYPE_CHAR				1
#define DATA_TYPE_INT				2
#define DATA_TYPE_STRING			3
////////////////////////////////////////////////////////////////////////////////////
// TEST RESULT
#define RETURN_OK                   0
#define RETURN_ERROR                1
#define RETURN_STOP                 2
#define RETURN_WAIT					3

////////////////////////////////////////////////////////////////////////////////////








#endif //__PROJECT_COMMON_DEFINE_H_

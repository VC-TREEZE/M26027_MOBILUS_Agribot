#ifndef ___DEVICE_FLASH_H_
#define ___DEVICE_FLASH_H_

#include "main.h"
#include "string.h"

#define POINTER_ADDRESS(Address)			((uint8_t *)Address)

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Base address of the Flash sectors */
#define	ADDR_FLASH_SECTOR_0		((uint32_t)	0x8000000)			/* Base @ of SECTOR 0,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_1		((uint32_t)	0x8000800)			/* Base @ of SECTOR 1,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_2		((uint32_t)	0x8001000)			/* Base @ of SECTOR 2,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_3		((uint32_t)	0x8001800)			/* Base @ of SECTOR 3,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_4		((uint32_t)	0x8002000)			/* Base @ of SECTOR 4,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_5		((uint32_t)	0x8002800)			/* Base @ of SECTOR 5,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_6		((uint32_t)	0x8003000)			/* Base @ of SECTOR 6,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_7		((uint32_t)	0x8003800)			/* Base @ of SECTOR 7,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_8		((uint32_t)	0x8004000)			/* Base @ of SECTOR 8,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_9		((uint32_t)	0x8004800)			/* Base @ of SECTOR 9,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_10		((uint32_t)	0x8005000)			/* Base @ of SECTOR 10,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_11		((uint32_t)	0x8005800)			/* Base @ of SECTOR 11,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_12		((uint32_t)	0x8006000)			/* Base @ of SECTOR 12,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_13		((uint32_t)	0x8006800)			/* Base @ of SECTOR 13,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_14		((uint32_t)	0x8007000)			/* Base @ of SECTOR 14,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_15		((uint32_t)	0x8007800)			/* Base @ of SECTOR 15,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_16		((uint32_t)	0x8008000)			/* Base @ of SECTOR 16,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_17		((uint32_t)	0x8008800)			/* Base @ of SECTOR 17,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_18		((uint32_t)	0x8009000)			/* Base @ of SECTOR 18,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_19		((uint32_t)	0x8009800)			/* Base @ of SECTOR 19,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_20		((uint32_t)	0x800A000)			/* Base @ of SECTOR 20,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_21		((uint32_t)	0x800A800)			/* Base @ of SECTOR 21,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_22		((uint32_t)	0x800B000)			/* Base @ of SECTOR 22,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_23		((uint32_t)	0x800B800)			/* Base @ of SECTOR 23,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_24		((uint32_t)	0x800C000)			/* Base @ of SECTOR 24,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_25		((uint32_t)	0x800C800)			/* Base @ of SECTOR 25,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_26		((uint32_t)	0x800D000)			/* Base @ of SECTOR 26,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_27		((uint32_t)	0x800D800)			/* Base @ of SECTOR 27,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_28		((uint32_t)	0x800E000)			/* Base @ of SECTOR 28,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_29		((uint32_t)	0x800E800)			/* Base @ of SECTOR 29,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_30		((uint32_t)	0x800F000)			/* Base @ of SECTOR 30,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_31		((uint32_t)	0x800F800)			/* Base @ of SECTOR 31,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_32		((uint32_t)	0x8010000)			/* Base @ of SECTOR 32,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_33		((uint32_t)	0x8010800)			/* Base @ of SECTOR 33,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_34		((uint32_t)	0x8011000)			/* Base @ of SECTOR 34,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_35		((uint32_t)	0x8011800)			/* Base @ of SECTOR 35,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_36		((uint32_t)	0x8012000)			/* Base @ of SECTOR 36,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_37		((uint32_t)	0x8012800)			/* Base @ of SECTOR 37,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_38		((uint32_t)	0x8013000)			/* Base @ of SECTOR 38,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_39		((uint32_t)	0x8013800)			/* Base @ of SECTOR 39,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_40		((uint32_t)	0x8014000)			/* Base @ of SECTOR 40,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_41		((uint32_t)	0x8014800)			/* Base @ of SECTOR 41,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_42		((uint32_t)	0x8015000)			/* Base @ of SECTOR 42,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_43		((uint32_t)	0x8015800)			/* Base @ of SECTOR 43,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_44		((uint32_t)	0x8016000)			/* Base @ of SECTOR 44,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_45		((uint32_t)	0x8016800)			/* Base @ of SECTOR 45,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_46		((uint32_t)	0x8017000)			/* Base @ of SECTOR 46,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_47		((uint32_t)	0x8017800)			/* Base @ of SECTOR 47,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_48		((uint32_t)	0x8018000)			/* Base @ of SECTOR 48,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_49		((uint32_t)	0x8018800)			/* Base @ of SECTOR 49,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_50		((uint32_t)	0x8019000)			/* Base @ of SECTOR 50,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_51		((uint32_t)	0x8019800)			/* Base @ of SECTOR 51,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_52		((uint32_t)	0x801A000)			/* Base @ of SECTOR 52,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_53		((uint32_t)	0x801A800)			/* Base @ of SECTOR 53,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_54		((uint32_t)	0x801B000)			/* Base @ of SECTOR 54,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_55		((uint32_t)	0x801B800)			/* Base @ of SECTOR 55,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_56		((uint32_t)	0x801C000)			/* Base @ of SECTOR 56,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_57		((uint32_t)	0x801C800)			/* Base @ of SECTOR 57,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_58		((uint32_t)	0x801D000)			/* Base @ of SECTOR 58,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_59		((uint32_t)	0x801D800)			/* Base @ of SECTOR 59,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_60		((uint32_t)	0x801E000)			/* Base @ of SECTOR 60,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_61		((uint32_t)	0x801E800)			/* Base @ of SECTOR 61,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_62		((uint32_t)	0x801F000)			/* Base @ of SECTOR 62,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_63		((uint32_t)	0x801F800)			/* Base @ of SECTOR 63,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_64		((uint32_t)	0x8020000)			/* Base @ of SECTOR 64,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_65		((uint32_t)	0x8020800)			/* Base @ of SECTOR 65,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_66		((uint32_t)	0x8021000)			/* Base @ of SECTOR 66,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_67		((uint32_t)	0x8021800)			/* Base @ of SECTOR 67,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_68		((uint32_t)	0x8022000)			/* Base @ of SECTOR 68,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_69		((uint32_t)	0x8022800)			/* Base @ of SECTOR 69,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_70		((uint32_t)	0x8023000)			/* Base @ of SECTOR 70,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_71		((uint32_t)	0x8023800)			/* Base @ of SECTOR 71,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_72		((uint32_t)	0x8024000)			/* Base @ of SECTOR 72,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_73		((uint32_t)	0x8024800)			/* Base @ of SECTOR 73,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_74		((uint32_t)	0x8025000)			/* Base @ of SECTOR 74,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_75		((uint32_t)	0x8025800)			/* Base @ of SECTOR 75,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_76		((uint32_t)	0x8026000)			/* Base @ of SECTOR 76,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_77		((uint32_t)	0x8026800)			/* Base @ of SECTOR 77,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_78		((uint32_t)	0x8027000)			/* Base @ of SECTOR 78,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_79		((uint32_t)	0x8027800)			/* Base @ of SECTOR 79,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_80		((uint32_t)	0x8028000)			/* Base @ of SECTOR 80,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_81		((uint32_t)	0x8028800)			/* Base @ of SECTOR 81,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_82		((uint32_t)	0x8029000)			/* Base @ of SECTOR 82,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_83		((uint32_t)	0x8029800)			/* Base @ of SECTOR 83,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_84		((uint32_t)	0x802A000)			/* Base @ of SECTOR 84,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_85		((uint32_t)	0x802A800)			/* Base @ of SECTOR 85,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_86		((uint32_t)	0x802B000)			/* Base @ of SECTOR 86,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_87		((uint32_t)	0x802B800)			/* Base @ of SECTOR 87,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_88		((uint32_t)	0x802C000)			/* Base @ of SECTOR 88,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_89		((uint32_t)	0x802C800)			/* Base @ of SECTOR 89,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_90		((uint32_t)	0x802D000)			/* Base @ of SECTOR 90,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_91		((uint32_t)	0x802D800)			/* Base @ of SECTOR 91,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_92		((uint32_t)	0x802E000)			/* Base @ of SECTOR 92,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_93		((uint32_t)	0x802E800)			/* Base @ of SECTOR 93,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_94		((uint32_t)	0x802F000)			/* Base @ of SECTOR 94,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_95		((uint32_t)	0x802F800)			/* Base @ of SECTOR 95,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_96		((uint32_t)	0x8030000)			/* Base @ of SECTOR 96,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_97		((uint32_t)	0x8030800)			/* Base @ of SECTOR 97,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_98		((uint32_t)	0x8031000)			/* Base @ of SECTOR 98,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_99		((uint32_t)	0x8031800)			/* Base @ of SECTOR 99,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_100		((uint32_t)	0x8032000)			/* Base @ of SECTOR 100,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_101		((uint32_t)	0x8032800)			/* Base @ of SECTOR 101,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_102		((uint32_t)	0x8033000)			/* Base @ of SECTOR 102,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_103		((uint32_t)	0x8033800)			/* Base @ of SECTOR 103,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_104		((uint32_t)	0x8034000)			/* Base @ of SECTOR 104,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_105		((uint32_t)	0x8034800)			/* Base @ of SECTOR 105,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_106		((uint32_t)	0x8035000)			/* Base @ of SECTOR 106,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_107		((uint32_t)	0x8035800)			/* Base @ of SECTOR 107,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_108		((uint32_t)	0x8036000)			/* Base @ of SECTOR 108,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_109		((uint32_t)	0x8036800)			/* Base @ of SECTOR 109,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_110		((uint32_t)	0x8037000)			/* Base @ of SECTOR 110,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_111		((uint32_t)	0x8037800)			/* Base @ of SECTOR 111,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_112		((uint32_t)	0x8038000)			/* Base @ of SECTOR 112,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_113		((uint32_t)	0x8038800)			/* Base @ of SECTOR 113,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_114		((uint32_t)	0x8039000)			/* Base @ of SECTOR 114,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_115		((uint32_t)	0x8039800)			/* Base @ of SECTOR 115,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_116		((uint32_t)	0x803A000)			/* Base @ of SECTOR 116,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_117		((uint32_t)	0x803A800)			/* Base @ of SECTOR 117,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_118		((uint32_t)	0x803B000)			/* Base @ of SECTOR 118,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_119		((uint32_t)	0x803B800)			/* Base @ of SECTOR 119,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_120		((uint32_t)	0x803C000)			/* Base @ of SECTOR 120,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_121		((uint32_t)	0x803C800)			/* Base @ of SECTOR 121,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_122		((uint32_t)	0x803D000)			/* Base @ of SECTOR 122,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_123		((uint32_t)	0x803D800)			/* Base @ of SECTOR 123,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_124		((uint32_t)	0x803E000)			/* Base @ of SECTOR 124,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_125		((uint32_t)	0x803E800)			/* Base @ of SECTOR 125,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_126		((uint32_t)	0x803F000)			/* Base @ of SECTOR 126,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_127		((uint32_t)	0x803F800)			/* Base @ of SECTOR 127,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_128		((uint32_t)	0x8040000)			/* Base @ of SECTOR 128,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_129		((uint32_t)	0x8040800)			/* Base @ of SECTOR 129,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_130		((uint32_t)	0x8041000)			/* Base @ of SECTOR 130,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_131		((uint32_t)	0x8041800)			/* Base @ of SECTOR 131,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_132		((uint32_t)	0x8042000)			/* Base @ of SECTOR 132,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_133		((uint32_t)	0x8042800)			/* Base @ of SECTOR 133,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_134		((uint32_t)	0x8043000)			/* Base @ of SECTOR 134,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_135		((uint32_t)	0x8043800)			/* Base @ of SECTOR 135,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_136		((uint32_t)	0x8044000)			/* Base @ of SECTOR 136,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_137		((uint32_t)	0x8044800)			/* Base @ of SECTOR 137,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_138		((uint32_t)	0x8045000)			/* Base @ of SECTOR 138,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_139		((uint32_t)	0x8045800)			/* Base @ of SECTOR 139,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_140		((uint32_t)	0x8046000)			/* Base @ of SECTOR 140,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_141		((uint32_t)	0x8046800)			/* Base @ of SECTOR 141,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_142		((uint32_t)	0x8047000)			/* Base @ of SECTOR 142,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_143		((uint32_t)	0x8047800)			/* Base @ of SECTOR 143,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_144		((uint32_t)	0x8048000)			/* Base @ of SECTOR 144,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_145		((uint32_t)	0x8048800)			/* Base @ of SECTOR 145,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_146		((uint32_t)	0x8049000)			/* Base @ of SECTOR 146,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_147		((uint32_t)	0x8049800)			/* Base @ of SECTOR 147,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_148		((uint32_t)	0x804A000)			/* Base @ of SECTOR 148,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_149		((uint32_t)	0x804A800)			/* Base @ of SECTOR 149,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_150		((uint32_t)	0x804B000)			/* Base @ of SECTOR 150,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_151		((uint32_t)	0x804B800)			/* Base @ of SECTOR 151,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_152		((uint32_t)	0x804C000)			/* Base @ of SECTOR 152,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_153		((uint32_t)	0x804C800)			/* Base @ of SECTOR 153,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_154		((uint32_t)	0x804D000)			/* Base @ of SECTOR 154,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_155		((uint32_t)	0x804D800)			/* Base @ of SECTOR 155,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_156		((uint32_t)	0x804E000)			/* Base @ of SECTOR 156,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_157		((uint32_t)	0x804E800)			/* Base @ of SECTOR 157,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_158		((uint32_t)	0x804F000)			/* Base @ of SECTOR 158,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_159		((uint32_t)	0x804F800)			/* Base @ of SECTOR 159,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_160		((uint32_t)	0x8050000)			/* Base @ of SECTOR 160,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_161		((uint32_t)	0x8050800)			/* Base @ of SECTOR 161,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_162		((uint32_t)	0x8051000)			/* Base @ of SECTOR 162,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_163		((uint32_t)	0x8051800)			/* Base @ of SECTOR 163,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_164		((uint32_t)	0x8052000)			/* Base @ of SECTOR 164,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_165		((uint32_t)	0x8052800)			/* Base @ of SECTOR 165,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_166		((uint32_t)	0x8053000)			/* Base @ of SECTOR 166,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_167		((uint32_t)	0x8053800)			/* Base @ of SECTOR 167,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_168		((uint32_t)	0x8054000)			/* Base @ of SECTOR 168,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_169		((uint32_t)	0x8054800)			/* Base @ of SECTOR 169,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_170		((uint32_t)	0x8055000)			/* Base @ of SECTOR 170,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_171		((uint32_t)	0x8055800)			/* Base @ of SECTOR 171,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_172		((uint32_t)	0x8056000)			/* Base @ of SECTOR 172,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_173		((uint32_t)	0x8056800)			/* Base @ of SECTOR 173,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_174		((uint32_t)	0x8057000)			/* Base @ of SECTOR 174,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_175		((uint32_t)	0x8057800)			/* Base @ of SECTOR 175,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_176		((uint32_t)	0x8058000)			/* Base @ of SECTOR 176,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_177		((uint32_t)	0x8058800)			/* Base @ of SECTOR 177,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_178		((uint32_t)	0x8059000)			/* Base @ of SECTOR 178,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_179		((uint32_t)	0x8059800)			/* Base @ of SECTOR 179,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_180		((uint32_t)	0x805A000)			/* Base @ of SECTOR 180,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_181		((uint32_t)	0x805A800)			/* Base @ of SECTOR 181,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_182		((uint32_t)	0x805B000)			/* Base @ of SECTOR 182,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_183		((uint32_t)	0x805B800)			/* Base @ of SECTOR 183,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_184		((uint32_t)	0x805C000)			/* Base @ of SECTOR 184,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_185		((uint32_t)	0x805C800)			/* Base @ of SECTOR 185,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_186		((uint32_t)	0x805D000)			/* Base @ of SECTOR 186,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_187		((uint32_t)	0x805D800)			/* Base @ of SECTOR 187,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_188		((uint32_t)	0x805E000)			/* Base @ of SECTOR 188,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_189		((uint32_t)	0x805E800)			/* Base @ of SECTOR 189,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_190		((uint32_t)	0x805F000)			/* Base @ of SECTOR 190,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_191		((uint32_t)	0x805F800)			/* Base @ of SECTOR 191,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_192		((uint32_t)	0x8060000)			/* Base @ of SECTOR 192,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_193		((uint32_t)	0x8060800)			/* Base @ of SECTOR 193,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_194		((uint32_t)	0x8061000)			/* Base @ of SECTOR 194,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_195		((uint32_t)	0x8061800)			/* Base @ of SECTOR 195,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_196		((uint32_t)	0x8062000)			/* Base @ of SECTOR 196,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_197		((uint32_t)	0x8062800)			/* Base @ of SECTOR 197,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_198		((uint32_t)	0x8063000)			/* Base @ of SECTOR 198,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_199		((uint32_t)	0x8063800)			/* Base @ of SECTOR 199,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_200		((uint32_t)	0x8064000)			/* Base @ of SECTOR 200,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_201		((uint32_t)	0x8064800)			/* Base @ of SECTOR 201,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_202		((uint32_t)	0x8065000)			/* Base @ of SECTOR 202,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_203		((uint32_t)	0x8065800)			/* Base @ of SECTOR 203,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_204		((uint32_t)	0x8066000)			/* Base @ of SECTOR 204,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_205		((uint32_t)	0x8066800)			/* Base @ of SECTOR 205,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_206		((uint32_t)	0x8067000)			/* Base @ of SECTOR 206,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_207		((uint32_t)	0x8067800)			/* Base @ of SECTOR 207,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_208		((uint32_t)	0x8068000)			/* Base @ of SECTOR 208,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_209		((uint32_t)	0x8068800)			/* Base @ of SECTOR 209,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_210		((uint32_t)	0x8069000)			/* Base @ of SECTOR 210,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_211		((uint32_t)	0x8069800)			/* Base @ of SECTOR 211,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_212		((uint32_t)	0x806A000)			/* Base @ of SECTOR 212,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_213		((uint32_t)	0x806A800)			/* Base @ of SECTOR 213,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_214		((uint32_t)	0x806B000)			/* Base @ of SECTOR 214,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_215		((uint32_t)	0x806B800)			/* Base @ of SECTOR 215,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_216		((uint32_t)	0x806C000)			/* Base @ of SECTOR 216,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_217		((uint32_t)	0x806C800)			/* Base @ of SECTOR 217,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_218		((uint32_t)	0x806D000)			/* Base @ of SECTOR 218,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_219		((uint32_t)	0x806D800)			/* Base @ of SECTOR 219,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_220		((uint32_t)	0x806E000)			/* Base @ of SECTOR 220,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_221		((uint32_t)	0x806E800)			/* Base @ of SECTOR 221,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_222		((uint32_t)	0x806F000)			/* Base @ of SECTOR 222,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_223		((uint32_t)	0x806F800)			/* Base @ of SECTOR 223,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_224		((uint32_t)	0x8070000)			/* Base @ of SECTOR 224,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_225		((uint32_t)	0x8070800)			/* Base @ of SECTOR 225,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_226		((uint32_t)	0x8071000)			/* Base @ of SECTOR 226,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_227		((uint32_t)	0x8071800)			/* Base @ of SECTOR 227,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_228		((uint32_t)	0x8072000)			/* Base @ of SECTOR 228,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_229		((uint32_t)	0x8072800)			/* Base @ of SECTOR 229,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_230		((uint32_t)	0x8073000)			/* Base @ of SECTOR 230,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_231		((uint32_t)	0x8073800)			/* Base @ of SECTOR 231,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_232		((uint32_t)	0x8074000)			/* Base @ of SECTOR 232,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_233		((uint32_t)	0x8074800)			/* Base @ of SECTOR 233,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_234		((uint32_t)	0x8075000)			/* Base @ of SECTOR 234,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_235		((uint32_t)	0x8075800)			/* Base @ of SECTOR 235,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_236		((uint32_t)	0x8076000)			/* Base @ of SECTOR 236,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_237		((uint32_t)	0x8076800)			/* Base @ of SECTOR 237,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_238		((uint32_t)	0x8077000)			/* Base @ of SECTOR 238,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_239		((uint32_t)	0x8077800)			/* Base @ of SECTOR 239,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_240		((uint32_t)	0x8078000)			/* Base @ of SECTOR 240,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_241		((uint32_t)	0x8078800)			/* Base @ of SECTOR 241,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_242		((uint32_t)	0x8079000)			/* Base @ of SECTOR 242,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_243		((uint32_t)	0x8079800)			/* Base @ of SECTOR 243,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_244		((uint32_t)	0x807A000)			/* Base @ of SECTOR 244,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_245		((uint32_t)	0x807A800)			/* Base @ of SECTOR 245,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_246		((uint32_t)	0x807B000)			/* Base @ of SECTOR 246,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_247		((uint32_t)	0x807B800)			/* Base @ of SECTOR 247,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_248		((uint32_t)	0x807C000)			/* Base @ of SECTOR 248,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_249		((uint32_t)	0x807C800)			/* Base @ of SECTOR 249,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_250		((uint32_t)	0x807D000)			/* Base @ of SECTOR 250,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_251		((uint32_t)	0x807D800)			/* Base @ of SECTOR 251,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_252		((uint32_t)	0x807E000)			/* Base @ of SECTOR 252,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_253		((uint32_t)	0x807E800)			/* Base @ of SECTOR 253,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_254		((uint32_t)	0x807F000)			/* Base @ of SECTOR 254,	2 Kbyte */
#define	ADDR_FLASH_SECTOR_255		((uint32_t)	0x807F800)			/* Base @ of SECTOR 255,	2 Kbyte */


#define	FLASH_SECTOR_0_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 0,	2 Kbyte */
#define	FLASH_SECTOR_1_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 1,	2 Kbyte */
#define	FLASH_SECTOR_2_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 2,	2 Kbyte */
#define	FLASH_SECTOR_3_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 3,	2 Kbyte */
#define	FLASH_SECTOR_4_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 4,	2 Kbyte */
#define	FLASH_SECTOR_5_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 5,	2 Kbyte */
#define	FLASH_SECTOR_6_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 6,	2 Kbyte */
#define	FLASH_SECTOR_7_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 7,	2 Kbyte */
#define	FLASH_SECTOR_8_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 8,	2 Kbyte */
#define	FLASH_SECTOR_9_SIZE			((uint32_t)	0x0800)			/* Base @ of SECTOR 9,	2 Kbyte */
#define	FLASH_SECTOR_10_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 10,	2 Kbyte */
#define	FLASH_SECTOR_11_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 11,	2 Kbyte */
#define	FLASH_SECTOR_12_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 12,	2 Kbyte */
#define	FLASH_SECTOR_13_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 13,	2 Kbyte */
#define	FLASH_SECTOR_14_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 14,	2 Kbyte */
#define	FLASH_SECTOR_15_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 15,	2 Kbyte */
#define	FLASH_SECTOR_16_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 16,	2 Kbyte */
#define	FLASH_SECTOR_17_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 17,	2 Kbyte */
#define	FLASH_SECTOR_18_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 18,	2 Kbyte */
#define	FLASH_SECTOR_19_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 19,	2 Kbyte */
#define	FLASH_SECTOR_20_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 20,	2 Kbyte */
#define	FLASH_SECTOR_21_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 21,	2 Kbyte */
#define	FLASH_SECTOR_22_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 22,	2 Kbyte */
#define	FLASH_SECTOR_23_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 23,	2 Kbyte */
#define	FLASH_SECTOR_24_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 24,	2 Kbyte */
#define	FLASH_SECTOR_25_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 25,	2 Kbyte */
#define	FLASH_SECTOR_26_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 26,	2 Kbyte */
#define	FLASH_SECTOR_27_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 27,	2 Kbyte */
#define	FLASH_SECTOR_28_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 28,	2 Kbyte */
#define	FLASH_SECTOR_29_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 29,	2 Kbyte */
#define	FLASH_SECTOR_30_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 30,	2 Kbyte */
#define	FLASH_SECTOR_31_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 31,	2 Kbyte */
#define	FLASH_SECTOR_32_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 32,	2 Kbyte */
#define	FLASH_SECTOR_33_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 33,	2 Kbyte */
#define	FLASH_SECTOR_34_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 34,	2 Kbyte */
#define	FLASH_SECTOR_35_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 35,	2 Kbyte */
#define	FLASH_SECTOR_36_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 36,	2 Kbyte */
#define	FLASH_SECTOR_37_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 37,	2 Kbyte */
#define	FLASH_SECTOR_38_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 38,	2 Kbyte */
#define	FLASH_SECTOR_39_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 39,	2 Kbyte */
#define	FLASH_SECTOR_40_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 40,	2 Kbyte */
#define	FLASH_SECTOR_41_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 41,	2 Kbyte */
#define	FLASH_SECTOR_42_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 42,	2 Kbyte */
#define	FLASH_SECTOR_43_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 43,	2 Kbyte */
#define	FLASH_SECTOR_44_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 44,	2 Kbyte */
#define	FLASH_SECTOR_45_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 45,	2 Kbyte */
#define	FLASH_SECTOR_46_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 46,	2 Kbyte */
#define	FLASH_SECTOR_47_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 47,	2 Kbyte */
#define	FLASH_SECTOR_48_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 48,	2 Kbyte */
#define	FLASH_SECTOR_49_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 49,	2 Kbyte */
#define	FLASH_SECTOR_50_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 50,	2 Kbyte */
#define	FLASH_SECTOR_51_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 51,	2 Kbyte */
#define	FLASH_SECTOR_52_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 52,	2 Kbyte */
#define	FLASH_SECTOR_53_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 53,	2 Kbyte */
#define	FLASH_SECTOR_54_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 54,	2 Kbyte */
#define	FLASH_SECTOR_55_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 55,	2 Kbyte */
#define	FLASH_SECTOR_56_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 56,	2 Kbyte */
#define	FLASH_SECTOR_57_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 57,	2 Kbyte */
#define	FLASH_SECTOR_58_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 58,	2 Kbyte */
#define	FLASH_SECTOR_59_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 59,	2 Kbyte */
#define	FLASH_SECTOR_60_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 60,	2 Kbyte */
#define	FLASH_SECTOR_61_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 61,	2 Kbyte */
#define	FLASH_SECTOR_62_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 62,	2 Kbyte */
#define	FLASH_SECTOR_63_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 63,	2 Kbyte */
#define	FLASH_SECTOR_64_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 64,	2 Kbyte */
#define	FLASH_SECTOR_65_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 65,	2 Kbyte */
#define	FLASH_SECTOR_66_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 66,	2 Kbyte */
#define	FLASH_SECTOR_67_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 67,	2 Kbyte */
#define	FLASH_SECTOR_68_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 68,	2 Kbyte */
#define	FLASH_SECTOR_69_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 69,	2 Kbyte */
#define	FLASH_SECTOR_70_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 70,	2 Kbyte */
#define	FLASH_SECTOR_71_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 71,	2 Kbyte */
#define	FLASH_SECTOR_72_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 72,	2 Kbyte */
#define	FLASH_SECTOR_73_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 73,	2 Kbyte */
#define	FLASH_SECTOR_74_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 74,	2 Kbyte */
#define	FLASH_SECTOR_75_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 75,	2 Kbyte */
#define	FLASH_SECTOR_76_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 76,	2 Kbyte */
#define	FLASH_SECTOR_77_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 77,	2 Kbyte */
#define	FLASH_SECTOR_78_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 78,	2 Kbyte */
#define	FLASH_SECTOR_79_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 79,	2 Kbyte */
#define	FLASH_SECTOR_80_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 80,	2 Kbyte */
#define	FLASH_SECTOR_81_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 81,	2 Kbyte */
#define	FLASH_SECTOR_82_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 82,	2 Kbyte */
#define	FLASH_SECTOR_83_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 83,	2 Kbyte */
#define	FLASH_SECTOR_84_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 84,	2 Kbyte */
#define	FLASH_SECTOR_85_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 85,	2 Kbyte */
#define	FLASH_SECTOR_86_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 86,	2 Kbyte */
#define	FLASH_SECTOR_87_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 87,	2 Kbyte */
#define	FLASH_SECTOR_88_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 88,	2 Kbyte */
#define	FLASH_SECTOR_89_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 89,	2 Kbyte */
#define	FLASH_SECTOR_90_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 90,	2 Kbyte */
#define	FLASH_SECTOR_91_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 91,	2 Kbyte */
#define	FLASH_SECTOR_92_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 92,	2 Kbyte */
#define	FLASH_SECTOR_93_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 93,	2 Kbyte */
#define	FLASH_SECTOR_94_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 94,	2 Kbyte */
#define	FLASH_SECTOR_95_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 95,	2 Kbyte */
#define	FLASH_SECTOR_96_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 96,	2 Kbyte */
#define	FLASH_SECTOR_97_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 97,	2 Kbyte */
#define	FLASH_SECTOR_98_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 98,	2 Kbyte */
#define	FLASH_SECTOR_99_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 99,	2 Kbyte */
#define	FLASH_SECTOR_100_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 100,	2 Kbyte */
#define	FLASH_SECTOR_101_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 101,	2 Kbyte */
#define	FLASH_SECTOR_102_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 102,	2 Kbyte */
#define	FLASH_SECTOR_103_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 103,	2 Kbyte */
#define	FLASH_SECTOR_104_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 104,	2 Kbyte */
#define	FLASH_SECTOR_105_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 105,	2 Kbyte */
#define	FLASH_SECTOR_106_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 106,	2 Kbyte */
#define	FLASH_SECTOR_107_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 107,	2 Kbyte */
#define	FLASH_SECTOR_108_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 108,	2 Kbyte */
#define	FLASH_SECTOR_109_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 109,	2 Kbyte */
#define	FLASH_SECTOR_110_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 110,	2 Kbyte */
#define	FLASH_SECTOR_111_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 111,	2 Kbyte */
#define	FLASH_SECTOR_112_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 112,	2 Kbyte */
#define	FLASH_SECTOR_113_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 113,	2 Kbyte */
#define	FLASH_SECTOR_114_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 114,	2 Kbyte */
#define	FLASH_SECTOR_115_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 115,	2 Kbyte */
#define	FLASH_SECTOR_116_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 116,	2 Kbyte */
#define	FLASH_SECTOR_117_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 117,	2 Kbyte */
#define	FLASH_SECTOR_118_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 118,	2 Kbyte */
#define	FLASH_SECTOR_119_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 119,	2 Kbyte */
#define	FLASH_SECTOR_120_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 120,	2 Kbyte */
#define	FLASH_SECTOR_121_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 121,	2 Kbyte */
#define	FLASH_SECTOR_122_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 122,	2 Kbyte */
#define	FLASH_SECTOR_123_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 123,	2 Kbyte */
#define	FLASH_SECTOR_124_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 124,	2 Kbyte */
#define	FLASH_SECTOR_125_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 125,	2 Kbyte */
#define	FLASH_SECTOR_126_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 126,	2 Kbyte */
#define	FLASH_SECTOR_127_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 127,	2 Kbyte */
#define	FLASH_SECTOR_128_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 128,	2 Kbyte */
#define	FLASH_SECTOR_129_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 129,	2 Kbyte */
#define	FLASH_SECTOR_130_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 130,	2 Kbyte */
#define	FLASH_SECTOR_131_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 131,	2 Kbyte */
#define	FLASH_SECTOR_132_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 132,	2 Kbyte */
#define	FLASH_SECTOR_133_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 133,	2 Kbyte */
#define	FLASH_SECTOR_134_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 134,	2 Kbyte */
#define	FLASH_SECTOR_135_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 135,	2 Kbyte */
#define	FLASH_SECTOR_136_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 136,	2 Kbyte */
#define	FLASH_SECTOR_137_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 137,	2 Kbyte */
#define	FLASH_SECTOR_138_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 138,	2 Kbyte */
#define	FLASH_SECTOR_139_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 139,	2 Kbyte */
#define	FLASH_SECTOR_140_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 140,	2 Kbyte */
#define	FLASH_SECTOR_141_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 141,	2 Kbyte */
#define	FLASH_SECTOR_142_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 142,	2 Kbyte */
#define	FLASH_SECTOR_143_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 143,	2 Kbyte */
#define	FLASH_SECTOR_144_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 144,	2 Kbyte */
#define	FLASH_SECTOR_145_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 145,	2 Kbyte */
#define	FLASH_SECTOR_146_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 146,	2 Kbyte */
#define	FLASH_SECTOR_147_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 147,	2 Kbyte */
#define	FLASH_SECTOR_148_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 148,	2 Kbyte */
#define	FLASH_SECTOR_149_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 149,	2 Kbyte */
#define	FLASH_SECTOR_150_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 150,	2 Kbyte */
#define	FLASH_SECTOR_151_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 151,	2 Kbyte */
#define	FLASH_SECTOR_152_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 152,	2 Kbyte */
#define	FLASH_SECTOR_153_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 153,	2 Kbyte */
#define	FLASH_SECTOR_154_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 154,	2 Kbyte */
#define	FLASH_SECTOR_155_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 155,	2 Kbyte */
#define	FLASH_SECTOR_156_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 156,	2 Kbyte */
#define	FLASH_SECTOR_157_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 157,	2 Kbyte */
#define	FLASH_SECTOR_158_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 158,	2 Kbyte */
#define	FLASH_SECTOR_159_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 159,	2 Kbyte */
#define	FLASH_SECTOR_160_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 160,	2 Kbyte */
#define	FLASH_SECTOR_161_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 161,	2 Kbyte */
#define	FLASH_SECTOR_162_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 162,	2 Kbyte */
#define	FLASH_SECTOR_163_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 163,	2 Kbyte */
#define	FLASH_SECTOR_164_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 164,	2 Kbyte */
#define	FLASH_SECTOR_165_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 165,	2 Kbyte */
#define	FLASH_SECTOR_166_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 166,	2 Kbyte */
#define	FLASH_SECTOR_167_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 167,	2 Kbyte */
#define	FLASH_SECTOR_168_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 168,	2 Kbyte */
#define	FLASH_SECTOR_169_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 169,	2 Kbyte */
#define	FLASH_SECTOR_170_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 170,	2 Kbyte */
#define	FLASH_SECTOR_171_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 171,	2 Kbyte */
#define	FLASH_SECTOR_172_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 172,	2 Kbyte */
#define	FLASH_SECTOR_173_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 173,	2 Kbyte */
#define	FLASH_SECTOR_174_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 174,	2 Kbyte */
#define	FLASH_SECTOR_175_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 175,	2 Kbyte */
#define	FLASH_SECTOR_176_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 176,	2 Kbyte */
#define	FLASH_SECTOR_177_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 177,	2 Kbyte */
#define	FLASH_SECTOR_178_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 178,	2 Kbyte */
#define	FLASH_SECTOR_179_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 179,	2 Kbyte */
#define	FLASH_SECTOR_180_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 180,	2 Kbyte */
#define	FLASH_SECTOR_181_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 181,	2 Kbyte */
#define	FLASH_SECTOR_182_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 182,	2 Kbyte */
#define	FLASH_SECTOR_183_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 183,	2 Kbyte */
#define	FLASH_SECTOR_184_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 184,	2 Kbyte */
#define	FLASH_SECTOR_185_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 185,	2 Kbyte */
#define	FLASH_SECTOR_186_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 186,	2 Kbyte */
#define	FLASH_SECTOR_187_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 187,	2 Kbyte */
#define	FLASH_SECTOR_188_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 188,	2 Kbyte */
#define	FLASH_SECTOR_189_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 189,	2 Kbyte */
#define	FLASH_SECTOR_190_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 190,	2 Kbyte */
#define	FLASH_SECTOR_191_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 191,	2 Kbyte */
#define	FLASH_SECTOR_192_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 192,	2 Kbyte */
#define	FLASH_SECTOR_193_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 193,	2 Kbyte */
#define	FLASH_SECTOR_194_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 194,	2 Kbyte */
#define	FLASH_SECTOR_195_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 195,	2 Kbyte */
#define	FLASH_SECTOR_196_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 196,	2 Kbyte */
#define	FLASH_SECTOR_197_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 197,	2 Kbyte */
#define	FLASH_SECTOR_198_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 198,	2 Kbyte */
#define	FLASH_SECTOR_199_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 199,	2 Kbyte */
#define	FLASH_SECTOR_200_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 200,	2 Kbyte */
#define	FLASH_SECTOR_201_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 201,	2 Kbyte */
#define	FLASH_SECTOR_202_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 202,	2 Kbyte */
#define	FLASH_SECTOR_203_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 203,	2 Kbyte */
#define	FLASH_SECTOR_204_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 204,	2 Kbyte */
#define	FLASH_SECTOR_205_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 205,	2 Kbyte */
#define	FLASH_SECTOR_206_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 206,	2 Kbyte */
#define	FLASH_SECTOR_207_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 207,	2 Kbyte */
#define	FLASH_SECTOR_208_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 208,	2 Kbyte */
#define	FLASH_SECTOR_209_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 209,	2 Kbyte */
#define	FLASH_SECTOR_210_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 210,	2 Kbyte */
#define	FLASH_SECTOR_211_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 211,	2 Kbyte */
#define	FLASH_SECTOR_212_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 212,	2 Kbyte */
#define	FLASH_SECTOR_213_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 213,	2 Kbyte */
#define	FLASH_SECTOR_214_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 214,	2 Kbyte */
#define	FLASH_SECTOR_215_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 215,	2 Kbyte */
#define	FLASH_SECTOR_216_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 216,	2 Kbyte */
#define	FLASH_SECTOR_217_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 217,	2 Kbyte */
#define	FLASH_SECTOR_218_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 218,	2 Kbyte */
#define	FLASH_SECTOR_219_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 219,	2 Kbyte */
#define	FLASH_SECTOR_220_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 220,	2 Kbyte */
#define	FLASH_SECTOR_221_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 221,	2 Kbyte */
#define	FLASH_SECTOR_222_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 222,	2 Kbyte */
#define	FLASH_SECTOR_223_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 223,	2 Kbyte */
#define	FLASH_SECTOR_224_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 224,	2 Kbyte */
#define	FLASH_SECTOR_225_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 225,	2 Kbyte */
#define	FLASH_SECTOR_226_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 226,	2 Kbyte */
#define	FLASH_SECTOR_227_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 227,	2 Kbyte */
#define	FLASH_SECTOR_228_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 228,	2 Kbyte */
#define	FLASH_SECTOR_229_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 229,	2 Kbyte */
#define	FLASH_SECTOR_230_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 230,	2 Kbyte */
#define	FLASH_SECTOR_231_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 231,	2 Kbyte */
#define	FLASH_SECTOR_232_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 232,	2 Kbyte */
#define	FLASH_SECTOR_233_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 233,	2 Kbyte */
#define	FLASH_SECTOR_234_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 234,	2 Kbyte */
#define	FLASH_SECTOR_235_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 235,	2 Kbyte */
#define	FLASH_SECTOR_236_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 236,	2 Kbyte */
#define	FLASH_SECTOR_237_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 237,	2 Kbyte */
#define	FLASH_SECTOR_238_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 238,	2 Kbyte */
#define	FLASH_SECTOR_239_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 239,	2 Kbyte */
#define	FLASH_SECTOR_240_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 240,	2 Kbyte */
#define	FLASH_SECTOR_241_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 241,	2 Kbyte */
#define	FLASH_SECTOR_242_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 242,	2 Kbyte */
#define	FLASH_SECTOR_243_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 243,	2 Kbyte */
#define	FLASH_SECTOR_244_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 244,	2 Kbyte */
#define	FLASH_SECTOR_245_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 245,	2 Kbyte */
#define	FLASH_SECTOR_246_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 246,	2 Kbyte */
#define	FLASH_SECTOR_247_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 247,	2 Kbyte */
#define	FLASH_SECTOR_248_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 248,	2 Kbyte */
#define	FLASH_SECTOR_249_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 249,	2 Kbyte */
#define	FLASH_SECTOR_250_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 250,	2 Kbyte */
#define	FLASH_SECTOR_251_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 251,	2 Kbyte */
#define	FLASH_SECTOR_252_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 252,	2 Kbyte */
#define	FLASH_SECTOR_253_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 253,	2 Kbyte */
#define	FLASH_SECTOR_254_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 254,	2 Kbyte */
#define	FLASH_SECTOR_255_SIZE		((uint32_t)	0x0800)			/* Base @ of SECTOR 255,	2 Kbyte */


#define FLASH_SECTION_LOCK				0x00
#define FLASH_SECTION_UNLOCK			0x01
#define FLASH_SECTION_ERASE				0x02


#define FLASH_SECTION_STATE_OK				    0x00
#define FLASH_SECTION_STATE_EMPTY			    0x01
#define FLASH_SECTION_STATE_NG				    0x02
#define FLASH_SECTION_STATE_FW_INPOSSIBLE	0xFF


///////////////////////////////////////////////////////////////////////////////////
// Update Flash Section Set
///////////////////////////////////////////////////////////////////////////////////
#define _UPDATE_FLASH_USER_PAGE_MAX_NUM			8

#define	_UPDATE_FLASH_USER_PAGE_NUM_0	  	  248
#define	_UPDATE_FLASH_USER_PAGE_NUM_1	  	  249
#define	_UPDATE_FLASH_USER_PAGE_NUM_2	  	  250
#define	_UPDATE_FLASH_USER_PAGE_NUM_3	  	  251
#define	_UPDATE_FLASH_USER_PAGE_NUM_4	  	  252
#define	_UPDATE_FLASH_USER_PAGE_NUM_5	  	  253
#define	_UPDATE_FLASH_USER_PAGE_NUM_6	  	  254
#define	_UPDATE_FLASH_USER_PAGE_NUM_7	  	  255

#define	_UPDATE_FLASH_USER_PAGE_ADDR_0	    ADDR_FLASH_SECTOR_248
#define	_UPDATE_FLASH_USER_PAGE_ADDR_1	    ADDR_FLASH_SECTOR_249
#define	_UPDATE_FLASH_USER_PAGE_ADDR_2	    ADDR_FLASH_SECTOR_250
#define	_UPDATE_FLASH_USER_PAGE_ADDR_3	    ADDR_FLASH_SECTOR_251
#define	_UPDATE_FLASH_USER_PAGE_ADDR_4	    ADDR_FLASH_SECTOR_252
#define	_UPDATE_FLASH_USER_PAGE_ADDR_5	    ADDR_FLASH_SECTOR_253
#define	_UPDATE_FLASH_USER_PAGE_ADDR_6	    ADDR_FLASH_SECTOR_254
#define	_UPDATE_FLASH_USER_PAGE_ADDR_7	    ADDR_FLASH_SECTOR_255

#define	_UPDATE_FLASH_USER_PAGE_SIZE_0	    FLASH_SECTOR_248_SIZE
#define	_UPDATE_FLASH_USER_PAGE_SIZE_1	    FLASH_SECTOR_249_SIZE
#define	_UPDATE_FLASH_USER_PAGE_SIZE_2	    FLASH_SECTOR_250_SIZE
#define	_UPDATE_FLASH_USER_PAGE_SIZE_3	    FLASH_SECTOR_251_SIZE
#define	_UPDATE_FLASH_USER_PAGE_SIZE_4	    FLASH_SECTOR_252_SIZE
#define	_UPDATE_FLASH_USER_PAGE_SIZE_5	    FLASH_SECTOR_253_SIZE
#define	_UPDATE_FLASH_USER_PAGE_SIZE_6	    FLASH_SECTOR_254_SIZE
#define	_UPDATE_FLASH_USER_PAGE_SIZE_7	    FLASH_SECTOR_255_SIZE


#define UPDATE_FLASH_STR_ADDRESS				_UPDATE_FLASH_USER_PAGE_ADDR_0
#define UPDATE_FLASH_END_ADDRESS				(_UPDATE_FLASH_USER_PAGE_ADDR_7 + _UPDATE_FLASH_USER_PAGE_SIZE_7 - 1)
#define UPDATE_FLASH_ADDR_SIZE					((uint32_t)(UPDATE_FLASH_END_ADDRESS - UPDATE_FLASH_STR_ADDRESS + 1))

#define POINTER_FLASH_FW_DATA()					POINTER_ADDRESS(UPDATE_FLASH_STR_ADDRESS)
///////////////////////////////////////////////////////////////////////////////////

#pragma pack(1)
typedef struct tag_st_flash_valid_section
{
	uint16_t	F_Section;
	uint32_t	F_Address;
	uint32_t	F_Size;
}st_flash_valid_section, *pst_flash_valid_section;
extern const st_flash_valid_section g_flash_valid_info[];
#pragma pack(8)

void FLASH_If_Init(void);
void FLASH_If_DeInit(void);
HAL_StatusTypeDef FLASH_Section_Erase(uint32_t StartSector, uint32_t EndSector);
HAL_StatusTypeDef FLASH_Erase_Section(uint32_t StartSection, uint32_t SectionCount);
HAL_StatusTypeDef FLASH_Erase_Addr(uint32_t StartAddress, uint32_t EndAddress);
HAL_StatusTypeDef FLASH_Erase_UserPage(uint8_t Start_UserPageNum);
	
HAL_StatusTypeDef FLASH_Addr_Write(uint32_t FlashAddress, uint8_t* _Data, uint32_t _DataLength);
HAL_StatusTypeDef FLASH_UserPage_Write(uint32_t UserPageNum, uint32_t PageAddress, uint8_t* _Data, uint32_t _DataLength);


#ifndef FLASH_TIMEOUT_VALUE
  #define FLASH_TIMEOUT_VALUE       ((uint32_t)50000)/* 50 s */
#endif

typedef enum
{ 
  FLASH_EX_BUSY = 1,
  FLASH_ERROR_EX_PGS,
  FLASH_ERROR_EX_PGP,
  FLASH_ERROR_EX_PGA,
  FLASH_ERROR_EX_WRP,
  FLASH_ERROR_EX_PROGRAM,
  FLASH_ERROR_EX_OPERATION,
  FLASH_EX_COMPLETE
} FLASH_Status;







#endif // ___DEVICE_FLASH_H_

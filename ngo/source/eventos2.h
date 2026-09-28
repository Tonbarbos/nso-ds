#pragma once
#include <stdint.h>
#define N_EV2 50
#define EV2_N_TXT 240
#define EV2_N_CODE 1124
#define EV2_N_ITEM 77
#define EV2_NERARENAI 48   /* Event_Nerarenai_Night */
#define EV2_MISSINGWIG 49   /* a peruca, antes da live Darkness */
#define EV2_TXT_MEGA_POEMA 238   /* Ending_Megaten_System001 */
#define EV2_TXT_MEGA_JINE 239   /* Ending_Megaten_JINE001 */
#define EV2_VELHO_WISHLIST 11   /* Event_Wishlist_day1: o dia 5 */

#define E2_END 0
#define E2_SEP 1
#define E2_MSG 2
#define E2_WAIT 3
#define E2_CALL 4
#define E2_ST 5
#define E2_OPT 6
#define E2_JMP 7
#define E2_KB 8
#define E2_MSGF 9
#define E2_NADE 10
#define E2_ACT 11
#define E2_IFLOVE 12

#define EVL_heijouEvents 0
#define EVL_YamiLow5 1
#define EVL_YamiLow10 2
#define EVL_YamiLow15 3
#define EVL_YamiLow20 4
#define EVL_SFHigh1 5
#define EVL_SFHigh2 6
#define EVL_SFHigh3 7
#define EVL_SFHigh4 8
#define EVL_YFHigh3 9
#define EVL_YFHigh4 10
#define EVL_YFHigh5 11
#define EVL_YLHigh1 12
#define EVL_YLHigh2 13
#define EVL_YLHigh3 14
#define EVL_YLHigh4 15
#define EVL_FollowerHigh 16
#define EVL_FollowerLow 17
#define EVL_FollowerLowAfterHaishin 18
#define EVL_StressHigh 19
#define EVL_StressHigh_egosa 20
#define EVL_HaishinSiyou 21
#define EVL_StressLow 22
#define EVL_LoveHigh 23
#define EVL_LoveLow 24
#define EVL_YamiHigh 25
#define EVL_YamiLow 26
#define EVL_N 27

extern const char *const ev2_txt[EV2_N_TXT];
extern const uint16_t ev2_code[EV2_N_CODE];
extern const uint16_t ev2_ini[N_EV2];
extern const char *const ev2_nome[N_EV2];
extern const int8_t ev2_item[EV2_N_ITEM];
extern const uint8_t ev2_lista[EVL_N + 1];

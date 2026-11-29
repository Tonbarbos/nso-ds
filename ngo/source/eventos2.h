#pragma once
#include <stdint.h>
#define N_EV2 79
#define EV2_N_TXT 397
#define EV2_N_CODE 1908
#define EV2_N_ITEM 77
#define EV2_NERARENAI 48   /* Event_Nerarenai_Night */
#define EV2_MISSINGWIG 49   /* a peruca, antes da live Darkness */
#define EV2_TXT_MEGA_POEMA 387   /* Ending_Megaten_System001 */
#define EV2_TXT_PSY 388   /* Event_Psyche_Nikki_1..4, seguidos */
#define EV2_TXT_DIARIO 392   /* Event_Diary001..004, seguidos */
#define EV2_DAY20 50   /* Event_Day20 */
#define EV2_WISH2 51   /* Event_Wishlist_day2_1..4, seguidos */
#define EV2_TRAUMA16 20   /* YamiHi_SukiHi_3: o dia 16 de quem ouviu o trauma */
#define EV2_TXT_MEGA_JINE 396   /* Ending_Megaten_JINE001 */
#define EV2_EVENT_DIALOG 76   /* Event_Dialog: o dia 15 sem o trauma */
/* As conversas fixas da noite (FetchScenarioEvent). */
#define EV2_SC_START_FOLLOWER_HIGH 55
#define EV2_SC_START_FOLLOWER_LOW 56
#define EV2_SC_HAPPA_YAMIHATE 57
#define EV2_SC_HAPPA_YAMIHATEIKEIKE 58
#define EV2_SC_HAPPA_YAMITORA 59
#define EV2_SC_HAPPA_YAMITORAIKEIKE 60
#define EV2_SC_HAPPA_KENHATE 61
#define EV2_SC_HAPPA_KENHATEIKEIKE 62
#define EV2_SC_HAPPA_KENTORA 63
#define EV2_SC_HAPPA_KENTORAIKEIKE 64
#define EV2_SC_TOPSTREAMER_TRAHAPPA 65
#define EV2_SC_TOPSTREAMER_TRAKENJO 66
#define EV2_SC_TOPSTREAMER_YADAKENJOIKEIKE 67
#define EV2_SC_TOPSTREAMER_TRAHAPPAIKEIKE 68
#define EV2_SC_TOPSTREAMER_TRAHAPPAIKEIKEATONOBI 69
#define EV2_SC_TOPSTREAMER_TRAKENJOIKEIKE 70
#define EV2_SC_TOPSTREAMER_TRAKENJOIKEIKEATONOBI 71
#define EV2_SC_TOPSTREAMER_YADAHAPPAKEIKE 72
#define EV2_SC_TOPSTREAMER_YADAHAPPAKEIKEATONOBI 73
#define EV2_SC_TOPSTREAMER_YADAHAPPA 74
#define EV2_SC_TOPSTREAMER_YADAKENJO 75
#define EV2_SC_YACHIN_ASERI 77
#define EV2_SC_ACHIEVED_AIM 78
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
#define E2_TW 13
#define E2_BGM 14
#define E2_PT 15
#define E2_TWPT 16
#define E2_POSE 17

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

#pragma once

#define BASE_DIR "/mud/moosehead"
#define DATA_DIR BASE_DIR "/data"
#define PLAYER_DIR DATA_DIR "/player/"    /* Player files */
#define GOD_DIR DATA_DIR "/gods/"         /* list of gods */
#define COLL_DIR DATA_DIR "/collated/"    /* collated areas output */
#define CLAN_DIR DATA_DIR "/clan/"        /* clan stuff */
#define CLAN_BAK_DIR DATA_DIR "/clanbak/" /* clan stuff */
#define NEW_DIR DATA_DIR "/newareas/"     /* new areas */
#define NULL_FILE "/dev/null"             /* To reserve one stream        */

#ifdef OLC_VERSION
#define TEMP_FILE DATA_DIR "/player/mhstmp"
#define TEMP_FILE2 DATA_DIR "/player/mhstmp2"
#else
#define TEMP_FILE DATA_DIR "/player/romtmp"
#define TEMP_FILE2 DATA_DIR "/player/mhstmp2"
#endif

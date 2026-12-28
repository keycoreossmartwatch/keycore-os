#pragma once
/* Elige la placa con -DKOS_BOARD_xxx o cambia el valor por defecto. */
#if defined(KOS_BOARD_T_WATCH_S3)
  #include "t_watch_s3.h"
#else
  #include "generic_2_8.h"
#endif

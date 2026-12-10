#ifndef types_h
#define types_h

#include <stdint.h>

//bagian define
//Hezkiel


//Jonathan


//Faiz


//bagian struct
//Hezkiel


//Jonathan
typedef struct {
    int32_t latitude_filtered; //lintang hasil filter ^6
    int32_t longitude_filtered; //bujur hasil filter ^6
    int32_t x_cm; //offset terhadap referensi
    int32_t y_cm;
    uint8_t valid; //posisi sesuai
    uint8_t rejected;
}filter_t;

typedef struct {
    uint32_t time_ms;
    int32_t raw_latitude, raw_longitude;
    int32_t log_filtered_latitude, log_filtered_longitude;
    uint8_t  fix_status;                
    uint8_t  rejected;                  
    uint8_t  area_id;                   
    uint8_t  geo_status;                
    uint8_t  warning;                   
    uint8_t  emergency;   
}logging_t;
//Faiz


#endif
#ifndef DECODE_H
#define DECODE_H
#include "common.h"

typedef struct DecodeInfo
{
    char *src_image_fname;
    FILE *src_image_fptr;

    char *secret_fname;
    FILE *secret_fptr;

    char secret_extn[7];
    int secret_extn_size;
    unsigned long int secret_file_size;

} DecodeInfo;


/* Check operation type */
Opr_type check_operation(char *argv);

/* Read and validate Decode args from argv */
Status validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(char *argv[], DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_image_files(DecodeInfo *decInfo);

/* Store Magic String */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/* Decode secret file extenstion */
Status decode_secret_file_extn(DecodeInfo *decInfo);

/* Decode secret file data*/
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode 1 byte from LSB of image data array */
char decode_1byte_from_lsb(const char *buffer_8);

/* Decode 4byte(int) from LSB of image data array */
unsigned int decode_4byte_from_lsb(const char *buffer_32);


#endif

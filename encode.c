#ifndef DECODE_H
#define DECODE_H
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include "common.h"
#include "types.h"     //contains user defined types

/*
 * Structure to store information required for
 * decoding stego image to secret data 
 */

 typedef struct _DecodeInfo
 {
    /* Secret File Info */
    char secret_fname[100];       
    FILE *fptr_secret;  

    char extn_secret_file[5]; 
    char secret_data[100];    
    long size_secret_file;   

    /* Stego Image Info */
    char *stego_image_fname; 
    FILE *fptr_stego_image;  

    int extn_size;

 }DecodeInfo;

 /* Decoding function prototype */

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_decode_files(DecodeInfo *decInfo);

/* Decode Magic String */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/*Decode extension size*/
Status decode_secret_file_extn_size(DecodeInfo *decInfo);

/* Decode secret file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo);

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo);

/* Decode secret file data*/
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode LSB of image data array to byte*/
Status decode_lsb_to_byte(char *image_buffer ,char *data);

// Decode a lsb to size
Status decode_lsb_to_size(char *imageBuffer ,int *size);

#endif

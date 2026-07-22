#include<stdio.h>
#include "decode.h"
#include "types.h"

/* Get file pointer for i/p and o/p files
Input:stego.bmp secret.txt 
Output:aout.bmp,secret data*/

Status read_and_validate_decode_args(char *argv[],DecodeInfo *decInfo)
{
    char *ext;

    if(argv[2] == NULL)         //checking the arguments 
        return e_failure;
    ext = strrchr(argv[2],'.');
    if(ext == NULL || strcmp(ext,".bmp") != 0)      //check the extension is present or not
        return e_failure;
    decInfo->stego_image_fname = argv[2];           //store that argument ar argv[2]

    if(argv[3] != NULL)                 //checking optional aggument
    {
        strcpy(decInfo->secret_fname,argv[3]);      //compare entered string
    }
    else
    {
        strcpy(decInfo->secret_fname,"out");        //create output file
    }
    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    // Stego Image file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");    //open the stego image fname 
    if(decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
     // Secret file
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb");
    // Do Error handling
    if (decInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->secret_fname);
        return e_failure;
    }
    return e_success;
}

Status decode_magic_string(const char *magic_string,DecodeInfo *decInfo)
{
    char buffer[8];
    char decoded_char;
    for(int i=0;magic_string[i]!=0;i++)         //check magic string status
    {
        fread(buffer,1,8,decInfo->fptr_stego_image);
        decode_lsb_to_byte(buffer,&decoded_char);
        if(decoded_char != magic_string[i])
            return e_failure;
    }
    return e_success;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    unsigned char buffer[32];
    int ext_size;
    fread(buffer,1,32,decInfo->fptr_stego_image);       //read from stego image
    decode_lsb_to_size(buffer,&ext_size);
    decInfo->extn_size = ext_size;                      //store the ext_size into extn_size 
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    unsigned char buffer[8];
    char ch;
    for(int i=0;i<decInfo->extn_size;i++)           //check with decode secret file extn 
    {
        fread(buffer,1,8,decInfo->fptr_stego_image);    //read from stogo image
        decode_lsb_to_byte(buffer,&ch);
        decInfo->extn_secret_file[i] = ch;          //store it into extn secret file
    }
    decInfo->extn_secret_file[decInfo->extn_size] = '\0';
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    unsigned char buffer[32];
    int file_size;
    fread(buffer,1,32,decInfo->fptr_stego_image);       //read buffer from stego image
    decode_lsb_to_size(buffer,&file_size);
    decInfo->size_secret_file = file_size;              //store it into size secret file
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char data_buffer[8];
    char secret_byte;
    for(int i=0;i<decInfo->size_secret_file;i++)        //check decode secret file data
    {
        fread(data_buffer,1,8,decInfo->fptr_stego_image);   //read data buffer from secret byte
        decode_lsb_to_byte(data_buffer,&secret_byte);
        fwrite(&secret_byte,1,1,decInfo->fptr_secret);      //write it into secret file
    }
    return e_success;
}

Status decode_lsb_to_byte(char *image_buffer,char *data)
{
    *data = 0;                              //logic for decode lsb to byte
    for(int i=0;i<8;i++)
    {
        int lsb = image_buffer[i] & 1;
        *data = (*data << 1) | lsb;
    }
    return e_success;
}

Status decode_lsb_to_size(char *imageBuffer,int *size)
{
    *size = 0;                                  //logic for decode lsb to size
    for(int i=0;i<32;i++)
    {
        int lsb = imageBuffer[i] & 1;
        *size = (*size << 1) | lsb;
    }
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if(open_decode_files(decInfo) == e_failure)     //check condition for success or faliure
    {
        printf("Files are not opened\n");
        return e_failure;
    }
    else
        printf("Files opened\n");

    //skip bmp header
    fseek(decInfo->fptr_stego_image,54,SEEK_SET);

    if(decode_magic_string(MAGIC_STRING,decInfo)==e_failure)    //check condition for success or faliure
    {
        printf("Magic string is not decoded\n");
        return e_failure;
    }
    else
       printf("Magic string decoded sucessfully\n");
    if(decode_secret_file_extn_size(decInfo)==e_failure)        //check condition for success or faliure
    {
        printf("secret file extn size is not decoded\n");
        return e_failure;
    }
    else
        printf("secret file extn size decoded sucessfully\n");

     if(decode_secret_file_extn(decInfo)==e_failure)            //check condition for success or faliure
    {
        printf("secret file extn is not decoded\n");
        return e_failure;
    }
    else
        printf("secret file extn decoded sucessfully\n");

    strcat(decInfo->secret_fname,decInfo->extn_secret_file);    //compare string concatanate with exten
    if(decode_secret_file_size(decInfo)==e_failure)             //check condition for success or faliure
    {
        printf("Secret file size is not decoded\n");
        return e_failure;
    }
    else
        printf("Secret file size decoded sucessfully\n");

    if(decode_secret_file_data(decInfo)==e_failure)             //check condition for success or faliure
    {
        printf("Secret file data is not decoded\n");
        return e_failure;
    }
    else
        printf("Secret file data decoded suceefully\n");
    
    return e_success;
}
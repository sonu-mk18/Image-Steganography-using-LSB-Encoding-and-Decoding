#include <stdio.h>
#include "encode.h"
#include "types.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    uint size;
    fseek(fptr,0,SEEK_END);
    size = ftell(fptr);
    rewind(fptr);
    return size;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    //step1 -> check source file name having .bmp present or not
            // no -> return e_failure
            // yes -> store source file name into encInfo->src_image_fname
    char *ext;
    if(argv[2] == NULL)
        return e_failure;
    ext = strrchr(argv[2],'.');
    if(ext == NULL || strcmp(ext,".bmp") != 0)
        return e_failure;
    encInfo->src_image_fname = argv[2];
    //step2 -> check secret file having extn or not
            // no -> return e_failure
            // yes -> store secret file name into encInfo->src_image_fname
    if(argv[3] == NULL)
        return e_failure;
    ext = strrchr(argv[3],'.');
    if(ext == NULL)
        return e_failure;
    encInfo->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file,ext);
    // step3 -> check optional file is passed or not
            // yes -> check the file having .bmp or not
                    // no -> return e_failure
                    //yes -> store the file name into encInfo->stego_image_fname
            // no -> store default name to encInfo->stego_image_fname = "stego.bmp";
    if(argv[4] != NULL)
    {
        ext = strrchr(argv[4],'.');
        if(ext == NULL || strcmp(ext,".bmp")!=0)
            return e_failure;
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }
    //step4 -> return e_success
    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // step1 -> encInfo->image_capacity =get_image_size_for_bmp(source_file_pointer)
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    // step2 -> find secret file size encInfo -> size_secret_file = get_file_size(secret file pointer)
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    // step3 -> compare encInfo->image_capacity > 16 + 32 + 32 + 32 + 54 + (encInfo -> size_secret_file * 8)
            //yes -> return e_success
            // no -> return e_failure
    int required_size = (strlen(MAGIC_STRING) * 8) + 32 + (strlen(encInfo->extn_secret_file)) + 32 +54 + (encInfo->size_secret_file * 8);
    if(encInfo->image_capacity>=required_size)
        return e_success;
    else
        return e_failure;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
   //step1 -> rewind file pointer 0th pos
   rewind(fptr_src_image);
    //step2 -> read 54 bytes from source file(use fread)
    unsigned char header[54];
    if(fread(header,1,54,fptr_src_image) !=54)
        return e_failure;
    //step3 -> write the 54 bytes to stego image file(from buffer)
    if(fwrite(header,1,54,fptr_dest_image) != 54)
        return e_failure;
    // return e_success
    return e_success;
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    //step1 ->  read 8 bytes of buffer from source image
    char buffer[8];
    
    //step2 -> call encode_bytes_to_lsb(magic_string[0], buffer)
    for(int i=0;magic_string[i]!=0;i++)
    {
        fread(buffer,1,8,encInfo->fptr_src_image);
        encode_byte_to_lsb(magic_string[i],buffer);
        fwrite(buffer,1,8,encInfo->fptr_stego_image);
    }
    //step3 -> store the buffer to stego image file
            // do this upto magic string size time (step1)

    // return e_success;
    return e_success;
}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    //step1 -> read 32 bytes of buffer from source image
    unsigned char buffer[32];
    //step2 -> call encode_size_to_lsb(size, buffer)
    //step3 -> store the buffer to stego image file
    fread(buffer,1,32,encInfo->fptr_src_image);
    encode_size_to_lsb(size,buffer);
    fwrite(buffer,1,32,encInfo->fptr_stego_image);
    // return e_success.
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    //step1 -> read 8 bytes of buffer from source image file
    unsigned char buffer[8];
    //step2 -> call encode_byte_to_lsb(file_extn[0], buffer)
    //step3 -> store the buffer into stego image file
            // repeat this upto size of extn size
    for(int i=0;file_extn[i]!=0;i++)
    {
        fread(buffer,1,8,encInfo->fptr_src_image);
        encode_byte_to_lsb(file_extn[i],buffer);
        fwrite(buffer,1,8,encInfo->fptr_stego_image);
    }
    // return e_success
    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    //step1 -> read 32 bytes of buffer from source image
    char buffer[32];
    //step2 -> call encode_size_to_lsb(file_size, buffer)
    //step3 -> store the buffer to stego image file
    fread(buffer,1,32,encInfo->fptr_src_image);
    encode_size_to_lsb(file_size,buffer);
    fwrite(buffer,1,32,encInfo->fptr_stego_image);
    // return e_success.
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
     //step1 -> read the secret data into one data_buffer
    char data_buffer[8];
    char secret_byte;
    //step2 -> read 8 bytes of buffer from source image file
    //step3 -> call encode_byte_to_lsb(data_buffer[0], buffer)
    //step4 -> store the buffer into stego image file
            // repeat this upto size of secret file(step2)
    for(int i=0;i<encInfo->size_secret_file;i++)
    {
        fread(&secret_byte,1,1,encInfo->fptr_secret);
        fread(data_buffer,1,8,encInfo->fptr_src_image);
        encode_byte_to_lsb(secret_byte,data_buffer);
        fwrite(data_buffer,1,8,encInfo->fptr_stego_image);
    }
    // return e_success.
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    // run a loop upto reaching EOF
    // read buffer from source image file
    // store into stego image file.
    // return e_success.
    int ch;
    while((ch=fgetc(fptr_src)) != EOF)
    {
        fputc(ch,fptr_dest);
    }
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // logic to encode the data.
    for(int i=0;i<8;i++)
    {
        image_buffer[i] = image_buffer[i] & 0xFE;
        image_buffer[i] = image_buffer[i] | ((data >> (7-i)) & 1);
    }
    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
     // logic to encode the data.
    for(int i=0;i<32;i++)
    {
        imageBuffer[i] = imageBuffer[i] & 0xFE;
        imageBuffer[i] = imageBuffer[i] | ((size >> (31-i)) & 1);
    }
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    //step1 -> call open file(encInfo)
            // e_failure -> print error msg and return e_failure
            // e_success -> print success msg goto next step
    if(open_files(encInfo) == e_failure)
    {
        printf("Files are not opened\n");
        return e_failure;
    }
    else
        printf("Files opened\n");
    // step2 -> call check_capacity(encInfo)
            // e_failure -> print error msg and return e_failure
            // e_success -> print success msg goto next step
    if(check_capacity(encInfo)==e_failure)
    {
        printf("Capacity is not checked\n");
        return  e_failure;
    }
    else
        printf("Capacity is checked\n");
    // step3 -> call copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);
            // print success msg and goto next step
    if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_failure)
    {
        printf("bmp header file is not copied\n");
        return e_failure;
    }
    else
        printf("bmp header file copied sucessfully\n");
    // step4 -> call encode_magic_string(MAGIC_STRING,encInfo)
            // print success msg and goto next step
    if(encode_magic_string(MAGIC_STRING,encInfo)==e_failure)
    {
        printf("Magic string is not encoded\n");
        return e_failure;
    }
    else
       printf("Magic string encoded sucessfully\n");
    // step5 -> call encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo)
            // print success msg and goto next step
    if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo)==e_failure)
    {
        printf("secret file extn size is not encoded\n");
        return e_failure;
    }
    else
        printf("secret file extn size encoded sucessfully\n");
    // step6 -> call encode_secret_file_extn(encInfo -> extn_secret_file, encInfo)
            // print success msg and goto next step
    if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo)==e_failure)
    {
        printf("secret file extn is not encoded\n");
        return e_failure;
    }
    else
        printf("secret file extn encoded sucessfully\n");
    //step7 -> call encode_secret_file_size(encInfo -> size_secret_file, encInfo)
            // print success msg and goto next step
    if(encode_secret_file_size(encInfo->size_secret_file,encInfo)==e_failure)
    {
        printf("Secret file size is not encoded\n");
        return e_failure;
    }
    else
        printf("Secret file size encoded sucessfully\n");
        
    //step8 -> call encode_secret_file_data(encInfo)
            // print success msg and goto next step
    if(encode_secret_file_data(encInfo)==e_failure)
    {
        printf("Secret file data is not encoded\n");
        return e_failure;
    }
    else
        printf("Secret file data encoded suceefully\n");
        
    //step9 -> call copy_remaining_img_data(pass two file pointers)
            // print success msg and goto next step
    if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_failure)
    {
        printf("Remaining image data is not encoded\n");
        return e_failure;
    }
    else
        printf("Remaining image data encoded sucessfully\n");
    //step10 -> return e_seccess.
    printf("Encoding complited sucessfully\n");
    return e_success;
}

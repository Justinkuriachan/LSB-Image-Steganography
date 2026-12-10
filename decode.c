#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "common.h"

 Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
  {
        //validate input stego image
        if(strstr(argv[2], ".bmp") != NULL)
        {
            decInfo -> stego_image_fname = argv[2];
            printf("Stego image file is valid\n");
        }
        else
        {
            printf("Input file must have .bmp extension\n");
            return e_failure;
        }

        //Validate optional output filename
        if(argv[3] != NULL)
        {
            decInfo ->  output_fname = argv[3];
        }
        else
        {
            decInfo -> output_fname = "decoded";
        }

        return e_success;
 }

static Status open_decode_files(DecodeInfo *decInfo)
 {
        decInfo -> fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");

        if(decInfo->fptr_stego_image == NULL)
        {
            perror("Error opening stego image");
            return e_failure;
        }

        decInfo -> fptr_output = fopen(decInfo -> output_fname, "wb");

        if(decInfo -> fptr_output == NULL)
        {
            perror("Error creating output file");
            fclose(decInfo -> fptr_stego_image);
            decInfo -> fptr_stego_image = NULL;
            return e_failure;
        }

        printf("Files opened successfully\n");
        return e_success;
 }

 char decode_byte_from_lsb(FILE *fptr_stego_image)
 {
    unsigned char byte = 0;
    unsigned char image_byte;

    for(int i=0; i<8; i++)
    {
        fread(&image_byte, 1, 1, fptr_stego_image);
        byte = (byte << 1) | (image_byte & 1);
    }

    return (char)byte;
 }

 Status decode_magic_string(DecodeInfo *decInfo)
 {
    char magic_string[strlen(MAGIC_STRING) + 1];

    for(int i=0; i<strlen(MAGIC_STRING); i++)
    {
        magic_string[i] = decode_byte_from_lsb(decInfo -> fptr_stego_image);
    }

    magic_string[strlen(MAGIC_STRING)] = '\0';

    if(strcmp(magic_string, MAGIC_STRING) == 0)
    {
        printf("Magic string decoded successfully\n");
        return e_success;
    }

    printf("Error: Magic string does not match\n");
    return e_failure;
 }

 Status decode_secret_file_extn(DecodeInfo *decInfo)
 {
     int extn_size = 4; //".txt" has 4 characters

    for (int i = 0; i < extn_size; i++)
    {
        decInfo->extn_secret_file[i] =
            decode_byte_from_lsb(decInfo->fptr_stego_image);
    }

    decInfo->extn_secret_file[extn_size] = '\0';

    printf("Decoded secret file extension: %s\n",
           decInfo->extn_secret_file);

    return e_success;
 }

 Status decode_secret_file_size(DecodeInfo *decInfo)
{
    unsigned char size_bytes[4];
    unsigned long file_size = 0;

    for (int i = 0; i < 4; i++)
    {
        size_bytes[i] =
            (unsigned char)decode_byte_from_lsb(decInfo->fptr_stego_image);
    }

    // Encoder stored the size in little-endian order
    for (int i = 0; i < 4; i++)
    {
        file_size |= ((unsigned long)size_bytes[i] << (8 * i));
    }

    decInfo->size_secret_file = file_size;

    printf("Decoded secret file size: %ld bytes\n",
           decInfo->size_secret_file);

    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        char data = decode_byte_from_lsb(decInfo->fptr_stego_image);

        if (fwrite(&data, sizeof(char), 1, decInfo->fptr_output) != 1)
        {
            perror("Error writing decoded data");
            return e_failure;
        }
        printf("%c", data);  //Display deocded character in terminal
    }

    printf("Secret file data decoded successfully\n");
    return e_success;
}

 Status do_decoding(DecodeInfo *decInfo)
 {
    if(open_decode_files(decInfo) == e_failure)
    {
        return e_failure;
    }

    //skip the 54 byte BMP header
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    if(decode_magic_string(decInfo) == e_failure)
    {
        fclose(decInfo->fptr_stego_image);
        fclose(decInfo->fptr_output);
        return e_failure;
    }

    if (decode_secret_file_extn(decInfo) == e_failure)
    {
      fclose(decInfo->fptr_stego_image);
      fclose(decInfo->fptr_output);
      return e_failure;
    }

    if (decode_secret_file_size(decInfo) == e_failure)
    {
      fclose(decInfo->fptr_stego_image);
      fclose(decInfo->fptr_output);
      return e_failure;
    }

    if (decode_secret_file_data(decInfo) == e_failure)
    {
      fclose(decInfo->fptr_stego_image);
      fclose(decInfo->fptr_output);
      return e_failure;
    }

    printf("Decoding files opened successfully\n");

    fclose(decInfo -> fptr_stego_image);
    fclose(decInfo -> fptr_output);

    return e_success;
 }


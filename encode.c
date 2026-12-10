#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

OperationType check_operation_type(char *argv[])
{
  if(strcmp(argv[1], "-e") == 0)
    return e_encode;
  else if(strcmp(argv[1], "-d") == 0)
   return e_decode;
  else
   return e_unsupported;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if(strstr(argv[2], ".bmp") != NULL)
    {
        printf("Source file is correct\n");
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        printf("Source file is incorrect\n");
        return e_failure;
    }

    if(strstr(argv[3], ".txt") != NULL)
    {
        printf("Secret file is correct\n");
        encInfo->secret_fname = argv[3];

        //Store the 4 byte secret file extension
        memcpy(encInfo->extn_secret_file, ".txt", MAX_FILE_SUFFIX);
    }
    else
    {
        printf("Secret file is incorrect\n");
        return e_failure;
    }

    // Set output image filename
     if (argv[4] != NULL)
    {
        if(strstr(argv[4], ".bmp") != NULL)
        {
            printf("Output file is correct\n");
            encInfo -> stego_image_fname = argv[4];
        }

        else
        {
            printf("Output file must have .bmp extension\n");
            return e_failure;
        }
    }
    else
    {
       encInfo->stego_image_fname = "stego.bmp";
    } 

    return e_success;

}

Status open_files(EncodeInfo *encInfo)
{
    //Open source image in read-binary mode
    encInfo -> fptr_src_image = fopen(encInfo -> src_image_fname, "rb");

    if(encInfo -> fptr_src_image == NULL)
    {
        printf("Error: Unable to open source image\n");
        return e_failure;
    }

    //Open secret file in read mode
    encInfo -> fptr_secret = fopen(encInfo -> secret_fname, "rb");

    if(encInfo -> fptr_secret == NULL)
    {
        printf("Error: Unable to open secret file\n");
        fclose(encInfo -> fptr_src_image);
        return e_failure;
    }

    //Open output image in write-binary mode
    encInfo -> fptr_stego_image = fopen(encInfo -> stego_image_fname, "wb");

    if(encInfo -> fptr_stego_image == NULL)
    {
        printf("Error: Unable to create output image\n");
        fclose(encInfo -> fptr_src_image);
        fclose(encInfo -> fptr_secret);
        return e_failure;
    }

    printf("All files opened successfully\n");

    return e_success;
}

//Calculate BMP image capacity

uint get_image_size_for_bmp(FILE *fptr_image)
{ 
    uint width, height;

    fseek(fptr_image, 18, SEEK_SET);

    fread(&width, sizeof(uint), 1, fptr_image);
    fread(&height, sizeof(uint), 1, fptr_image);

    return width * height * 3;
}

//Calculate secret file size

uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);

    uint size = (uint)ftell(fptr);

    rewind(fptr);
    return size;
}

//check whether the secret data fits in the image
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo -> fptr_src_image);

    encInfo -> size_secret_file = get_file_size(encInfo -> fptr_secret);

    /* Required space in image bytes.
     Each image byte will store one secret bit*/

    uint required_capacity = (strlen(MAGIC_STRING) + MAX_FILE_SUFFIX + 4 + encInfo -> size_secret_file) * 8;
    
    printf("Image capacity: %u bytes\n", encInfo -> image_capacity);
    printf("Secret file size: %ld bytes\n", encInfo -> size_secret_file);
    printf("Required capacity: %u bytes\n", required_capacity);

    if(encInfo -> image_capacity >= required_capacity)
    {
        printf("Image has sufficient capacity\n");
        return e_success;
    }
    else
    {
        printf("Error: Image doesnt have sufficient capacity\n");
        return e_failure;
    }
}

Status copy_bmp_header (FILE *fptr_src_image, FILE *fptr_dest_image)  
//pointer fptr_dest_image has address of encInfo -> fptr_stego_image 
{
    char header[54];
    
    //Read the 54 byte BMP header
    if(fread(header, 1, 54, fptr_src_image) != 54)
    {
        printf("Error reading the BMP header:\n");
        return e_failure;
    }

    //WRite the header to the output image
    if(fwrite(header, 1, 54, fptr_dest_image) != 54)
    {
        printf("Error writing the BMP header:\n");
        return e_failure;
    }

    return e_success;
}

    Status encode_byte_to_lsb(char data, char *image_buffer)
    {
        unsigned char byte = (unsigned char)data;

        for(int i=0; i<8; i++)
        {
            unsigned char pixel = (unsigned char)image_buffer[i];

            pixel = (pixel & 0xFE) | ((byte >> (7-i)) & 1);

            image_buffer[i] = (char)pixel;
        }

        return e_success;
    }


    Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
    {
        char image_buffer[8];

        for(int i=0; i<size; i++)
        {
            if(fread(image_buffer, 1, 8, fptr_src_image) != 8)
            {
                return e_failure;
            }

            if(encode_byte_to_lsb(data[i], image_buffer) == e_failure)
            {
                return e_failure;
            }

            if(fwrite(image_buffer, 1, 8, fptr_stego_image) != 8)
            {
                return e_failure;
            }
        }
        return e_success;
    }


    Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
    {
     if(encode_data_to_image((char *)magic_string, 
         strlen(magic_string), encInfo->fptr_src_image, encInfo -> fptr_stego_image) == e_success)
        {
            printf("Magic string encoded successfully\n");
            return e_success;
        }
        else
        {
            printf("Magic string encoding failed:\n");
            return e_failure;
        }
    }

    Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
    {
        if(encode_data_to_image((char *)file_extn, MAX_FILE_SUFFIX,
            encInfo -> fptr_src_image, encInfo -> fptr_stego_image) == e_success)
         {
            printf("Secret file extension encoded successfully\n");
            return e_success;
         }

         else
         {
            printf("Secret file extension encoding failed:\n");
            return e_failure;
         }
    }



Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];

    //convert file size to 4 bytes
    for(int i=0; i<4; i++)
    {
        buffer[i] = (file_size >> (i * 8)) & 0xFF;
    }

    //  Encode the 4 bytes into the image
    if(encode_data_to_image(buffer, 4, encInfo -> fptr_src_image,
                                       encInfo -> fptr_stego_image) == e_success)
    {
        printf("Secret file size encoded successfully\n");
        return e_success;
    }
    else
    {
        printf("Secret file size encoding failed\n");
        return e_failure;
    }

}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[MAX_SECRET_BUF_SIZE];

    for(long i = 0; i < encInfo -> size_secret_file; i++)
    {
        //Read one byte from the secret file
        if(fread(buffer, 1, 1, encInfo -> fptr_secret) != 1)
        {
            printf("Error reading secret file\n");
            return e_failure;
        }

        //Encode that byte into the image
        if(encode_data_to_image(buffer, 1, encInfo->fptr_src_image,
                                            encInfo->fptr_stego_image) == e_failure)
        {
            printf("Error encoding secret data\n");
            return e_failure;
        }
    }

    printf("Secret file data encoded successfully\n");
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[1024];
    size_t bytes_read;

    while((bytes_read = fread(buffer, 1, sizeof(buffer), fptr_src)) > 0)
    {
        if(fwrite(buffer, 1, bytes_read, fptr_dest) != bytes_read)
        {
            return e_failure;
        }
    }

    if(ferror(fptr_src))
    {
        return e_failure;
    }
    return e_success;
}



Status close_files(EncodeInfo *encInfo)
{
    if(encInfo -> fptr_src_image != NULL)
    {
        fclose(encInfo -> fptr_src_image);
        encInfo -> fptr_src_image = NULL;
    }

    if(encInfo -> fptr_secret !=NULL)
    {
        fclose(encInfo -> fptr_secret);
        encInfo -> fptr_secret = NULL;
    }

    if(encInfo -> fptr_stego_image != NULL)
    {
        fclose(encInfo -> fptr_stego_image);
        encInfo -> fptr_stego_image = NULL;
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    printf("Entering do_encoding()\n");

    //Step 1: Open all required files
    if(open_files(encInfo) == e_failure)
    {
        printf("ERROR: opening files\n");
        close_files(encInfo);
        return e_failure;
    }

    //Step 2: Check whether the image has enough capacity
    if(check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Insufficient image capacity\n");
        close_files(encInfo);
        return e_failure;
    }

    //Step 3: Copy the BMP header to the output image
    if(copy_bmp_header(encInfo -> fptr_src_image, encInfo -> fptr_stego_image) == e_failure)
    {
        printf("ERROR: copying BMP header\n");
        close_files(encInfo);
        return e_failure;
    }

    //Step 4: Encode the magic string
    if(encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        printf("ERROR: encoding magic string\n");
        close_files(encInfo);
        return e_failure;
    }

    if(encode_secret_file_extn(encInfo -> extn_secret_file, encInfo) == e_failure)
    {
        printf("ERROR: encoding secret file extension\n");
        close_files(encInfo);
        return e_failure;
    }

    if(encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
    {
        printf("ERROR: encoding secret file size\n");
        close_files(encInfo);
        return e_failure;
    }

    if(encode_secret_file_data(encInfo) == e_failure)
    {
        printf("ERROR: encoding secret file data\n");
        close_files(encInfo);
        return e_failure;
    }

    if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Failed to copy remaining image data\n");
        close_files(encInfo);
        return e_failure;
    }

    close_files(encInfo);
    
    printf("Encoding completed successfully\n");
    return e_success;
}



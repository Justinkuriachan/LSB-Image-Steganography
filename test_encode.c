#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"

int main(int argc, char **argv)
{
    if(argc<2)
    {
        printf("Not enough arguments\n");
        return e_failure;
    }

    if(check_operation_type(argv) == e_encode)
    {
        if(argc>=4 && argc<6)
        {
          printf("We choosed encoding\n");

          EncodeInfo encInfo;

         if(read_and_validate_encode_args(argv, &encInfo ) == e_success)
         {
            printf("Read and validate successfull\n");

            if(do_encoding(&encInfo) == e_success)
            {
                printf("Encoding completed successfully\n");
            }
            else
            {
                printf("Encoding failed\n");
            }
         }

         else
         {
            printf("Read and validate unsuccessfull\n");
            return e_failure;
         }
         
        }

        else
         {
            printf("Invalid no. of arguments for encoding\n");
            printf("Usage: %s -e <.bmp file> <.txt file> [output.bmp]\n", argv[0]);
            return e_failure;
         }
    }
    else if(check_operation_type(argv) == e_decode)
    {
        printf("We choosed decoding\n");
        
    }
    else
    {
        printf("Unsupported, pass correct arguments\n");
        return e_failure;
    }
    return e_success;
}



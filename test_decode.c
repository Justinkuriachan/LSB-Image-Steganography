#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "encode.h"
#include "types.h"

int main(int argc, char *argv[])
{
    if (check_operation_type(argv) == e_decode)
    {
        if (argc >= 3 && argc <= 4)
        {
            DecodeInfo decInfo;

            if (read_and_validate_decode_args(argv, &decInfo) == e_success)
            {
                printf("Read and validate successful\n");

                if (do_decoding(&decInfo) == e_success)
                {
                    printf("Decoding completed successfully\n");
                }
                else
                {
                    printf("Decoding failed\n");
                    return e_failure;
                }
            }
            else
            {
                printf("Read and validate failed\n");
                return e_failure;
            }
        }
        else
        {
            printf("Invalid number of arguments for decoding\n");
            printf("Usage: %s -d <.bmp file> [output file]\n", argv[0]);
            return e_failure;
        }
    }

    return 0;
}
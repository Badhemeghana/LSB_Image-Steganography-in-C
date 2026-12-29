/*
NAME : BADHE MEGHANA
DATE : 16/12/2026 
END DATE : 28/12/2026
DESCRIPTION : Developed an image steganography application using C programming to hide confidential information inside BMP images using the Least 
              Significant Bit (LSB) technique. Implemented file validation, image capacity checking, and command-line argument handling for encoding and
              decoding operations.Embedded the magic string, secret file extension, file size, and secret data into the image pixel bytes. 
			  Developed decoding functionality to extract the hidden information and recreate the original secret file while maintaining the visual 
			  quality of the original image.
*/

#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "common.h"
#include "decode.h"

#define RED    "\033[1;31m"
#define GREEN  "\033[1;32m"
#define YELLOW "\033[1;33m"
#define CYAN   "\033[1;36m"
#define RESET  "\033[0m"

static void print_usage(void)
{
    printf(YELLOW "Encoding: ./lsb_steg -e <.bmp file > < .txt file> [output file]" RESET "\n");
    printf(YELLOW "Decoding: ./lsb_steg -d <.bmp file > [output file]" RESET "\n");
}

Opr_type check_operation(char *argv)
{
    if (strcmp(argv, "-e") == 0)
    {
        return encode;
    }
    else if (strcmp(argv, "-d") == 0)
    {
        return decode;
    }

    return unsupported;
}

int main(int argc, char *argv[])
{
    EncodeInfo encodeInfo;
    DecodeInfo decodeInfo;

    if (argc < 2)
    {
        print_usage();
        return 1;
    }

    Opr_type opr = check_operation(argv[1]);

    if (opr == encode)
    {
        if (argc < 4 || argc > 5)
        {
            print_usage();
            return 1;
        }

        if (do_encoding(argv, &encodeInfo) == failure)
        {
            fprintf(stderr, RED "Encoding failed" RESET "\n");
            return 1;
        }

        printf(GREEN "Encoded successfully" RESET "\n");
    }
    else if (opr == decode)
    {
        if (argc < 3 || argc > 4)
        {
            print_usage();
            return 1;
        }

        if (do_decoding(argv, &decodeInfo) == failure)
        {
            fprintf(stderr, RED "Decoding failed" RESET "\n");
            return 1;
        }
    }
    else
    {
        printf(RED "Invalid Option" RESET "\n");
        printf(YELLOW "Please pass either -e for encoding or -d for decoding." RESET "\n");
        return 1;
    }

    return 0;
}

#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "common.h"

#define RED    "\033[1;31m"
#define GREEN  "\033[1;32m"
#define YELLOW "\033[1;33m"
#define CYAN   "\033[1;36m"
#define RESET  "\033[0m"

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
unsigned int get_image_size_for_bmp(FILE *fptr_image)
{
    unsigned int width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf(CYAN "width = %u" RESET "\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf(CYAN "height = %u" RESET "\n", height);

    printf(CYAN "%u" RESET "\n", width * height * 3);

    // Return image capacity
    return width * height * 3;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: success or failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    printf(CYAN "Opening required files" RESET "\n");

    encInfo->src_image_fptr = fopen(encInfo->src_image_fname, "rb");
    if (encInfo->src_image_fptr == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "ERROR: Unable to open file %s" RESET "\n", encInfo->src_image_fname);
        return failure;
    }

    encInfo->secret_fptr = fopen(encInfo->secret_fname, "rb");
    printf(CYAN "Openend beautiful.bmp" RESET "\n");
    if (encInfo->secret_fptr == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "ERROR: Unable to open file %s" RESET "\n", encInfo->secret_fname);
        return failure;
    }

    encInfo->output_image_fptr = fopen(encInfo->output_image_fname, "wb");
    printf(CYAN "Opened Secret file" RESET "\n");
    if (encInfo->output_image_fptr == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "ERROR: Unable to open file %s" RESET "\n", encInfo->output_image_fname);
        return failure;
    }
    printf(CYAN "Opened stego.bmp" RESET "\n");
    printf(GREEN "Done" RESET "\n");
    return success;
}

Status do_encoding(char *argv[], EncodeInfo *encInfo)
{
    if (validate_encode_args(argv, encInfo) == failure)
    {
        printf(RED "Read and Validate is not successfully done" RESET "\n");
        return failure;
    }
    if (open_files(encInfo) == failure)
    {
        printf(RED "Erro: File didn't Opened " RESET "\n");
        return failure;
    }

    Status result = failure;

    if (check_capacity(encInfo) == failure)
        printf(RED "Error: Capacity Exceeded" RESET "\n");
    else if (copy_bmp_header(encInfo) == failure)
        printf(RED "Error: Header not copied" RESET "\n");
    else if (encode_magic_string(MAGIC_STRING, encInfo) == failure)
        printf(RED "Error: Magic string encoding failed" RESET "\n");
    else if (encode_secret_file_extn(encInfo) == failure)
        printf(RED "Error: Secret file extension failed" RESET "\n");
    else if (encode_secret_file_data(encInfo) == failure)
        printf(RED "Error: Data not copied" RESET "\n");
    else if (copy_remaining_img_data(encInfo) == failure)
        printf(RED "Error: Remaining Image Data Not Copied" RESET "\n");
    else
        result = success;

    fclose(encInfo->src_image_fptr);
    fclose(encInfo->secret_fptr);
    if (fclose(encInfo->output_image_fptr) != 0)
        result = failure;

    return result;
}

Status validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *ext = strrchr(argv[2], '.');
    if (ext == NULL || strcmp(ext, ".bmp") != 0)
    {
        printf(RED "ERROR: Source Image file is not a .bmp" RESET "\n");
        return failure;
    }
    encInfo->src_image_fname = argv[2];
    printf(CYAN "Src file is .bmp" RESET "\n");

    ext = strrchr(argv[3], '.');
    if (ext == NULL || (strcmp(ext, ".txt") != 0 &&
                        strcmp(ext, ".c") != 0 &&
                        strcmp(ext, ".cpp") != 0))
    {
        if (ext == NULL)
            printf(YELLOW "Encoding: ./lsb_steg -e <.bmp file > < .txt file> [output file]" RESET "\n");
        else
            printf(RED "Error: Please pass the valid file. (ex: .txt, .c, .cpp)" RESET "\n");
        return failure;
    }
    encInfo->secret_fname = argv[3];
    strcpy(encInfo->secret_extn, ext);
    encInfo->secret_extn_size = strlen(ext);

    if (argv[4] == NULL)
    {
        encInfo->output_image_fname = "stego.bmp";
        printf(YELLOW "Output file has not mentioned. Creating stego.bmp as default" RESET "\n");
    }
    else
    {
        ext = strrchr(argv[4], '.');
        if (ext == NULL || strcmp(ext, ".bmp") != 0 ||
            strcmp(argv[2], argv[4]) == 0)
        {
            printf(RED "Not a valid Extension" RESET "\n");
            return failure;
        }
        encInfo->output_image_fname = argv[4];
    }
    return success;
}

Status copy_bmp_header(EncodeInfo *encInfo)
{
    printf(CYAN "## Encoding Procedure started ##" RESET "\n");
    char header[54];
    rewind(encInfo->src_image_fptr);
    printf(CYAN "Copying Image Header" RESET "\n");
    if (fread(header, 1, 54, encInfo->src_image_fptr) != 54 ||
        fwrite(header, 1, 54, encInfo->output_image_fptr) != 54)
        return failure;
    printf(GREEN "Done" RESET "\n");
    return success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];
    printf(CYAN "Encoding Magic String Signature" RESET "\n");
    for (size_t i = 0; i < strlen(magic_string); i++)
    {
        if (fread(buffer, 1, 8, encInfo->src_image_fptr) != 8)
            return failure;
        encode_1byte_to_lsb(magic_string[i], buffer);
        if (fwrite(buffer, 1, 8, encInfo->output_image_fptr) != 8)
            return failure;
    }
    printf(GREEN "Done" RESET "\n");
    return success;
}

unsigned int get_secret_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    unsigned int size = ftell(fptr);
    rewind(fptr);
    return size;
}

Status encode_1byte_to_lsb(char data, char *buffer_8)
{
    for (int i = 7; i >= 0; i--)
        buffer_8[7 - i] = ((data >> i) & 1) | (buffer_8[7 - i] & ~1);
    return success;
}

Status encode_4byte_to_lsb(int data, char *buffer_32)
{
    for (int i = 31; i >= 0; i--)
        buffer_32[31 - i] = ((data >> i) & 1) | (buffer_32[31 - i] & ~1);
    return success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    unsigned int image_capacity = get_image_size_for_bmp(encInfo->src_image_fptr);
    printf(CYAN "Checking for secret file size" RESET "\n");
    encInfo->secret_file_size = get_secret_file_size(encInfo->secret_fptr);
    if (encInfo->secret_file_size > 0)
        printf(GREEN "Done. Not Empty" RESET "\n");

    printf(CYAN "Checking for beautiful.bmp capacity to handle stego.bmp" RESET "\n");

    unsigned int needed = (strlen(MAGIC_STRING) + sizeof(int) +
                           encInfo->secret_extn_size + sizeof(int) +
                           encInfo->secret_file_size) * 8;

    if (image_capacity >= needed)
    {
        printf(GREEN "Done. Found OK" RESET "\n");
        return success;
    }

    printf(RED "Encoding Size is greater than image capacity" RESET "\n");
    return failure;
}

Status encode_secret_file_extn(EncodeInfo *encInfo)
{
    char buffer_32[32], buffer_8[8];

    printf(CYAN "Encoding Secret file size" RESET "\n");
    if (fread(buffer_32, 1, 32, encInfo->src_image_fptr) != 32)
        return failure;
    encode_4byte_to_lsb(encInfo->secret_extn_size, buffer_32);
    if (fwrite(buffer_32, 1, 32, encInfo->output_image_fptr) != 32)
        return failure;
    printf(GREEN "Done" RESET "\n");

    printf(CYAN "Encoding Secret file extension" RESET "\n");
    for (int i = 0; i < encInfo->secret_extn_size; i++)
    {
        if (fread(buffer_8, 1, 8, encInfo->src_image_fptr) != 8)
            return failure;
        encode_1byte_to_lsb(encInfo->secret_extn[i], buffer_8);
        if (fwrite(buffer_8, 1, 8, encInfo->output_image_fptr) != 8)
            return failure;
    }
    printf(GREEN "Done" RESET "\n");
    return success;
}
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer_32[32], buffer_8[8], ch;

    printf(CYAN "Encoding Secret file data" RESET "\n");
    if (fread(buffer_32, 1, 32, encInfo->src_image_fptr) != 32)
        return failure;
    encode_4byte_to_lsb(encInfo->secret_file_size, buffer_32);
    if (fwrite(buffer_32, 1, 32, encInfo->output_image_fptr) != 32)
        return failure;

    for (unsigned long i = 0; i < encInfo->secret_file_size; i++)
    {
        if (fread(&ch, 1, 1, encInfo->secret_fptr) != 1 ||
            fread(buffer_8, 1, 8, encInfo->src_image_fptr) != 8)
            return failure;
        encode_1byte_to_lsb(ch, buffer_8);
        if (fwrite(buffer_8, 1, 8, encInfo->output_image_fptr) != 8)
            return failure;
    }
    printf(GREEN "Done" RESET "\n");
    return success;
}
Status copy_remaining_img_data(EncodeInfo *encInfo)
{
    char buffer_8[8];
    int byte_read;
    printf(CYAN "Copying Left Over Data" RESET "\n");
    while((byte_read = fread(buffer_8,1,8,encInfo->src_image_fptr))>0)
        {
     if ((fwrite(buffer_8, 1, byte_read, encInfo->output_image_fptr)==0))
         {
            return failure;
     }
    }
    printf(GREEN "Done" RESET "\n");
    printf(GREEN "## ENCODING DONE SUCCESSFULLY" RESET "\n");
    return success;
}

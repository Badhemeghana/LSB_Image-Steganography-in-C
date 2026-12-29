#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "common.h"

#define RED    "\033[1;31m"
#define GREEN  "\033[1;32m"
#define YELLOW "\033[1;33m"
#define CYAN   "\033[1;36m"
#define RESET  "\033[0m"

static Status read_8_bytes(DecodeInfo *decInfo, char buffer[8])
{
    if (fread(buffer, 1, 8, decInfo->src_image_fptr) != 8)
        return failure;
    return success;
}

static Status read_32_bytes(DecodeInfo *decInfo, char buffer[32])
{
    if (fread(buffer, 1, 32, decInfo->src_image_fptr) != 32)
        return failure;
    return success;
}

char decode_1byte_from_lsb(const char *buffer_8)
{
    unsigned char data = 0;

    for (int i = 7; i >= 0; i--)
        data |= (unsigned char)((buffer_8[7 - i] & 1) << i);

    return data;
}

unsigned int decode_4byte_from_lsb(const char *buffer_32)
{
    unsigned int data = 0;

    for (int i = 31; i >= 0; i--)
        data |= (unsigned int)(buffer_32[31 - i] & 1) << i;

    return data;
}

Status validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *ext;

    if (argv[2] == NULL)
    {
        printf(YELLOW "Decoding: ./lsb_steg -d <.bmp file > [output file]" RESET "\n");
        return failure;
    }

    ext = strrchr(argv[2], '.');
    if (ext == NULL || strcmp(ext, ".bmp") != 0)
    {
        printf(RED "ERROR: Source Image file is not a .bmp" RESET "\n");
        return failure;
    }
    printf(CYAN "Src file is .bmp" RESET "\n");

    decInfo->src_image_fname = argv[2];
    decInfo->secret_fname = argv[3] != NULL ? argv[3] : "decoded_secret";
    if (argv[3] == NULL)
        printf(YELLOW "Output file has not mentioned. Creating decoded_secret as default" RESET "\n");

    return success;
}

Status open_image_files(DecodeInfo *decInfo)
{
    printf(CYAN "Opening required files" RESET "\n");

    decInfo->src_image_fptr = fopen(decInfo->src_image_fname, "rb");
    if (decInfo->src_image_fptr == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "ERROR: Unable to open file %s" RESET "\n", decInfo->src_image_fname);
        return failure;
    }
    printf(CYAN "Opened %s" RESET "\n", decInfo->src_image_fname);

    if (fseek(decInfo->src_image_fptr, 54, SEEK_SET) != 0)
    {
        printf(RED "Error: Unable to skip BMP header" RESET "\n");
        fclose(decInfo->src_image_fptr);
        decInfo->src_image_fptr = NULL;
        return failure;
    }

    printf(GREEN "Done" RESET "\n");
    return success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char buffer[8];

    printf(CYAN "Decoding Magic String Signature" RESET "\n");

    for (size_t i = 0; i < strlen(magic_string); i++)
    {
        if (read_8_bytes(decInfo, buffer) == failure)
            return failure;

        if (decode_1byte_from_lsb(buffer) != magic_string[i])
            return failure;
    }

    printf(GREEN "Done" RESET "\n");
    return success;
}

static Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];

    printf(CYAN "Decoding Secret file extension size" RESET "\n");

    if (read_32_bytes(decInfo, buffer) == failure)
        return failure;

    unsigned int size = decode_4byte_from_lsb(buffer);
    if (size >= sizeof(decInfo->secret_extn))
    {
        printf(RED "Error: Invalid extension size" RESET "\n");
        return failure;
    }

    decInfo->secret_extn_size = (int)size;
    printf(GREEN "Done" RESET "\n");
    return success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer[8];

    printf(CYAN "Decoding Secret file extension" RESET "\n");

    for (int i = 0; i < decInfo->secret_extn_size; i++)
    {
        if (read_8_bytes(decInfo, buffer) == failure)
            return failure;

        decInfo->secret_extn[i] = decode_1byte_from_lsb(buffer);
    }

    decInfo->secret_extn[decInfo->secret_extn_size] = '\0';
    printf(GREEN "Done" RESET "\n");
    return success;
}

static Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];

    printf(CYAN "Decoding Secret file size" RESET "\n");

    if (read_32_bytes(decInfo, buffer) == failure)
        return failure;

    decInfo->secret_file_size = decode_4byte_from_lsb(buffer);
    printf(GREEN "Done" RESET "\n");
    return success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char output_fname[512];
    const char *fname = decInfo->secret_fname;
    const char *dot = strrchr(fname, '.');
    const char *slash = strrchr(fname, '/');
    int base_len = (int)strlen(fname);

    printf(CYAN "Decoding Secret file data" RESET "\n");

    /* Drop an extension typed by the user */
    if (dot != NULL && dot > fname && (slash == NULL || dot > slash + 1))
        base_len = (int)(dot - fname);

    /* Use the stored extension, or .txt if there is none */
    const char *extn = decInfo->secret_extn[0] ? decInfo->secret_extn : ".txt";

    int length = snprintf(output_fname, sizeof(output_fname), "%.*s%s",
                          base_len, fname, extn);
    if (length < 0 || (size_t)length >= sizeof(output_fname))
    {
        printf(RED "Error: Output filename is too long" RESET "\n");
        return failure;
    }

    decInfo->secret_fptr = fopen(output_fname, "wb");
    if (decInfo->secret_fptr == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "ERROR: Unable to open file %s" RESET "\n", output_fname);
        return failure;
    }
    printf(CYAN "Opened %s" RESET "\n", output_fname);

    Status result = success;

    for (unsigned long i = 0; i < decInfo->secret_file_size; i++)
    {
        if (read_8_bytes(decInfo, buffer) == failure ||
            fputc(decode_1byte_from_lsb(buffer), decInfo->secret_fptr) == EOF)
        {
            result = failure;
            break;
        }
    }

    if (fclose(decInfo->secret_fptr) != 0)
        result = failure;
    decInfo->secret_fptr = NULL;

    if (result == success)
    {
        printf(GREEN "Done" RESET "\n");
        printf(GREEN "Decoded successfully: %s" RESET "\n", output_fname);
        printf(GREEN "## DECODING DONE SUCCESSFULLY" RESET "\n");
    }

    return result;
}

Status do_decoding(char *argv[], DecodeInfo *decInfo)
{
    if (validate_decode_args(argv, decInfo) == failure)
    {
        printf(RED "Read and Validate is not successfully done" RESET "\n");
        return failure;
    }
    if (open_image_files(decInfo) == failure)
    {
        printf(RED "Erro: File didn't Opened " RESET "\n");
        return failure;
    }

    Status result = failure;

    printf(CYAN "## Decoding Procedure started ##" RESET "\n");

    if (decode_magic_string(MAGIC_STRING, decInfo) == failure)
        printf(RED "Error: Magic string not found" RESET "\n");
    else if (decode_secret_file_extn_size(decInfo) == failure)
        printf(RED "Error: Secret file extension size failed" RESET "\n");
    else if (decode_secret_file_extn(decInfo) == failure)
        printf(RED "Error: Secret file extension failed" RESET "\n");
    else if (decode_secret_file_size(decInfo) == failure)
        printf(RED "Error: Secret file size failed" RESET "\n");
    else if (decode_secret_file_data(decInfo) == failure)
        printf(RED "Error: Data not copied" RESET "\n");
    else
        result = success;

    fclose(decInfo->src_image_fptr);
    decInfo->src_image_fptr = NULL;

    return result;
}

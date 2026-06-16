#include<stdio.h>
#include<string.h>
#include "decode.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Check if input file is a BMP file
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: input file not BMP\n");
        return e_failure;
    }
    // Store stego image filename
    decInfo->stego_image_fname = argv[2];

    // Check if output filename is provided
    if (argv[3] != NULL)
    {
    decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "output";
    }
    return e_success;
}
Status open_decode_files(DecodeInfo *decInfo)
{
    // Open stego image file in read mode
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");

    // Check if file opened successfully
    if(decInfo->fptr_stego_image==NULL)
    {
        printf("ERROR:cannot open the stego file\n");
        return e_failure;
    }
    return e_success;
}
Status skip_bmp_header(FILE *fptr)
{
    // Skip first 54 bytes (BMP header)
    fseek(fptr,54,SEEK_SET);
    return e_success;
}
char decode_byte_from_lsb(char *buffer)
{
    char ch=0;
    // Extract 8 bits 
    for(int i=0;i<8;i++)
    {
        // Shift left and add LSB bit
        ch=(ch<<1)|(buffer[i]&1);
    }
    return ch;
}
int decode_size_from_lsb(char *buffer)
{
    int size=0;
    // Extract 32 bits
    for(int i=0;i<32;i++)
    {
        size=(size<<1)|(buffer[i]&1);
    }
    //Return decoded size
    return size;
}
Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[8];
    char magic[10];

    // Decode each character of magic string
    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        magic[i] = decode_byte_from_lsb(buffer);
    }

    magic[strlen(MAGIC_STRING)] = '\0';

    // Compare with original magic string
    if (strcmp(magic, MAGIC_STRING) != 0)
    {
        printf("ERROR: Magic string mismatch\n");
        return e_failure;
    }

    printf("SUCCESS: Magic string matched\n");
    return e_success;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];

    // Read 32 bytes to get extension size
    fread(buffer, 32, 1, decInfo->fptr_stego_image);

    // Decode extension size
    decInfo->extn_size = decode_size_from_lsb(buffer);

    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer[8];
    
    // Decode each character of extension
    for (int i = 0; i < decInfo->extn_size; i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        decInfo->extn_secret_file[i] = decode_byte_from_lsb(buffer);
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';

    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];

    // Read 32 bytes to get file size
    fread(buffer, 32, 1, decInfo->fptr_stego_image);

    //Decode file size
    decInfo->file_size = decode_size_from_lsb(buffer);

    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char ch;

    // Create output filename
    char full_name[20];
    sprintf(full_name, "%s%s", decInfo->output_fname, decInfo->extn_secret_file);

    // Open output file in write mode
    decInfo->fptr_output = fopen(full_name, "w");

    if (decInfo->fptr_output == NULL)
    {
        printf("ERROR: Cannot open output file\n");
        return e_failure;
    }

    // Decode file content byte by byte
    for (int i = 0; i < decInfo->file_size; i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        ch = decode_byte_from_lsb(buffer);
        // Write decoded byte to output file
        fwrite(&ch, 1, 1, decInfo->fptr_output);
    }

    printf("SUCCESS: Secret file recovered\n");
    return e_success;
}

//DECODING
Status do_decoding(DecodeInfo *decInfo)
{
    //Open stego image file
    if (open_decode_files(decInfo) == e_failure)
        return e_failure;

    //Skip BMP header
    skip_bmp_header(decInfo->fptr_stego_image);

    //Verify magic string
    if (decode_magic_string(decInfo) == e_failure)
        return e_failure;

    //Decode extension size and extension
    decode_secret_file_extn_size(decInfo);
    decode_secret_file_extn(decInfo);

    // Decode file size
    decode_secret_file_size(decInfo);
    //Decode actual file data
    decode_secret_file_data(decInfo);

    //close file
    fclose(decInfo->fptr_stego_image);
    
    return e_success;
}


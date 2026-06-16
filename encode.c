#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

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

    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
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
    // Check if the source file name contains ".bmp"
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Source file not BMP\n");
        return e_failure;
    }
    encInfo->src_image_fname = argv[2];

    //Check if secret file contains a '.' 
    if (strchr(argv[3], '.') == NULL)
    {
        printf("ERROR: Secret file has no extension\n");
        return e_failure;
    }
    encInfo->sec_fname = argv[3];

    //extract extension of secret file
    char *ext = strrchr(argv[3], '.');
    strcpy(encInfo->extn_secret_file, ext);

    //  Check if user provided output filename
    if (argv[4] != NULL)
    {
        //Validate that output file is also a BMP file
        if (strstr(argv[4], ".bmp") == NULL)
        {
            printf("ERROR: Output not BMP\n");
            return e_failure;
        }
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        // If no output file given, use default name
        encInfo->stego_image_fname = "stego.bmp";
    }
    return e_success;

            
}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->sec_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->sec_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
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
    //Get the total capacity of the BMP image
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    // Get the size of the secret file (in bytes)
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    // Calculate the total required capacity for encoding
    int required = 54 + (strlen(MAGIC_STRING) * 8) + 32 + 32 + 32 + (encInfo->size_secret_file * 8);
    
    //Compare available capacity with required capacity
    if (encInfo->image_capacity > required)
        //enough space available for encoding
        return e_success;
    else
        //not enough space
        return e_failure;    
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    //Move file pointer to the beginning of the source image
    rewind(fptr_src_image);
    // Buffer to store BMP header (first 54 bytes)
    char buffer[54];
    
    // Read 54 bytes (BMP header) from source image into buffer
    fread(buffer, 54, 1, fptr_src_image);
    // Write the 54-byte header from buffer into destination image
    fwrite(buffer, 54, 1, fptr_dest_image);

    // Return success after copying header
    return e_success;

}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{

    char buffer[8];
    
    // Loop through each character of the magic string
    for (int i = 0; i < strlen(magic_string); i++)
    {
        // Read 8 bytes from source image
        fread(buffer, 8, 1, encInfo->fptr_src_image);
        // Encode one character into the LSB of these 8 bytes
        encode_byte_to_lsb(magic_string[i], buffer);
        // Write modified 8 bytes into stego image
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }
    // Return success after encoding entire magic string
    return e_success;


}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{

    char buffer[32];
    
    // Read 32 bytes from the source image
    fread(buffer, 32, 1, encInfo->fptr_src_image);
    // Encode the integer size into the LSB of the 32 bytes
    encode_size_to_lsb(size, buffer);
    // Write the modified 32 bytes into the stego image
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);
    
    // Return success after encoding
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{

    char buffer[8];

    // Loop through each character of the file extension
    for (int i = 0; i < strlen(file_extn); i++)
    {
        // Read 8 bytes from source image
        fread(buffer, 8, 1, encInfo->fptr_src_image);
        // Encode one character into LSB of the 8 bytes
        encode_byte_to_lsb(file_extn[i], buffer);
        // Write modified bytes into stego image
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }
    // Return success after encoding full extension
    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    // Read 32 bytes from source image
    fread(buffer, 32, 1, encInfo->fptr_src_image);
    // Encode the file size into LSB of the 32 bytes
    encode_size_to_lsb(file_size, buffer);
    // Write modified bytes into stego image
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);
    // Return success after encoding
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{

    char ch, buffer[8];

    // Read secret file byte by byte until EOF
    while (fread(&ch, 1, 1, encInfo->fptr_secret))
    {
        // Read 8 bytes from source image
        fread(buffer, 8, 1, encInfo->fptr_src_image);
        // Encode one byte into LSB of 8 bytes
        encode_byte_to_lsb(ch, buffer);
        // Write modified bytes into stego image
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }
    // Return success after encoding entire secret file
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    
    char ch;
    // Read from source file until EOF
    while (fread(&ch, 1, 1, fptr_src))
    {
        // Write each byte directly to destination file
        fwrite(&ch, 1, 1, fptr_dest);
    }
    // Return success after copying all remaining data
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
   // Loop through each bit of the input data 
   for (int i = 0; i < 8; i++)
    {
        // Clear the LSB of image byte 
        image_buffer[i] = (image_buffer[i] & 0xFE) | ((data >> (7 - i)) & 1);
    }
    / Return success after encoding 1 byte
    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
     // Loop through 32 bits of the integer size
    for (int i = 0; i < 32; i++)
    {
        // Clear LSB of each image byte
        imageBuffer[i] = (imageBuffer[i] & 0xFE) | ((size >> (31 - i)) & 1);
    }
    // Return success after encoding size
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    // check open_files(encInfo) is returning e_success or not
    if (open_files(encInfo) == e_failure)
    {
        printf("ERROR: File opening failed\n");
        return e_failure;
    }
    printf("SUCCESS: Files opened\n");

    // check check_capacity(encInfo) is returning e_success or not
    if (check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Insufficient capacity\n");
        return e_failure;
    }
    printf("SUCCESS: Capacity check passed\n");

    // copy_bmp_header
    copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    printf("SUCCESS: Header copied\n");

    // Encode magic string 
    encode_magic_string(MAGIC_STRING, encInfo);
    printf("SUCCESS: Magic string encoded\n");

    // Encode size of the secret file extension
    encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo);
    printf("SUCCESS: Extension size encoded\n");

    // Encode the secret file extension itself
    encode_secret_file_extn(encInfo->extn_secret_file, encInfo);
    printf("SUCCESS: Extension encoded\n");

    // Encode the size of the secret file
    encode_secret_file_size(encInfo->size_secret_file, encInfo);
    printf("SUCCESS: File size encoded\n");

    // Encode actual secret file data into the image
    encode_secret_file_data(encInfo);
    printf("SUCCESS: File data encoded\n");

    // Copy remaining image data 
    copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    printf("SUCCESS: Remaining data copied\n");

    //Close all opened files
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    // Return success after full encoding process
    return e_success;
}

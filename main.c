/*NANDANA C V
25040A_046
Description: Steganography is the technique of hiding secret information within a normal file such as an image, audio, or video, in such a way that the existence of the hidden data is not noticeable.
             This project focuses on implementing image steganography using the Least Significant Bit (LSB) technique*/




#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include <string.h>

OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    //Check minimum number of arguments
    if (argc < 3)
    {
        printf("USAGE: \n");
        printf("Encode: ./a.out -e <beautiful.bmp> <secret.txt> output.bmp\n");
        printf("Decode: ./a.out -d stego.bmp output\n");

        return 1;
    }
    // Determine operation type (encode or decode)
    OperationType op = check_operation_type(argv[1]);

    //ENCODING
    if (op == e_encode)
    {
        // Declare structure to hold encoding details
        EncodeInfo encInfo;

        // Validate command-line arguments for encoding
        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("ERROR: Invalid encode arguments\n");
            return 1;
        }
        else
        {
            printf("SUCCESS: Encode arguments validated\n");
        }

        // Perform encoding process
        if (do_encoding(&encInfo) == e_success)
        {
            printf("SUCCESS: Encoding completed\n");//Encoding success
        }
        else
        {
            printf("ERROR: Encoding failed\n");//Encoding failed
            return 1;
        }
    }
    //DECODING
    else if (op == e_decode)
    {
        DecodeInfo decInfo;

        //Validate arguments
        if (read_and_validate_decode_args(argv, &decInfo) == e_failure)
        {
            printf("ERROR: Invalid decode arguments\n");
            return 1;
        }
        printf("SUCCESS: Decode arguments validated\n");

        //Perform decoding
        if (do_decoding(&decInfo) == e_success)
        {
            printf("SUCCESS: Decoding completed\n");
        }
        else
        {
            printf("ERROR: Decoding failed\n");
            return 1;
        }
    }
    //INVALID
    else
    {
        printf("ERROR: Unsupported operation\n");
        printf("Use -e for encoding or -d for decoding\n");
        return 1;
    }

    return 0;

}

OperationType check_operation_type(char *symbol)
{

     //check it is -e or not
    if (strcmp(symbol, "-e") == 0)
        return e_encode;

    //check it is -d or not
    else if (strcmp(symbol, "-d") == 0)
        return e_decode;

    else
        return e_unsupported;
}

#include <stdio.h>
#include <openssl/conf.h>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <openssl/bio.h>
#include <string.h>
#include <stdlib.h>

// Function to handle OpenSSL errors
void handleErrors(void)
{
    ERR_print_errors_fp(stderr);
    abort();
}

// Encryption function
int encrypt(unsigned char *plaintext, int plaintext_len, unsigned char *key,
            unsigned char *iv, unsigned char *ciphertext)
{
    EVP_CIPHER_CTX *ctx;
    int len;
    int ciphertext_len;

    // 1. Create and initialize the cipher context
    if (!(ctx = EVP_CIPHER_CTX_new()))
        handleErrors();

    // 2. Initialize the encryption operation (AES-128-ECB)
    if (1 != EVP_EncryptInit(ctx, EVP_aes_128_ecb(), key, iv))
        handleErrors();

    // 3. Encrypt the plaintext
    if (1 != EVP_EncryptUpdate(ctx, ciphertext, &len, plaintext, plaintext_len))
        handleErrors();

    ciphertext_len = len;

    // 4. Finalize the encryption (add padding if needed)
    if (1 != EVP_EncryptFinal(ctx, ciphertext + len, &len))
        handleErrors();

    ciphertext_len += len;

    // 5. Free the cipher context
    EVP_CIPHER_CTX_free(ctx);

    return ciphertext_len;
}

// Decryption function
int decrypt(unsigned char *ciphertext, int ciphertext_len, unsigned char *key,
            unsigned char *iv, unsigned char *plaintext)
{
    EVP_CIPHER_CTX *ctx;
    int len;
    int plaintext_len;

    // 1. Create and initialize the cipher context
    if (!(ctx = EVP_CIPHER_CTX_new()))
        handleErrors();

    // 2. Initialize the decryption operation
    if (1 != EVP_DecryptInit(ctx, EVP_aes_128_ecb(), key, iv))
        handleErrors();

    // 3. Decrypt the ciphertext
    if (1 != EVP_DecryptUpdate(ctx, plaintext, &len, ciphertext, ciphertext_len))
        handleErrors();

    plaintext_len = len;

    // 4. Finalize the decryption (remove padding)
    if (1 != EVP_DecryptFinal(ctx, plaintext + len, &len))
        handleErrors();

    plaintext_len += len;

    // 5. Free the cipher context
    EVP_CIPHER_CTX_free(ctx);

    return plaintext_len;
}

int main(void)
{
    // 128-bit key (16 bytes)
    unsigned char *key = (unsigned char *)"0123456789012345";

    // Plaintext message
    unsigned char plaintext[] = "This is a Very Short message";

    // Buffer for ciphertext (plaintext size + one extra block for padding)
    unsigned char *ciphertext = (unsigned char *)malloc(sizeof(plaintext) + 16);

    // Buffer for decrypted text
    unsigned char *decryptedtext = (unsigned char *)malloc(sizeof(plaintext) + 16);

    int decryptedtext_len, ciphertext_len;

    // --- ENCRYPTION ---
    ciphertext_len = encrypt(
        plaintext,
        strlen((char *)plaintext),
        key,
        NULL,
        ciphertext
    );

    printf("Ciphertext:\n");
    BIO_dump_fp(stdout, (const char *)ciphertext, ciphertext_len);

    // --- DECRYPTION ---
    decryptedtext_len = decrypt(
        ciphertext,
        ciphertext_len,
        key,
        NULL,
        decryptedtext
    );

    // Add null terminator so it can be printed as a C string
    decryptedtext[decryptedtext_len] = '\0';

    printf("\nDecrypted text:\n");
    printf("%s\n", decryptedtext);

    // --- CLEANUP ---
    free(ciphertext);
    free(decryptedtext);

    return 0;
}
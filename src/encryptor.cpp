#include <iostream>
#include <fstream>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/err.h>
#include <iomanip>
#include <cstdio>
#include <cstdlib>

using namespace std;

// Function to handle OpenSSL errors
void handleErrors() {
    ERR_print_errors_fp(stderr);
    abort();
}

int main() {
    unsigned char key[16]; // AES-128 requires 16 bytes
    unsigned char iv[16];  // CBC mode requires a 16-byte IV

    // 1. Generate a random key and IV
    if (RAND_bytes(key, sizeof(key)) != 1)
        handleErrors();

    if (RAND_bytes(iv, sizeof(iv)) != 1)
        handleErrors();

    // Display the generated key in hexadecimal format
    // The user will need this key later for decryption
    cout << "GENERATED KEY (HEX): ";

    for (int i = 0; i < 16; i++) {
        cout << hex << setfill('0') << setw(2) << (int)key[i];
    }

    cout << endl;
    cout << "Save this key to decrypt the file later!" << endl;

    // 2. Open the input and output files
    FILE *in = fopen("../data/file.txt", "rb");
    FILE *out = fopen("../data/file.enc", "wb");

    if (!in || !out) {
        perror("Error opening file");
        return 1;
    }

    // 3. Write the IV at the beginning of the encrypted file
    fwrite(iv, 1, 16, out);

    // 4. Initialize the encryption context (AES-128-CBC)
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, key, iv);

    // 5. Read and encrypt the file in blocks
    unsigned char in_buf[1024];
    unsigned char out_buf[1024 + 16]; // Extra space for padding
    int num_bytes_read, out_len;

    while ((num_bytes_read = fread(in_buf, 1, 1024, in)) > 0) {
        if (!EVP_EncryptUpdate(ctx, out_buf, &out_len, in_buf, num_bytes_read))
            handleErrors();

        fwrite(out_buf, 1, out_len, out);
    }

    // 6. Finalize the encryption and add padding
    if (!EVP_EncryptFinal_ex(ctx, out_buf, &out_len))
        handleErrors();

    fwrite(out_buf, 1, out_len, out);

    // 7. Free resources
    EVP_CIPHER_CTX_free(ctx);
    fclose(in);
    fclose(out);

    cout << "File successfully encrypted into 'file.enc'" << endl;

    return 0;
}
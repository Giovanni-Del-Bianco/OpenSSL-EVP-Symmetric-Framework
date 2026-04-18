#include <iostream>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdio>

using namespace std;

// Utility function to convert a HEX string entered by the user into bytes
void hexToBytes(string hex, unsigned char* bytes) {
    for (unsigned int i = 0; i < hex.length(); i += 2) {
        string byteString = hex.substr(i, 2);
        bytes[i / 2] = (unsigned char)strtol(byteString.c_str(), NULL, 16);
    }
}

int main() {
    unsigned char key[16];
    unsigned char iv[16];
    string hexKey;

    cout << "Enter the HEX key: ";
    cin >> hexKey;

    // Convert the HEX string into raw bytes
    hexToBytes(hexKey, key);

    FILE *in = fopen("../data/file.enc", "rb");
    FILE *out = fopen("../data/file_decrypted.txt", "wb");

    // Check if the files were opened correctly
    if (!in || !out) {
        cout << "Error opening input or output file." << endl;
        return 1;
    }

    // 1. Read the first 16 bytes (the IV stored by the encryptor)
    fread(iv, 1, 16, in);

    // 2. Initialize the decryption context
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, key, iv);

    // 3. Decryption loop
    unsigned char in_buf[1024];
    unsigned char out_buf[1024 + 16];
    int num_bytes_read, out_len;

    while ((num_bytes_read = fread(in_buf, 1, 1024, in)) > 0) {
        EVP_DecryptUpdate(ctx, out_buf, &out_len, in_buf, num_bytes_read);
        fwrite(out_buf, 1, out_len, out);
    }

    // 4. Finalize decryption and remove padding
    if (!EVP_DecryptFinal_ex(ctx, out_buf, &out_len)) {
        cout << "ERROR: Wrong key or corrupted file!" << endl;

        EVP_CIPHER_CTX_free(ctx);
        fclose(in);
        fclose(out);

        return 1;
    }

    fwrite(out_buf, 1, out_len, out);

    // Free resources
    EVP_CIPHER_CTX_free(ctx);
    fclose(in);
    fclose(out);

    cout << "File successfully decrypted into 'file_decrypted.txt'" << endl;

    return 0;
}
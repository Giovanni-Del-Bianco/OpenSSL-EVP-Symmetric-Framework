
# Symmetric Cryptography Framework: Secure Data & File Handling via OpenSSL EVP

> **University Project | Foundations Of Cybersecurity Laboratory** > **| MSc Cybersecurity**
> A methodological deep dive into implementing industry-standard symmetric encryption using the OpenSSL Envelope (EVP) framework. This project transitions from basic in-memory string encryption to a robust, file-based secure storage system.

| Info | Details |
| :--- | :--- |
| **👤 Author** | **Giovanni Del Bianco** |
| **💻 Languages** | **C** (Memory Lab), **C++** (File Lab) |
| **🛠️ Toolkit** | **OpenSSL v3.x (libcrypto)**, **GCC/G++**, **Linux Core Utils** |
| **🧠 Key Concepts** | **EVP API Abstraction**, **CBC vs ECB Modes**, **PKCS#7 Padding**, **PRNG Entropy (RAND_bytes)**, **IV Persistence Strategies** |
| **🎯 Goal** | To implement a secure cryptographic pipeline that handles data confidentiality, manages block cipher padding correctly, and ensures key/IV security through proper entropy and memory hygiene. |

---

## 🚨 The Scenario: Mission Briefing

In modern cybersecurity, protecting "Data at Rest" and "Data in Transit" is a foundational requirement. This laboratory focuses on the practical application of **AES-128**, the gold standard for symmetric encryption.

The project is divided into two distinct phases:
1.  **Phase 1 (The Foundation):** Mastering the **EVP (Envelope)** interface to encrypt/decrypt strings in memory using **ECB** mode.
2.  **Phase 2 (Professional Implementation):** Developing a pair of CLI tools (`encryptor` & `decryptor`) to process physical files using **CBC** mode, featuring secure random key generation and metadata persistence (IV handling).


## 🧠 Theoretical Analysis: Why OpenSSL EVP?

### 1. The Power of Abstraction
Instead of using low-level, algorithm-specific functions (which lead to rigid and hard-to-maintain code), we utilized the **EVP (Envelope) API**. 
* **Agility:** By using `EVP_CIPHER_CTX`, the code remains agnostic to the underlying algorithm. Switching from AES-128 to AES-256 or ChaCha20 requires changing only a single constant.
* **Security:** High-level APIs handle complex internal states and buffer management that are prone to errors in low-level implementations.

### 2. Block Ciphers and the Padding Problem
AES is a **Block Cipher**, meaning it processes data in fixed-size chunks of **16 bytes**.
* **The Issue:** Real-world data (like a 28-byte message) rarely fits perfectly into 16-byte blocks.
* **The Solution:** We implemented **PKCS#7 Padding**. During the `Final` stage of encryption, the EVP interface automatically appends specific bytes to complete the final block. During decryption, it validates and strips this padding to recover the original plaintext.

### 3. Understanding Modes: ECB vs. CBC
A critical part of our analysis was choosing the correct mode of operation:

* **ECB (Electronic Codebook):** Each block is encrypted independently. While simple, it is insecure for structured data because identical plaintext blocks produce identical ciphertext blocks, leaking patterns.
* **CBC (Cipher Block Chaining):** Each plaintext block is XORed with the previous ciphertext block before being encrypted. This "chains" the data together.

**CBC Mechanism Visualization:**
graph TD
    %% Definizione degli stili
    classDef input fill:#d4e1f5,stroke:#2b579a,stroke-width:2px;
    classDef process fill:#fff2cc,stroke:#d6b656,stroke-width:2px;
    classDef output fill:#d5e8d4,stroke:#82b366,stroke-width:2px;
    classDef iv fill:#f8cecc,stroke:#b85450,stroke-width:2px;

    subgraph "Block 1: Initialization"
        IV[Initialization Vector - IV]:::iv --> XOR1((XOR))
        P1[Plaintext Block 1]:::input --> XOR1
        XOR1 --> AES1[AES Encryption Engine]:::process
        AES1 --> C1[Ciphertext Block 1]:::output
    end

    subgraph "Block 2: Chaining Process"
        C1 -->|Feedback Loop| XOR2((XOR))
        P2[Plaintext Block 2]:::input --> XOR2
        XOR2 --> AES2[AES Encryption Engine]:::process
        AES2 --> C2[Ciphertext Block 2]:::output
    end

    subgraph "N-Blocks: Finalization"
        C2 -->|Continue Chaining| PN[Plaintext Block N]:::input
        PN -->|...| CN[Ciphertext Block N + Padding]:::output
    end

    %% Nota esplicativa
    Note[Each ciphertext block depends on all previous plaintext blocks]

*By using a unique, random IV for every operation, we ensure that the same file encrypted twice will result in two completely different ciphertexts.*


## 🛠️ Technical Implementation & Lab Execution

### 1. Lab 1: In-Memory Cryptography (AES-128-ECB)
The first phase focused on mastering the basic `EVP` pipeline for small data structures.
* **The Approach:** Encrypting a static string buffer.
* **Key Learnings:** * **Buffer Management:** Calculating the correct size for the ciphertext buffer (`plaintext_len + block_size`) to prevent overflows.
    * **Forensic Debugging:** Using `BIO_dump_fp` to inspect the binary output in the terminal, allowing for a byte-by-byte verification of the encryption process.

### 2. Lab 2: Secure File Cryptography (AES-128-CBC)
The second phase evolved into a production-ready CLI utility capable of handling files of any size.
* **CSPRNG Entropy:** Instead of hardcoded keys, we utilized `RAND_bytes()` to pull entropy from the OS-level CSPRNG (e.g., `/dev/urandom`), ensuring that every encryption session is unique and resistant to dictionary attacks.
* **Streaming Logic (Buffering):** To handle large files without exhausting system RAM, we implemented a chunk-based processing loop (1024 bytes per iteration). This ensures a constant memory footprint regardless of file size.
* **Persistence Strategy:** Since CBC mode requires the exact same IV for decryption, we implemented a "Self-Contained File Format."

**Encrypted File Structure (Binary Layout):**
graph LR
    %% Definizione degli stili
    classDef header fill:#f8cecc,stroke:#b85450,stroke-width:2px;
    classDef payload fill:#d4e1f5,stroke:#2b579a,stroke-width:2px;
    classDef padding fill:#e1d5e7,stroke:#9673a6,stroke-width:2px;
    classDef logic fill:#fff2cc,stroke:#d6b656,stroke-dasharray: 5 5;

    subgraph FILE_STRUCTURE ["Binary Layout: file.enc"]
        direction LR
        IV[<b>IV Header</b><br/>16 Bytes - Plain]:::header
        DATA[<b>Ciphertext Payload</b><br/>Encrypted Blocks]:::payload
        PAD[<b>PKCS#7 Padding</b><br/>Final Block]:::padding
    end

    %% Relazioni con la logica del Decryptor
    IV -.-> |"1. Read & Load"| INIT[EVP_DecryptInit_ex]:::logic
    DATA -.-> |"2. Stream Processing"| UPDATE[EVP_DecryptUpdate]:::logic
    PAD -.-> |"3. Unpadding"| FINAL[EVP_DecryptFinal_ex]:::logic

    %% Chaining visuale del file
    IV --- DATA --- PAD



## 🛡️ Security Engineering & Best Practices

Writing cryptographic software requires a "Security First" mindset. Beyond the algorithms, I implemented several industry-standard protections:

### 1. Memory Hygiene & Anti-Optimization
Sensitive data (plaintexts and keys) should not linger in RAM longer than necessary. 
* **Zeroing Buffers:** I used `memset()` to overwrite sensitive buffers before freeing them.
* **Compiler Pragma:** To prevent the compiler from "optimizing out" these `memset` calls (a common vulnerability), I utilized `#pragma optimize("", off)` to ensure the memory is physically wiped.

### 2. Context Lifecycle Management
To prevent **Memory Leaks**, every `EVP_CIPHER_CTX` is explicitly deallocated using `EVP_CIPHER_CTX_free()`. This ensures that even in long-running server-side applications, the cryptographic module remains resource-efficient.

### 3. Robust Error Handling
Cryptography is fragile; a single bit error can lead to a total failure. I implemented a centralized `handleErrors()` function that:
* Unrolls the OpenSSL error stack via `ERR_print_errors_fp`.
* Immediately halts execution using `abort()` to prevent the application from operating in an insecure "fail-open" state.


## 🚀 Compilation & Usage Guide

This project is designed to be built on Linux-based systems (including WSL) with the OpenSSL development libraries installed.

### 📋 1. Clone the Repository
First, clone the project to your local machine:
```bash
git clone https://github.com/Giovanni-Del-Bianco/OpenSSL-Symmetric-Cryptography.git
cd OpenSSL-Symmetric-Cryptography
```

### 📋 2. Prerequisites
Ensure you have the following installed:
* **GCC/G++** (Build tools)
* **libssl-dev** (OpenSSL development headers)
    * *Ubuntu/Debian:* `sudo apt install libssl-dev`

### 🏗️ 3. Building the Project
All source files are located in the `src/` directory. Use the `-lcrypto` flag to link the OpenSSL library correctly.

```bash
# Navigate to the source directory
cd src

# Compile Lab 1 (In-memory AES)
gcc aes_example.c -o aes_example -lcrypto

# Compile Lab 2 (File-based Encryptor & Decryptor)
g++ encryptor.cpp -o encryptor -lcrypto
g++ decryptor.cpp -o decryptor -lcrypto
```

### 🏃 4. Execution Workflow

#### A. In-Memory Testing (Lab 1)
Run the AES-ECB example to verify memory-level encryption:
```bash
./aes_example
```

#### B. Full File Encryption Pipeline (Lab 2)
1. **Encrypt:** Run the encryptor. It will generate a random key and create `file.enc` in the `data/` folder.
    ```bash
    ./encryptor
    ```
    *Note: The program is configured to find `../data/file.txt` automatically. **Copy the generated HEX key** from the terminal output.*

2. **Decrypt:** Run the decryptor and paste the HEX key when prompted.
    ```bash
    ./decryptor
    ```
    *Verification: Check the `data/` folder for `file_decrypted.txt`.*





## 📊 Validation & Results

To ensure the cryptographic integrity of the system, I performed several validation steps:

### 1. Hex Dump Analysis
Using `BIO_dump_fp`, we can observe the transition from structured plaintext to high-entropy ciphertext. Note the 16-byte block alignment and the randomized nature of the output.

### 2. Integrity Verification
The success of the decryption process is verified by comparing the original file with the recovered version.
```bash
# Compare original vs decrypted
diff ../data/file.txt ../data/file_decrypted.txt
```
*If the command returns no output, the files are identical bit-for-bit, confirming a perfect decryption and correct padding removal.*

### 3. Non-Determinism Test
By running the encryptor multiple times on the same input file, I verified that the resulting `file.enc` is different every time. This confirms that the **PRNG** for the **Initialization Vector (IV)** is functioning correctly, preventing any pattern leakage.


## 🎓 Key Takeaways

Through this laboratory, I have mastered several critical aspects of modern cybersecurity engineering:

* **Industrial Library Proficiency:** Extensive experience with the **OpenSSL EVP** framework, moving away from low-level implementations toward secure, abstract APIs.
* **Cryptographic Logic:** Deep understanding of **Block Ciphers**, including the necessity of **Padding (PKCS#7)** and the security advantages of **CBC** over **ECB**.
* **Secure File Formats:** Learned how to design binary file headers to store non-secret metadata (IVs) required for stateless decryption.
* **Defensive Programming:** Implementation of memory hygiene (buffer zeroing) and fail-safe error handling to prevent sensitive data leaks.

## 📜 License

This project is released under the MIT License. For full details, please consult the LICENSE file included in the repository.
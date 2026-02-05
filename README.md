# Simple Text Retrieval Engine in C

This project is a basic **text retrieval and matching system** implemented in **C**.  
It encodes sentences using **character-level one-hot embeddings**, applies **XOR-based knowledge representation**, and retrieves the most relevant answer based on **similarity scoring**.

The project was developed as a university assignment to demonstrate low-level memory management, file parsing, and basic information retrieval concepts in C.

---

## 🚀 Features

- Character-level **one-hot encoding**
- Sentence embedding with fixed maximum length
- XOR-based **knowledge base construction**
- Similarity matching using bitwise comparison
- Threshold-based answer retrieval
- Dynamic memory allocation and cleanup
- File-based embedding loading

---

## 🧠 How It Works

1. **Embeddings Loading**
   - Reads precomputed embeddings from `embeddings.txt`
   - Loads:
     - Unique character set
     - Question–answer embedding pairs
     - Embedding dimensions

2. **Sentence Encoding**
   - User input sentence is tokenized into words
   - Each word is converted into a one-hot character embedding
   - Words are combined into a fixed-length sentence embedding

3. **Knowledge Base Generation**
   - Each question–answer pair is combined using **XOR**
   - Resulting data forms the knowledge base

4. **Query Matching**
   - User query is XORed with the knowledge base
   - Retrieved candidate answers are compared with originals
   - Similarity score is calculated
   - Best match above threshold is selected

---

## 🛠 Technologies & Concepts

- C Programming Language
- Dynamic memory allocation (`malloc`, `free`)
- File I/O
- String processing
- One-hot encoding
- XOR-based representation
- Similarity scoring
- Basic information retrieval logic

---

## ▶️ Compilation & Execution

```bash
gcc main.c -o text_retrieval
./text_retrieval

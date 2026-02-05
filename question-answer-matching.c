#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 512
#define MAX_UNIQUE_CHARS 70
#define THRESHOLD 80

char uniqueChars[MAX_UNIQUE_CHARS];
char inputSentence[MAX_LINE_LENGTH];

char **questions;
char **answers;
char **kb;
char **words;

int num_pairs = 0;
int word_embedding_dim;
int max_sentence_length;
int embedding_length;
int max_word_length;
int wordCount = 0;

void oneHotEncodeWord(char *word, char uniqueChars[], int uniqueCharCount, int *encoding) {
    int wordLen;
    int padding;
    int i;
    int charIndex;
    char c;
    char *ptr;

    wordLen = strlen(word);
    padding = max_word_length - wordLen;
    for (i = 0; i < max_word_length * uniqueCharCount; i++)
        encoding[i] = 0;
    for (i = 0; i < wordLen; i++) {
        c = word[i];
        ptr = strchr(uniqueChars, c);
        if (ptr != NULL) {
            charIndex = ptr - uniqueChars;
            encoding[(padding + i) * uniqueCharCount + charIndex] = 1;
        }
    }
}

void tokenize(char *sentence, char **words_arr, int *wordCount_ptr) {
    char *token;
    *wordCount_ptr = 0;
    token = strtok(sentence, " ");
    while (token != NULL) {
        strcpy(words_arr[*wordCount_ptr], token);
        (*wordCount_ptr)++;
        token = strtok(NULL, " ");
    }
}

void generateSentenceEmbedding(char **words_arr, int wordCount_val, int *sentenceEmbedding, int uniqueCharCount) {
    int embeddingIndex = 0;
    int i;
    int j;
    int *wordEncoding;

    for (i = 0; i < max_sentence_length; i++) {
        if (i < wordCount_val) {
            wordEncoding = malloc(max_word_length * uniqueCharCount * sizeof(int));
            oneHotEncodeWord(words_arr[i], uniqueChars, uniqueCharCount, wordEncoding);
            for (j = 0; j < max_word_length * uniqueCharCount; j++)
                sentenceEmbedding[embeddingIndex++] = wordEncoding[j];
            free(wordEncoding);
        } else {
            for (j = 0; j < max_word_length * uniqueCharCount; j++)
                sentenceEmbedding[embeddingIndex++] = 0;
        }
    }
}

void generateKnowledgeBase() {
    int i;
    int j;
    for (i = 0; i < num_pairs; i++) {
        for (j = 0; j < embedding_length; j++) {
            kb[i][j] = ((questions[i][j] - '0') ^ (answers[i][j] - '0')) + '0';
        }
        kb[i][embedding_length] = '\0';
    }
}

float calculateMatchingScore(char *retrievedAnswer, char *originalAnswer) {
    int xorSum = 0;
    int i;
    for (i = 0; i < embedding_length; i++) {
        xorSum += ((retrievedAnswer[i] - '0') ^ (originalAnswer[i] - '0'));
    }
    return (1.0 - ((float)xorSum / embedding_length)) * 100.0;
}

void kelime_cevir(char *binaryEmbedding) {
    int uniqueCharCount = strlen(uniqueChars);
    int totalWords = max_sentence_length;
    int i;
    int j;
    int k;
    int foundChar;
    int offset;

    for (i = 0; i < totalWords; i++) {
        foundChar = 0;
        for (j = 0; j < max_word_length; j++) {
            offset = (i * max_word_length + j) * uniqueCharCount;
            for (k = 0; k < uniqueCharCount; k++) {
                if (binaryEmbedding[offset + k] == '1') {
                    foundChar = 1;
                    break;
                }
            }
        }
    }
}

void load_embeddings(const char *filename) {
    FILE *file;
    char line[MAX_LINE_LENGTH];
    int index = 0;
    int state = 0;
    char *qBuffer;
    char *aBuffer;
    int i;

    file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        exit(1);
    }
    
    qBuffer = malloc(8000 * sizeof(char));
    aBuffer = malloc(8000 * sizeof(char));
    if (!qBuffer || !aBuffer) {
        fprintf(stderr, "Memory allocation failed for buffers.\n");
        exit(1);
    }
    qBuffer[0] = '\0';
    aBuffer[0] = '\0';
    
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = '\0';
        
        if (strncmp(line, "uniqueChars:", 12) == 0) {
            strncpy(uniqueChars, line + 13, MAX_UNIQUE_CHARS - 1);
            uniqueChars[MAX_UNIQUE_CHARS - 1] = '\0';
        } else if (strncmp(line, "Dimension of letter embeddings:", 30) == 0) {
            word_embedding_dim = atoi(line + 30);
        } else if (strncmp(line, "Number of QA pairs:", 19) == 0) {
            num_pairs = atoi(line + 19);
            questions = malloc(num_pairs * sizeof(char *));
            answers = malloc(num_pairs * sizeof(char *));
            kb = malloc(num_pairs * sizeof(char *));
        } else if (strncmp(line, "Maximum embedding length:", 25) == 0) {
            embedding_length = atoi(line + 25);
        } else if (strncmp(line, "#####", 5) == 0) {
            continue;
        } else if (strncmp(line, "Question:", 9) == 0) {
            if (state == 2) {
                answers[index] = malloc((embedding_length + 1) * sizeof(char));
                strncpy(answers[index], aBuffer, embedding_length);
                answers[index][embedding_length] = '\0';
                aBuffer[0] = '\0';
                index++;
            }
            state = 1;
            qBuffer[0] = '\0';
        } else if (strncmp(line, "Answer:", 7) == 0) {
            if (state == 1) {
                questions[index] = malloc((embedding_length + 1) * sizeof(char));
                strncpy(questions[index], qBuffer, embedding_length);
                questions[index][embedding_length] = '\0';
                qBuffer[0] = '\0';
            }
            state = 2;
            aBuffer[0] = '\0';
        } else if (strlen(line) > 0) {
            if (state == 1) {
                strncat(qBuffer, line, 8000 - strlen(qBuffer) - 1);
            } else if (state == 2) {
                strncat(aBuffer, line, 8000 - strlen(aBuffer) - 1);
            }
        }
    }
    if (state == 2 && index < num_pairs) {
        answers[index] = malloc((embedding_length + 1) * sizeof(char));
        strncpy(answers[index], aBuffer, embedding_length);
        answers[index][embedding_length] = '\0';
        index++;
    }
    
    for (i = 0; i < num_pairs; i++) {
        kb[i] = malloc((embedding_length + 1) * sizeof(char));
    }
    
    free(qBuffer);
    free(aBuffer);
    fclose(file);
}

int main() {
    int i;
    float maxMatchingScore;
    int bestMatchIndex;
    int uniqueCharCount;
    int totalEmbeddingSize;
    int *sentenceEmbedding;
    char *queryEmbeddingChar;
    char *retrievedAnswer;

    load_embeddings("embeddings.txt");
    
    max_sentence_length = 208;
    max_word_length = 1;
    
    printf("Enter a sentence to encode: ");
    fgets(inputSentence, MAX_LINE_LENGTH, stdin);
    inputSentence[strcspn(inputSentence, "\n")] = '\0';
    
    words = malloc(100 * sizeof(char *));
    for (i = 0; i < 100; i++) {
        words[i] = malloc(MAX_LINE_LENGTH * sizeof(char));
    }
    
    tokenize(inputSentence, words, &wordCount);
    
    uniqueCharCount = strlen(uniqueChars);
    totalEmbeddingSize = max_sentence_length * max_word_length * uniqueCharCount;
    sentenceEmbedding = malloc(totalEmbeddingSize * sizeof(int));
    if (!sentenceEmbedding) {
        fprintf(stderr, "Memory allocation failed for sentenceEmbedding\n");
        return 1;
    }
    
    generateSentenceEmbedding(words, wordCount, sentenceEmbedding, uniqueCharCount);
    
    queryEmbeddingChar = malloc((embedding_length + 1) * sizeof(char));
    for (i = 0; i < embedding_length && i < totalEmbeddingSize; i++) {
        queryEmbeddingChar[i] = sentenceEmbedding[i] + '0';
    }
    queryEmbeddingChar[embedding_length] = '\0';
    
    retrievedAnswer = malloc((embedding_length + 1) * sizeof(char));
    maxMatchingScore = 0.0;
    bestMatchIndex = -1;
    
    generateKnowledgeBase();
    
    for (i = 0; i < num_pairs; i++) {
        for (int j = 0; j < embedding_length; j++) {
            retrievedAnswer[j] = ((kb[i][j] - '0') ^ (queryEmbeddingChar[j] - '0')) + '0';
        }
        retrievedAnswer[embedding_length] = '\0';
        
        float score = calculateMatchingScore(retrievedAnswer, answers[i]);
        if (score >= THRESHOLD && (bestMatchIndex == -1 || score > maxMatchingScore)) {
            maxMatchingScore = score;
            bestMatchIndex = i;
        }
    }
    
    if (bestMatchIndex != -1) {
        printf("Matching score: %.2f%%\n", maxMatchingScore);
    } else {
        printf("No matching answer found above threshold.\n");
    }
    
    for (i = 0; i < 100; i++)
        free(words[i]);
    free(words);
    
    for (i = 0; i < num_pairs; i++) {
        free(questions[i]);
        free(answers[i]);
        free(kb[i]);
    }
    free(questions);
    free(answers);
    free(kb);
    free(sentenceEmbedding);
    free(queryEmbeddingChar);
    free(retrievedAnswer);
    
    return 0;
}

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BITS_PER_WORD 64

typedef struct {
    uint64_t *data;    // Массив 64-битных слов
    size_t num_bits;   // Текущее количество битов
    size_t num_words;  // Количество выделенных слов uint64_t
} Bitset;

// Вычисление числа 64-битных слов без риска переполнения size_t
static inline size_t words_for_bits(size_t num_bits) {
    return num_bits == 0 ? 0 : (num_bits - 1) / BITS_PER_WORD + 1;
}

// Создание битового вектора заданного размера (все биты инициализируются нулями)
Bitset *bitset_create(size_t num_bits) {
    Bitset *bs = (Bitset *)malloc(sizeof(Bitset));
    if (!bs) {
        return NULL;
    }

    bs->num_bits = num_bits;
    bs->num_words = words_for_bits(num_bits);
    bs->data = NULL;

    if (bs->num_words > 0) {
        bs->data = (uint64_t *)calloc(bs->num_words, sizeof(uint64_t));
        if (!bs->data) {
            free(bs);
            return NULL;
        }
    }

    return bs;
}

// Освобождение памяти
void bitset_destroy(Bitset *bs) {
    if (!bs) {
        return;
    }
    free(bs->data);
    free(bs);
}

// Установка бита в 1 (set)
bool bitset_set(Bitset *bs, size_t index) {
    if (!bs || index >= bs->num_bits) {
        return false;
    }
    bs->data[index / BITS_PER_WORD] |= (UINT64_C(1) << (index % BITS_PER_WORD));
    return true;
}

// Сброс бита в 0 (clear / reset)
bool bitset_clear(Bitset *bs, size_t index) {
    if (!bs || index >= bs->num_bits) {
        return false;
    }
    bs->data[index / BITS_PER_WORD] &= ~(UINT64_C(1) << (index % BITS_PER_WORD));
    return true;
}

// Инвертирование бита (toggle / flip)
bool bitset_toggle(Bitset *bs, size_t index) {
    if (!bs || index >= bs->num_bits) {
        return false;
    }
    bs->data[index / BITS_PER_WORD] ^= (UINT64_C(1) << (index % BITS_PER_WORD));
    return true;
}

// Чтение значения бита (get / test)
bool bitset_get(const Bitset *bs, size_t index) {
    if (!bs || index >= bs->num_bits) {
        return false;
    }
    return (bs->data[index / BITS_PER_WORD] >> (index % BITS_PER_WORD)) & UINT64_C(1);
}

// Сброс всех битов в 0
void bitset_clear_all(Bitset *bs) {
    if (!bs || !bs->data) {
        return;
    }
    memset(bs->data, 0, bs->num_words * sizeof(uint64_t));
}

// Подсчёт единичных битов в одном 64-битном слове (переносимый алгоритм SWAR)
static inline size_t popcount64(uint64_t x) {
    x = x - ((x >> 1) & UINT64_C(0x5555555555555555));
    x = (x & UINT64_C(0x3333333333333333)) + ((x >> 2) & UINT64_C(0x3333333333333333));
    x = (x + (x >> 4)) & UINT64_C(0x0F0F0F0F0F0F0F0F);
    return (size_t)((x * UINT64_C(0x0101010101010101)) >> 56);
}

// Общее количество установленных битов (1) в векторе
size_t bitset_count(const Bitset *bs) {
    if (!bs || !bs->data) {
        return 0;
    }
    size_t total = 0;
    for (size_t i = 0; i < bs->num_words; ++i) {
        total += popcount64(bs->data[i]);
    }
    return total;
}

// Изменение размера битового вектора
bool bitset_resize(Bitset *bs, size_t new_num_bits) {
    if (!bs) {
        return false;
    }

    size_t new_words = words_for_bits(new_num_bits);

    if (new_words == 0) {
        free(bs->data);
        bs->data = NULL;
        bs->num_bits = 0;
        bs->num_words = 0;
        return true;
    }

    if (new_words != bs->num_words) {
        uint64_t *new_data = (uint64_t *)realloc(bs->data, new_words * sizeof(uint64_t));
        if (!new_data) {
            return false;
        }
        // Если вектор увеличился, обнуляем новые слова
        if (new_words > bs->num_words) {
            memset(new_data + bs->num_words, 0, (new_words - bs->num_words) * sizeof(uint64_t));
        }
        bs->data = new_data;
        bs->num_words = new_words;
    }

    // При уменьшении размера обнуляем «лишние» старшие биты в последнем слове,
    // чтобы bitset_count() оставался корректным
    size_t rem = new_num_bits % BITS_PER_WORD;
    if (rem != 0) {
        bs->data[new_words - 1] &= (UINT64_C(1) << rem) - 1;
    }

    bs->num_bits = new_num_bits;
    return true;
}

// Вывод битового вектора (от младшего индекса к старшему)
void bitset_print(const Bitset *bs) {
    if (!bs) {
        return;
    }
    for (size_t i = 0; i < bs->num_bits; ++i) {
        putchar(bitset_get(bs, i) ? '1' : '0');
    }
    putchar('\n');
}

// Пример использования
int main(void) {
    Bitset *bs = bitset_create(100);
    if (!bs) {
        return 1;
    }

    bitset_set(bs, 0);
    bitset_set(bs, 3);
    bitset_set(bs, 63);
    bitset_set(bs, 64);
    bitset_set(bs, 99);

    printf("Бит 64: %d\n", bitset_get(bs, 64));     // 1
    printf("Бит 65: %d\n", bitset_get(bs, 65));     // 0
    printf("Единиц: %zu\n", bitset_count(bs));      // 5

    bitset_toggle(bs, 3);                           // 1 -> 0
    bitset_clear(bs, 63);                           // 1 -> 0
    printf("После изменений: %zu\n", bitset_count(bs)); // 3

    bitset_resize(bs, 70);                          // Бит 99 отбрасывается
    printf("После resize(70): %zu\n", bitset_count(bs)); // 2 (биты 0 и 64)

    bitset_print(bs);

    bitset_destroy(bs);
    return 0;
}

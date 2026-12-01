#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Unoptimized field order: char (1) + 7 pad + double (8) + int32 (4) + 4 pad = 24 bytes */
typedef struct {
    uint8_t flag;
    double timestamp;
    int32_t sampleId;
} UnoptimizedRecord;

/* Optimized field order (largest alignment to smallest): 8 + 4 + 1 + 3 pad = 16 bytes */
typedef struct {
    double timestamp;
    int32_t sampleId;
    uint8_t flag;
} OptimizedRecord;

/* Packed struct (no padding): 1 + 8 + 4 = 13 bytes.
 * WARNING: Never take direct pointers to members of packed structs! */
#pragma pack(push, 1)
typedef struct {
    uint8_t flag;
    double timestamp;
    int32_t sampleId;
} PackedRecord;
#pragma pack(pop)

int main(void) {
    printf("UnoptimizedRecord size = %zu bytes (flag@%zu, timestamp@%zu, sampleId@%zu)\n",
           sizeof(UnoptimizedRecord),
           offsetof(UnoptimizedRecord, flag),
           offsetof(UnoptimizedRecord, timestamp),
           offsetof(UnoptimizedRecord, sampleId));

    printf("OptimizedRecord   size = %zu bytes (timestamp@%zu, sampleId@%zu, flag@%zu)\n",
           sizeof(OptimizedRecord),
           offsetof(OptimizedRecord, timestamp),
           offsetof(OptimizedRecord, sampleId),
           offsetof(OptimizedRecord, flag));

    printf("PackedRecord      size = %zu bytes (flag@%zu, timestamp@%zu, sampleId@%zu)\n",
           sizeof(PackedRecord),
           offsetof(PackedRecord, flag),
           offsetof(PackedRecord, timestamp),
           offsetof(PackedRecord, sampleId));

    return 0;
}

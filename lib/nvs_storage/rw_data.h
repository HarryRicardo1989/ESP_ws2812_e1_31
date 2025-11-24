#pragma once

#include <inttypes.h>
#include <stddef.h> // size_t

#ifdef __cplusplus
extern "C"
{
#endif

    // ---------- Strings / escalares ----------
    // NOTE: caller must free() the returned pointer
    char *read_nvs_string_var(char *string_key);

    int8_t read_nvs_i8_var(char *int8_var_key);
    uint8_t read_nvs_u8_var(char *u8_var_key);
    uint16_t read_nvs_u16_var(char *u16_var_key);
    uint16_t read_nvs_i16_var(char *u16_var_key);
    int32_t read_nvs_i32_var(char *i32_var_key);
    uint32_t read_nvs_u32_var(char *u32_var_key);

    void save_nvs_string_var(char *string_var_key, char *string_var_value);
    void save_nvs_u32_var(char *u32_var_key, uint32_t uint_var_value);
    void save_nvs_i32_var(char *i32_var_key, int32_t int_var_value);
    void save_nvs_i8_var(char *int8_var_key, int8_t int8_var_value);
    void save_nvs_u8_var(char *u8_var_key, uint8_t uint_var_value);
    void save_nvs_u16_var(char *u16_var_key, uint16_t uint_var_value);
    void save_nvs_i16_var(char *i16_var_key, int16_t int_var_value);

    // ---------- BLOBs ----------
    // read_nvs_blob_var:
    //  - Se *inout_size == 0: retorna ESP_OK e devolve o tamanho necessário em *inout_size (não copia dados).
    //  - Se *inout_size > 0 e buffer != NULL: copia os dados e retorna ESP_OK.
    //  - Retorna esp_err_t (como int).
    int read_nvs_blob_var(const char *blob_key, void *buffer, size_t *inout_size);

    // Conveniência: aloca o buffer com malloc e devolve em *out_size;
    //  - Retorna ponteiro ou NULL; em erro, *out_size = 0.
    //  - Caller deve free().
    void *read_nvs_blob_alloc(const char *blob_key, size_t *out_size);

    // Grava BLOB (commit interno). Retorna esp_err_t (como int).
    int save_nvs_blob_var(const char *blob_key, const void *data, size_t size);

#ifdef __cplusplus
}
#endif
